#pragma once

// Sympathetic resonance: a bank of undamped "strings" that the dry sound of the
// voices sets ringing, as the strings of a piano do when the sustain pedal is
// down. A string rings only where something played contains its frequencies,
// so a repeated triad leaves a halo of its own notes under whatever moves on
// top of it.
//
// Each string is a few harmonic partials, each a complex one-pole resonator
// like the voice modes. Its damper is an extra per-sample decay applied to the
// state, so it can fall and lift again without a step in the output.

#include <array>

namespace resonant {

class Sympathetic {
public:
    static constexpr int kLowNote = 36;   // C2
    static constexpr int kHighNote = 96;  // C7
    static constexpr int kStrings = kHighNote - kLowNote + 1;
    static constexpr int kPartials = 3;

    void prepare(double sampleRate);
    void reset();

    // T60 of an undamped string's fundamental, seconds (the voice's Decay).
    void setDecay(float seconds);
    void setWidth(float width) { width_ = width; }

    // A string is free (undamped) while its key is held or the pedal is down.
    void setFree(int note, bool free);

    // Adds the strings' sound into left/right. `drive` is the dry mono signal
    // that excites them; `amount` (0..1) scales what is added.
    void process(const float* drive, float* left, float* right, int numSamples, float amount);

private:
    void updatePoles();

    struct Partial {
        float zr = 0, zi = 0;
        float pr = 0, pi = 0;
        float in = 0;  // input gain: unity at resonance for the free string
    };
    struct String {
        std::array<Partial, kPartials> partials{};
        int numPartials = 0;
        bool free = false;
        float gainL = 1, gainR = 1;
    };

    double sampleRate_ = 48000.0;
    float decay_ = 3.5f, appliedDecay_ = -1.0f;
    float width_ = 0.5f, appliedWidth_ = -1.0f;
    float damper_ = 1.0f;  // per-sample decay of a damped string
    std::array<String, kStrings> strings_{};
};

} // namespace resonant
