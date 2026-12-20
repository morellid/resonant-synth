#include "resonant/engine.h"

#include <algorithm>
#include <cmath>

namespace resonant {

Param paramFromId(std::string_view id) {
    for (std::size_t i = 0; i < kParams.size(); ++i)
        if (kParams[i].id == id) return static_cast<Param>(i);
    return Param::Count;
}

Engine::Engine() {
    for (std::size_t i = 0; i < kParams.size(); ++i) values_[i] = kParams[i].def;
}

void Engine::prepare(double sampleRate, int maxVoices) {
    sampleRate_ = sampleRate;
    maxVoices_ = std::clamp(maxVoices, 1, kMaxVoicesLimit);
    for (auto& v : voices_) v.prepare(sampleRate);
    reverb_.prepare(sampleRate);
    reverb_.setDecay(param(Param::ReverbDecay));
    reverb_.setTone(param(Param::ReverbTone));
    levelGain_ = std::pow(10.0f, param(Param::Level) / 20.0f);
    mix_ = param(Param::ReverbMix);
}

void Engine::setParam(Param p, float value) {
    const auto& s = spec(p);
    values_[static_cast<std::size_t>(p)] = std::clamp(value, s.min, s.max);
}

VoiceParams Engine::voiceParams() const {
    VoiceParams v;
    v.hardness = param(Param::Hardness);
    v.brightness = param(Param::Brightness);
    v.velocityTone = param(Param::VelocityTone);
    v.contact = param(Param::Contact);
    v.decay = param(Param::Decay);
    v.damping = param(Param::Damping);
    v.inharmonic = param(Param::Inharmonic);
    v.width = param(Param::Width);
    v.release = param(Param::Release);
    return v;
}

int Engine::pickVoice(int note) {
    int idle = -1, oldestReleasing = -1, oldest = -1;
    for (int i = 0; i < maxVoices_; ++i) {
        const auto& v = voices_[static_cast<std::size_t>(i)];
        if (v.active() && v.note() == note) return i;  // strike the same bar again
        if (!v.active()) {
            if (idle < 0) idle = i;
        } else if (v.releasing()) {
            if (oldestReleasing < 0 || v.age() < voices_[static_cast<std::size_t>(oldestReleasing)].age())
                oldestReleasing = i;
        } else if (oldest < 0 || v.age() < voices_[static_cast<std::size_t>(oldest)].age()) {
            oldest = i;
        }
    }
    if (idle >= 0) return idle;
    if (oldestReleasing >= 0) return oldestReleasing;
    return oldest;
}

void Engine::noteOn(int note, float velocity) {
    if (note < 0 || note > 127) return;
    if (velocity <= 0.0f) {
        noteOff(note);
        return;
    }
    const int i = pickVoice(note);
    voices_[static_cast<std::size_t>(i)].strike(note, velocity, voiceParams(), ++noteCounter_);
}

void Engine::noteOff(int note) {
    for (int i = 0; i < maxVoices_; ++i) {
        auto& v = voices_[static_cast<std::size_t>(i)];
        if (v.active() && v.note() == note) v.release(param(Param::Release));
    }
}

void Engine::allNotesOff() {
    for (int i = 0; i < maxVoices_; ++i) voices_[static_cast<std::size_t>(i)].release(param(Param::Release));
}

void Engine::reset() {
    for (auto& v : voices_) v.kill();
    reverb_.reset();
}

int Engine::activeVoices() const {
    int n = 0;
    for (int i = 0; i < maxVoices_; ++i) n += voices_[static_cast<std::size_t>(i)].active() ? 1 : 0;
    return n;
}

void Engine::process(float* left, float* right, int numSamples) {
    reverb_.setDecay(param(Param::ReverbDecay));
    reverb_.setTone(param(Param::ReverbTone));
    const float targetGain = std::pow(10.0f, param(Param::Level) / 20.0f);
    const float targetMix = param(Param::ReverbMix);

    for (int start = 0; start < numSamples; start += kChunk) {
        const int n = std::min(kChunk, numSamples - start);
        float* l = left + start;
        float* r = right + start;
        std::fill(l, l + n, 0.0f);
        std::fill(r, r + n, 0.0f);
        for (int i = 0; i < maxVoices_; ++i) voices_[static_cast<std::size_t>(i)].render(l, r, n);

        // Reverb runs even at mix 0, so its tail is ready when the mix comes up.
        reverb_.process(l, r, wetL_.data(), wetR_.data(), n);

        // Level and mix glide across the chunk so automation does not zipper.
        const float step = (targetGain - levelGain_) / static_cast<float>(n);
        const float mixStep = (targetMix - mix_) / static_cast<float>(n);
        for (int j = 0; j < n; ++j) {
            levelGain_ += step;
            mix_ += mixStep;
            // Equal-power dry/wet, so turning the space up does not just turn it louder.
            const float dryGain = std::cos(mix_ * 1.5707963f);
            const float wetGain = std::sin(mix_ * 1.5707963f);
            const auto s = static_cast<std::size_t>(j);
            l[j] = (l[j] * dryGain + wetL_[s] * wetGain) * levelGain_;
            r[j] = (r[j] * dryGain + wetR_[s] * wetGain) * levelGain_;
        }
    }
}

} // namespace resonant
