#include "resonant/modal_voice.h"

#include <algorithm>
#include <cmath>

namespace resonant {

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kSilence = 1e-5f;     // -100 dB: the tail is over
constexpr float kStealFadeMs = 3.0f;

// Free-free bar: beta_k = (2k+1)*pi/2 for k >= 1 (beta_0 = 4.730 exactly).
constexpr std::array<float, ModalVoice::kModes> kBarBeta{
    4.7300f, 7.8532f, 10.9956f, 14.1372f, 17.2788f, 20.4204f, 23.5619f, 26.7035f,
    29.8451f, 32.9867f, 36.1283f, 39.2699f, 42.4115f, 45.5531f, 48.6947f, 51.8363f};

float t60ToRadius(float seconds, double sampleRate) {
    // amplitude falls by 60 dB (factor 1000) in `seconds`
    return static_cast<float>(std::pow(10.0, -3.0 / (std::max(seconds, 1e-3f) * sampleRate)));
}

float lerp(float a, float b, float t) { return a + (b - a) * t; }

} // namespace

float ModalVoice::modeRatio(int k, float inharmonic) {
    const float harmonic = static_cast<float>(k + 1);
    const float b = kBarBeta[static_cast<std::size_t>(k)] / kBarBeta[0];
    return lerp(harmonic, b * b, inharmonic);
}

void ModalVoice::prepare(double sampleRate) {
    sampleRate_ = sampleRate;
    kill();
}

void ModalVoice::kill() {
    state_ = State::Idle;
    note_ = -1;
    for (auto& m : modes_) m = Mode{};
    for (auto& b : body_) b = Mode{};
    numModes_ = numDoublets_ = 0;
    pulsePos_ = pulseLen_ = 0;
    contactLp_ = contactLp2_ = 0;
    damperCoef_ = 1.0f;
    envelope_ = 0;
    fade_ = 1.0f;
    fadeStep_ = 0;
    pendingNote_ = -1;
    pendingRelease_ = -1;
}

void ModalVoice::strike(int note, float velocity, const VoiceParams& p, unsigned long long age) {
    age_ = age;
    if (state_ == State::Idle) {
        begin(note, velocity, p);
    } else if (note == note_ && state_ != State::Fading) {
        excite(velocity, p);  // strike the ringing bar again
        damperCoef_ = 1.0f;
        state_ = State::Sounding;
    } else {
        // Steal: fade out what is ringing, then start the new note.
        pendingNote_ = note;
        pendingVelocity_ = velocity;
        pendingParams_ = p;
        pendingRelease_ = -1;
        if (state_ != State::Fading) {
            state_ = State::Fading;
            fadeStep_ = 1.0f / (kStealFadeMs * 0.001f * static_cast<float>(sampleRate_));
        }
        note_ = note;  // the engine sees the voice as already owned by the new note
    }
}

void ModalVoice::begin(int note, float velocity, const VoiceParams& p) {
    for (auto& m : modes_) m = Mode{};
    for (auto& b : body_) b = Mode{};
    note_ = note;
    state_ = State::Sounding;
    damperCoef_ = 1.0f;
    fade_ = 1.0f;
    fadeStep_ = 0;
    pendingNote_ = -1;
    pendingRelease_ = -1;
    excite(velocity, p);
}

void ModalVoice::excite(float velocity, const VoiceParams& p) {
    const float sr = static_cast<float>(sampleRate_);
    const float f0 = 440.0f * std::pow(2.0f, (static_cast<float>(note_) - 69.0f) / 12.0f);
    const float vel = std::clamp(velocity, 0.0f, 1.0f);

    // Velocity moves tone: a soft strike is a softer (longer, darker) mallet.
    // No two strikes are identical: a little jitter in mallet and modes, from
    // the voice's own noise generator (deterministic, so renders repeat).
    auto jitter = [this](float amount) {
        noise_ = noise_ * 1664525u + 1013904223u;
        return 1.0f + amount * (static_cast<float>(noise_ >> 8) * (2.0f / 16777216.0f) - 1.0f);
    };

    const float vt = p.velocityTone;
    const float hardness = std::clamp((p.hardness + vt * (vel - 0.7f) * 0.6f) * jitter(0.06f), 0.0f, 1.0f);
    const float brightness = std::clamp(p.brightness * (1.0f - vt * (1.0f - vel) * 0.8f), 0.0f, 1.0f);

    // Contact time from 4 ms (felt) to 0.25 ms (hard), log-spaced. A raised
    // cosine of length T passes little above ~1/T, so this is the tone control.
    // Contact time also follows the pitch, partly: a fixed pulse that suits
    // middle C filtered the treble away (a soft patch lost 15 dB an octave up,
    // ~30 dB at E6). Full tracking kept the level flat but made every patch
    // bright and present in the treble (Davide, 2026-12-21: "troppi acuti").
    // Half tracking keeps a gentle, warm taper while the treble stays audible.
    const float contactTrack = std::clamp(std::pow(261.6f / f0, 0.5f), 0.15f, 1.6f);
    const float contactSec = 0.004f * std::pow(0.25f / 4.0f, hardness) * contactTrack;
    pulseLen_ = std::max(2, static_cast<int>(contactSec * sr));
    pulsePos_ = 0;
    pulseNorm_ = 2.0f / static_cast<float>(pulseLen_);  // raised cosine sums to len/2

    // Velocity changes tone first: loudness grows gently, brightness does the rest.
    const float gain = std::pow(vel, 1.2f);

    // Higher notes ring shorter, as on real bars and strings.
    const float keyTrack = std::clamp(std::pow(261.6f / f0, 0.35f), 0.25f, 2.5f);
    const float decay = p.decay * keyTrack;
    // A soft strike is also a more muffled one; a firm one shows rougher overtones.
    const float damping = std::clamp(p.damping + vt * (1.0f - vel) * 0.25f, 0.0f, 1.0f);
    const float slope = lerp(2.2f, 0.4f, brightness);  // amplitude ~ k^-slope

    // Normalise so the sum of the mode gains is the strike gain: the peak of a
    // voice then stays near `gain` whatever the brightness.
    float ampSum = 0;
    for (int k = 0; k < kModes; ++k)
        ampSum += std::pow(static_cast<float>(k + 1), -slope) * (k < kDoublets ? 1.5f : 1.0f);  // twins add half

    // Upper notes drift towards harmonic: a small string rather than a chime.
    const float inharmonic = std::clamp(p.inharmonic + vt * vel * 0.08f, 0.0f, 1.0f) *
                             std::clamp(std::sqrt(523.3f / f0), 0.3f, 1.0f);

    const float nyquistGuard = std::min(0.45f * sr, 18000.0f);
    numModes_ = 0;
    for (int k = 0; k < kModes; ++k) {
        const float ratio = modeRatio(k, inharmonic);
        // The fundamental stays exactly in tune; upper modes wander by a cent or two.
        const float f = f0 * ratio * (k == 0 ? 1.0f : jitter(0.0012f));
        if (f >= nyquistGuard) break;
        auto& m = modes_[static_cast<std::size_t>(k)];
        const float t60 = decay * std::pow(1.0f / ratio, damping * 1.5f) * jitter(0.1f);
        const float r = t60ToRadius(t60, sampleRate_);
        const float w = 2.0f * kPi * f / sr;
        m.pr = r * std::cos(w);
        m.pi = r * std::sin(w);
        m.amp = gain * std::pow(static_cast<float>(k + 1), -slope) / ampSum * jitter(0.08f);
        // The fundamental stays centred; upper modes alternate sides.
        const float side = (k == 0) ? 0.0f : ((k % 2) ? 1.0f : -1.0f);
        const float pos = p.width * side * std::min(1.0f, 0.3f + 0.1f * static_cast<float>(k));
        const float angle = 0.25f * kPi * (1.0f + pos);
        m.gainL = std::cos(angle) * 1.41421356f;
        m.gainR = std::sin(angle) * 1.41421356f;
        numModes_ = k + 1;
    }
    for (int k = numModes_; k < kModes; ++k) modes_[static_cast<std::size_t>(k)] = Mode{};

    // Twins: half the level, a fraction of a hertz to a hertz and a half away.
    numDoublets_ = std::min(kDoublets, numModes_);
    for (int j = 0; j < numDoublets_; ++j) {
        const auto& m = modes_[static_cast<std::size_t>(j)];
        auto& d = modes_[static_cast<std::size_t>(kModes + j)];
        const float beatHz = 0.4f + 1.2f * (jitter(1.0f) * 0.5f);
        const float rot = 2.0f * kPi * beatHz / sr;
        // Rotate the pole by the beat frequency: same radius, slightly higher pitch.
        d.pr = m.pr * std::cos(rot) - m.pi * std::sin(rot);
        d.pi = m.pr * std::sin(rot) + m.pi * std::cos(rot);
        d.amp = m.amp * 0.5f;
        d.gainL = m.gainL;
        d.gainR = m.gainR;
    }

    // Body: the knock of the mallet on wood, a few short low resonances.
    constexpr std::array<float, kBody> kBodyHz{190.0f, 480.0f, 1150.0f};
    constexpr std::array<float, kBody> kBodyT60{0.09f, 0.06f, 0.04f};
    for (int b = 0; b < kBody; ++b) {
        auto& m = body_[static_cast<std::size_t>(b)];
        const float r = t60ToRadius(kBodyT60[static_cast<std::size_t>(b)], sampleRate_);
        const float w = 2.0f * kPi * kBodyHz[static_cast<std::size_t>(b)] * jitter(0.03f) / sr;
        m.pr = r * std::cos(w);
        m.pi = r * std::sin(w);
        m.amp = (1.0f - r);  // unity gain at resonance
        m.gainL = m.gainR = 1.0f;
    }

    contactGain_ = p.contact * gain;
    contactCoef_ = std::exp(-2.0f * kPi * lerp(400.0f, 3000.0f, hardness) / sr);  // a dark thud
}

void ModalVoice::release(float releaseSeconds) {
    if (state_ == State::Fading) {
        pendingRelease_ = releaseSeconds;  // applied once the pending note starts
        return;
    }
    if (state_ != State::Sounding) return;
    state_ = State::Releasing;
    damperCoef_ = t60ToRadius(releaseSeconds, sampleRate_);
}

void ModalVoice::render(float* left, float* right, int numSamples) {
    if (state_ == State::Idle) return;

    for (int i = 0; i < numSamples; ++i) {
        float x = 0.0f, contact = 0.0f;
        if (pulsePos_ < pulseLen_) {
            const float phase = static_cast<float>(pulsePos_) / static_cast<float>(pulseLen_);
            const float env = 0.5f - 0.5f * std::cos(2.0f * kPi * phase);
            x = env * pulseNorm_;
            noise_ = noise_ * 1664525u + 1013904223u;
            const float white = static_cast<float>(static_cast<int32_t>(noise_)) * (1.0f / 2147483648.0f);
            contactLp_ = white + contactCoef_ * (contactLp_ - white);
            contactLp2_ = contactLp_ + contactCoef_ * (contactLp2_ - contactLp_);
            contact = contactLp2_ * env * contactGain_;
            ++pulsePos_;
        }

        // The contact noise rings the body; a little of it is heard directly.
        float knock = 0.3f * contact;
        for (auto& b : body_) {
            const float zr = b.pr * b.zr - b.pi * b.zi + contact * b.amp;
            const float zi = b.pr * b.zi + b.pi * b.zr;
            b.zr = zr;
            b.zi = zi;
            knock += zi * 4.0f;
        }

        float outL = knock, outR = knock;
        auto ring = [&](Mode& m) {
            const float pr = m.pr * damperCoef_, pi = m.pi * damperCoef_;
            const float zr = pr * m.zr - pi * m.zi + x * m.amp;
            const float zi = pr * m.zi + pi * m.zr;
            m.zr = zr;
            m.zi = zi;
            outL += zi * m.gainL;
            outR += zi * m.gainR;
        };
        for (int k = 0; k < numModes_; ++k) ring(modes_[static_cast<std::size_t>(k)]);
        for (int j = 0; j < numDoublets_; ++j) ring(modes_[static_cast<std::size_t>(kModes + j)]);

        if (state_ == State::Fading) {
            outL *= fade_;
            outR *= fade_;
            fade_ -= fadeStep_;
            if (fade_ <= 0.0f) {
                const float pendingRelease = pendingRelease_;
                begin(pendingNote_, pendingVelocity_, pendingParams_);
                if (pendingRelease >= 0) release(pendingRelease);
            }
        }
        left[i] += outL;
        right[i] += outR;
    }

    // End of the tail: total mode magnitude below -100 dB once the strike is over.
    // Fast upper modes die long before the fundamental (above all with the
    // pedal down); flush them before they turn denormal, which is slow on
    // hosts and in WebAssembly, where nothing sets flush-to-zero.
    envelope_ = 0;
    for (auto& m : modes_) {
        if (std::fabs(m.zr) < 1e-15f && std::fabs(m.zi) < 1e-15f) m.zr = m.zi = 0;
        envelope_ += std::sqrt(m.zr * m.zr + m.zi * m.zi);
    }
    for (auto& b : body_) {
        if (std::fabs(b.zr) < 1e-15f && std::fabs(b.zi) < 1e-15f) b.zr = b.zi = 0;
        envelope_ += std::sqrt(b.zr * b.zr + b.zi * b.zi);
    }
    if (pulsePos_ >= pulseLen_ && envelope_ < kSilence && state_ != State::Fading) kill();
}

} // namespace resonant
