#include "resonant/reverb.h"

#include <algorithm>
#include <cmath>

namespace resonant {

namespace {
// Mutually prime-ish lengths so the echoes do not line up into a pitch.
constexpr std::array<float, Reverb::kLines> kLengthMs{29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f};
constexpr float kPredelayMs = 12.0f;
constexpr float kReferenceT60 = 2.2f;  // the default decay keeps unity send
constexpr float kTiny = 1e-15f;        // below this the tail is flushed to zero

// In-place 8-point Walsh-Hadamard transform, scaled to stay lossless.
void hadamard(std::array<float, Reverb::kLines>& v) {
    for (int h = 1; h < Reverb::kLines; h *= 2)
        for (int i = 0; i < Reverb::kLines; i += 2 * h)
            for (int j = i; j < i + h; ++j) {
                const float a = v[static_cast<std::size_t>(j)], b = v[static_cast<std::size_t>(j + h)];
                v[static_cast<std::size_t>(j)] = a + b;
                v[static_cast<std::size_t>(j + h)] = a - b;
            }
    for (auto& x : v) x *= 0.35355339f;  // 1/sqrt(8)
}
} // namespace

void Reverb::prepare(double sampleRate) {
    sampleRate_ = sampleRate;
    for (int i = 0; i < kLines; ++i) {
        const auto n = static_cast<std::size_t>(i);
        length_[n] = std::max(1, static_cast<int>(kLengthMs[n] * 0.001 * sampleRate));
        lines_[n].assign(static_cast<std::size_t>(length_[n]), 0.0f);
    }
    const auto pre = static_cast<std::size_t>(std::max(1.0, kPredelayMs * 0.001 * sampleRate));
    predelayL_.assign(pre, 0.0f);
    predelayR_.assign(pre, 0.0f);
    reset();
    updateCoefficients();
}

void Reverb::reset() {
    for (auto& l : lines_) std::fill(l.begin(), l.end(), 0.0f);
    std::fill(predelayL_.begin(), predelayL_.end(), 0.0f);
    std::fill(predelayR_.begin(), predelayR_.end(), 0.0f);
    pos_.fill(0);
    lp_.fill(0.0f);
    predelayPos_ = 0;
}

void Reverb::setDecay(float t60Seconds) {
    if (t60Seconds == t60_) return;
    t60_ = t60Seconds;
    updateCoefficients();
}

void Reverb::setTone(float tone) {
    if (tone == tone_) return;
    tone_ = tone;
    updateCoefficients();
}

void Reverb::updateCoefficients() {
    for (int i = 0; i < kLines; ++i) {
        const auto n = static_cast<std::size_t>(i);
        // Each pass through a line must lose its share of 60 dB over t60.
        gain_[n] = static_cast<float>(std::pow(10.0, -3.0 * length_[n] / (std::max(t60_, 0.05f) * sampleRate_)));
    }
    // Wet energy grows with the decay time; scale the send so a long reverb is
    // longer, not louder.
    inputGain_ = std::min(1.0f, std::sqrt(kReferenceT60 / std::max(t60_, 0.05f)));
    const double cutoff = 1500.0 * std::pow(9000.0 / 1500.0, static_cast<double>(tone_));
    lpCoef_ = static_cast<float>(std::exp(-2.0 * 3.14159265358979 * cutoff / sampleRate_));
}

void Reverb::process(const float* inL, const float* inR, float* outL, float* outR, int numSamples) {
    const int pre = static_cast<int>(predelayL_.size());
    for (int i = 0; i < numSamples; ++i) {
        const auto pp = static_cast<std::size_t>(predelayPos_);
        const float l = predelayL_[pp], r = predelayR_[pp];
        predelayL_[pp] = inL[i];
        predelayR_[pp] = inR[i];
        predelayPos_ = (predelayPos_ + 1) % pre;

        std::array<float, kLines> v{};
        for (int k = 0; k < kLines; ++k) {
            const auto n = static_cast<std::size_t>(k);
            const float out = lines_[n][static_cast<std::size_t>(pos_[n])];
            lp_[n] = out + lpCoef_ * (lp_[n] - out);  // damping inside the loop
            // Flush the dying tail: subnormals are a slow path on x86, and
            // WebAssembly cannot switch them off.
            if (std::fabs(lp_[n]) < kTiny) lp_[n] = 0.0f;
            v[n] = lp_[n] * gain_[n];
        }
        float wl = 0, wr = 0;
        for (int k = 0; k < kLines; k += 2) {
            wl += v[static_cast<std::size_t>(k)];
            wr += v[static_cast<std::size_t>(k + 1)];
        }
        hadamard(v);
        for (int k = 0; k < kLines; ++k) {
            const auto n = static_cast<std::size_t>(k);
            const float in = ((k % 2 == 0) ? l : r) * inputGain_;
            lines_[n][static_cast<std::size_t>(pos_[n])] = v[n] + in;
            pos_[n] = (pos_[n] + 1) % length_[n];
        }
        outL[i] = wl * 0.5f;
        outR[i] = wr * 0.5f;
    }
}

} // namespace resonant
