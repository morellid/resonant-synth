#pragma once

// One struck voice: a smooth mallet pulse excites a bank of decaying modes.
// Each mode is a complex one-pole resonator (z = p*z + x, output = Im z): its
// impulse response starts at zero, and changing its decay never jumps the
// output, which is what keeps retriggers and releases free of clicks.

#include <array>
#include <cstdint>

namespace resonant {

// Filled by the Engine from the parameter table (params.h holds the defaults).
struct VoiceParams {
    float hardness = 0, brightness = 0, velocityTone = 0, contact = 0;
    float decay = 1;  // s
    float damping = 0, inharmonic = 0, width = 0;
    float release = 1;  // s
};

class ModalVoice {
public:
    static constexpr int kModes = 16;
    static constexpr int kDoublets = 4;   // the lowest modes get a slightly detuned twin
    static constexpr int kBody = 3;       // short wooden resonances excited by the contact

    void prepare(double sampleRate);

    // Strike. The same note on a sounding voice is struck again without
    // resetting the modes (as a real bar would be). A different note on a
    // sounding voice fades the old one out over a few ms first.
    void strike(int note, float velocity, const VoiceParams& p, unsigned long long age);
    void release(float releaseSeconds);
    void kill();  // silence immediately

    // Adds into left/right.
    void render(float* left, float* right, int numSamples);

    bool active() const { return state_ != State::Idle; }
    bool releasing() const { return state_ == State::Releasing; }
    int note() const { return note_; }
    unsigned long long age() const { return age_; }

    // Mode frequencies relative to the fundamental; exposed for tests.
    static float modeRatio(int k, float inharmonic);

private:
    enum class State { Idle, Sounding, Releasing, Fading };

    void begin(int note, float velocity, const VoiceParams& p);
    void excite(float velocity, const VoiceParams& p);

    double sampleRate_ = 48000.0;
    State state_ = State::Idle;
    int note_ = -1;
    unsigned long long age_ = 0;

    struct Mode {
        float zr = 0, zi = 0;   // state
        float pr = 0, pi = 0;   // pole r*e^{iw}
        float amp = 0;          // input gain
        float gainL = 0, gainR = 0;
    };
    // Slots are fixed: modes_[k] is mode k, modes_[kModes + j] is the twin of
    // mode j. A retrigger therefore keeps every state on its own pan and pitch.
    // Real bars and strings have such near-degenerate pairs; their slow beating
    // is the gentle internal motion of the tail.
    std::array<Mode, kModes + kDoublets> modes_{};
    int numModes_ = 0, numDoublets_ = 0;
    std::array<Mode, kBody> body_{};

    // Excitation: raised-cosine pulse, plus a contact noise burst sent direct.
    int pulseLen_ = 0, pulsePos_ = 0;
    float pulseNorm_ = 0;
    float contactGain_ = 0, contactLp_ = 0, contactLp2_ = 0, contactCoef_ = 0;  // two poles: 12 dB/oct
    uint32_t noise_ = 0x12345678u;

    // Damper: extra per-sample decay applied to the mode states, so lifting it
    // again (retrigger during release) is as continuous as applying it.
    float damperCoef_ = 1.0f;
    float envelope_ = 0;  // sum of mode magnitudes, to detect the end of the tail

    // Voice stealing: fade, then start the pending note.
    float fade_ = 1.0f, fadeStep_ = 0.0f;
    int pendingNote_ = -1;
    float pendingVelocity_ = 0;
    VoiceParams pendingParams_{};
    float pendingRelease_ = -1;  // a note-off that arrived during the fade (s), or -1
};

} // namespace resonant
