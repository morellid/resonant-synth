#include "resonant/sympathetic.h"

#include <algorithm>
#include <cmath>

namespace resonant {

namespace {
constexpr float kPi = 3.14159265358979f;
constexpr float kDamperT60 = 0.12f;  // a felt damper stops a string in about a tenth of a second
constexpr float kDenormal = 1e-15f;

float t60ToRadius(float seconds, double sampleRate) {
    return static_cast<float>(std::pow(10.0, -3.0 / (std::max(seconds, 1e-3f) * sampleRate)));
}
} // namespace

void Sympathetic::prepare(double sampleRate) {
    sampleRate_ = sampleRate;
    damper_ = t60ToRadius(kDamperT60, sampleRate);
    appliedDecay_ = appliedWidth_ = -1.0f;
    for (auto& s : strings_) s.free = false;
    reset();
    updatePoles();
}

void Sympathetic::reset() {
    for (auto& s : strings_)
        for (auto& p : s.partials) p.zr = p.zi = 0;
}

void Sympathetic::setDecay(float seconds) { decay_ = seconds; }

void Sympathetic::setFree(int note, bool free) {
    if (note < kLowNote || note > kHighNote) return;
    strings_[static_cast<std::size_t>(note - kLowNote)].free = free;
}

void Sympathetic::updatePoles() {
    const float sr = static_cast<float>(sampleRate_);
    const float nyquistGuard = std::min(0.45f * sr, 18000.0f);
    for (int n = 0; n < kStrings; ++n) {
        auto& s = strings_[static_cast<std::size_t>(n)];
        const int note = kLowNote + n;
        const float f0 = 440.0f * std::pow(2.0f, (static_cast<float>(note) - 69.0f) / 12.0f);
        // Like the voices: higher strings ring shorter. A string rings a little
        // longer than a struck note, which is what lets the halo outlast it.
        const float keyTrack = std::clamp(std::pow(261.6f / f0, 0.35f), 0.25f, 2.5f);
        const float t60 = std::max(1.0f, decay_ * 1.3f) * keyTrack;
        s.numPartials = 0;
        for (int k = 0; k < kPartials; ++k) {
            const float f = f0 * static_cast<float>(k + 1);
            if (f >= nyquistGuard) break;
            auto& p = s.partials[static_cast<std::size_t>(k)];
            const float r = t60ToRadius(t60 / std::sqrt(static_cast<float>(k + 1)), sampleRate_);
            const float w = 2.0f * kPi * f / sr;
            p.pr = r * std::cos(w);
            p.pi = r * std::sin(w);
            p.in = (1.0f - r) / static_cast<float>(k + 1);
            s.numPartials = k + 1;
        }
        for (int k = s.numPartials; k < kPartials; ++k) s.partials[static_cast<std::size_t>(k)] = Partial{};
        // Low strings to the left, high to the right, as a pianist hears them.
        const float pos = width_ * (2.0f * static_cast<float>(n) / static_cast<float>(kStrings - 1) - 1.0f);
        const float angle = 0.25f * kPi * (1.0f + pos);
        s.gainL = std::cos(angle) * 1.41421356f;
        s.gainR = std::sin(angle) * 1.41421356f;
    }
    appliedDecay_ = decay_;
    appliedWidth_ = width_;
}

void Sympathetic::process(const float* drive, float* left, float* right, int numSamples, float amount) {
    if (amount <= 0.0f) {  // off: no cost, and nothing stale left to resume
        reset();
        return;
    }
    if (decay_ != appliedDecay_ || width_ != appliedWidth_) updatePoles();  // keeps the states: no step
    // The resonators are normalised to unity at resonance; a string driven by a
    // note at its own pitch then reaches a fraction of that note's level. The
    // gain puts a full amount at about the level of the strings of a real
    // piano with the pedal down: present, never a second instrument.
    const float gain = 2.5f * amount;
    for (auto& s : strings_) {
        const float d = s.free ? 1.0f : damper_;
        for (int k = 0; k < s.numPartials; ++k) {
            auto& p = s.partials[static_cast<std::size_t>(k)];
            const float pr = p.pr * d, pi = p.pi * d;
            float zr = p.zr, zi = p.zi;
            for (int i = 0; i < numSamples; ++i) {
                const float nr = pr * zr - pi * zi + drive[i] * p.in;
                zi = pr * zi + pi * zr;
                zr = nr;
                const float out = zi * gain;
                left[i] += out * s.gainL;
                right[i] += out * s.gainR;
            }
            // Flush what a damped string leaves behind before it turns denormal.
            if (std::fabs(zr) < kDenormal && std::fabs(zi) < kDenormal) zr = zi = 0;
            p.zr = zr;
            p.zi = zi;
        }
    }
}

} // namespace resonant
