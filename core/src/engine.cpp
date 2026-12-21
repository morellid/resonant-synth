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
    strings_.prepare(sampleRate);
    for (int n = 0; n < 128; ++n) updateString(n);
    reverb_.setDecay(param(Param::ReverbDecay));
    reverb_.setTone(param(Param::ReverbTone));
    levelGain_ = std::pow(10.0f, param(Param::Level) / 20.0f);
    dryGain_ = std::cos(param(Param::ReverbMix) * 1.5707963f);
    wetGain_ = std::sin(param(Param::ReverbMix) * 1.5707963f);
    smoothCoef_ = static_cast<float>(std::exp(-1.0 / (0.01 * sampleRate)));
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

void Engine::updateString(int note) {
    strings_.setFree(note, sustain_ || held_[static_cast<std::size_t>(note)]);
}

void Engine::noteOn(int note, float velocity) {
    if (note < 0 || note > 127) return;
    if (velocity <= 0.0f) {
        noteOff(note);
        return;
    }
    held_[static_cast<std::size_t>(note)] = true;
    updateString(note);
    const int i = pickVoice(note);
    voices_[static_cast<std::size_t>(i)].strike(note, velocity, voiceParams(), ++noteCounter_);
}

void Engine::noteOff(int note) {
    if (note < 0 || note > 127) return;
    held_[static_cast<std::size_t>(note)] = false;
    updateString(note);
    if (sustain_) return;  // the pedal holds it; lifting the pedal releases it
    for (int i = 0; i < maxVoices_; ++i) {
        auto& v = voices_[static_cast<std::size_t>(i)];
        if (v.active() && v.note() == note) v.release(param(Param::Release));
    }
}

void Engine::setSustain(bool down) {
    if (down == sustain_) return;
    sustain_ = down;
    for (int n = 0; n < 128; ++n) updateString(n);
    if (down) return;
    for (int i = 0; i < maxVoices_; ++i) {
        auto& v = voices_[static_cast<std::size_t>(i)];
        if (v.active() && v.note() >= 0 && !held_[static_cast<std::size_t>(v.note())])
            v.release(param(Param::Release));
    }
}

void Engine::allNotesOff() {
    sustain_ = false;
    held_.fill(false);
    for (int n = 0; n < 128; ++n) updateString(n);
    for (int i = 0; i < maxVoices_; ++i) voices_[static_cast<std::size_t>(i)].release(param(Param::Release));
}

void Engine::reset() {
    for (auto& v : voices_) v.kill();
    sustain_ = false;
    held_.fill(false);
    for (int n = 0; n < 128; ++n) updateString(n);
    strings_.reset();
    reverb_.reset();
}

int Engine::activeVoices() const {
    int n = 0;
    for (int i = 0; i < maxVoices_; ++i) n += voices_[static_cast<std::size_t>(i)].active() ? 1 : 0;
    return n;
}

namespace {
// Transparent below 0.8 (about -2 dBFS); above, a smooth knee that never
// reaches 1. A safety net for wet patches and fast rolls, not a sound.
float softCeiling(float x) {
    constexpr float knee = 0.8f, room = 1.0f - knee;
    const float a = std::fabs(x);
    if (a <= knee) return x;
    const float over = (a - knee) / room;
    return std::copysign(knee + room * over / (1.0f + over), x);
}
} // namespace

void Engine::process(float* left, float* right, int numSamples) {
    reverb_.setDecay(param(Param::ReverbDecay));
    reverb_.setTone(param(Param::ReverbTone));
    const float targetGain = std::pow(10.0f, param(Param::Level) / 20.0f);
    // Equal-power dry/wet, so turning the space up does not just turn it louder.
    const float mix = param(Param::ReverbMix);
    const float targetDry = std::cos(mix * 1.5707963f);
    const float targetWet = std::sin(mix * 1.5707963f);

    for (int start = 0; start < numSamples; start += kChunk) {
        const int n = std::min(kChunk, numSamples - start);
        float* l = left + start;
        float* r = right + start;
        std::fill(l, l + n, 0.0f);
        std::fill(r, r + n, 0.0f);
        for (int i = 0; i < maxVoices_; ++i) voices_[static_cast<std::size_t>(i)].render(l, r, n);

        // The strings hear the dry voices and add to them, before the room.
        strings_.setDecay(param(Param::Decay));
        strings_.setWidth(param(Param::Width));
        for (int j = 0; j < n; ++j) drive_[static_cast<std::size_t>(j)] = 0.5f * (l[j] + r[j]);
        strings_.process(drive_.data(), l, r, n, param(Param::Sympathetic));

        // Reverb runs even at mix 0, so its tail is ready when the mix comes up.
        reverb_.process(l, r, wetL_.data(), wetR_.data(), n);

        for (int j = 0; j < n; ++j) {
            // Glide over ~10 ms whatever the chunk size, so automation never steps.
            levelGain_ = targetGain + smoothCoef_ * (levelGain_ - targetGain);
            dryGain_ = targetDry + smoothCoef_ * (dryGain_ - targetDry);
            wetGain_ = targetWet + smoothCoef_ * (wetGain_ - targetWet);
            const auto s = static_cast<std::size_t>(j);
            l[j] = softCeiling((l[j] * dryGain_ + wetL_[s] * wetGain_) * levelGain_);
            r[j] = softCeiling((r[j] * dryGain_ + wetR_[s] * wetGain_) * levelGain_);
        }
    }
}

} // namespace resonant
