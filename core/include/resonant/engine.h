#pragma once

// Real-time instrument core: no JUCE, no threads, no I/O, no allocation after
// prepare(). The same code runs in the plugin, the render CLI and WebAssembly.
//
// Events are not timestamped here: the caller splits the block at each event
// (render up to the event, apply it, continue), which gives sample accuracy
// without an event queue in the core.

#include "resonant/modal_voice.h"
#include "resonant/params.h"
#include "resonant/reverb.h"
#include "resonant/sympathetic.h"

#include <array>

namespace resonant {

class Engine {
public:
    static constexpr int kMaxVoicesLimit = 32;

    Engine();  // every parameter at its default

    // Allocates. Call before audio starts and whenever the sample rate changes.
    void prepare(double sampleRate, int maxVoices = 16);

    void setParam(Param p, float value);   // clamped to the spec range
    float param(Param p) const { return values_[static_cast<std::size_t>(p)]; }

    void noteOn(int note, float velocity); // velocity 0..1; 0 means note-off
    void noteOff(int note);
    // Sustain pedal (MIDI CC64). While it is down a note-off leaves the note
    // ringing and every sympathetic string is free; lifting it releases the
    // notes whose keys are up.
    void setSustain(bool down);
    bool sustain() const { return sustain_; }
    void allNotesOff();                    // lift the pedal and release every voice (dampers)
    void reset();                          // silence now: voices, strings and reverb tail

    // Adds nothing: overwrites left/right with numSamples of output.
    void process(float* left, float* right, int numSamples);

    int activeVoices() const;
    int maxVoices() const { return maxVoices_; }

private:
    VoiceParams voiceParams() const;
    int pickVoice(int note);

    double sampleRate_ = 48000.0;
    int maxVoices_ = 16;
    std::array<float, static_cast<std::size_t>(Param::Count)> values_{};
    std::array<ModalVoice, kMaxVoicesLimit> voices_{};
    unsigned long long noteCounter_ = 0;  // age of each voice, for stealing
    void updateString(int note);

    Reverb reverb_;
    Sympathetic strings_;
    std::array<bool, 128> held_{};         // keys down, whatever the pedal does
    bool sustain_ = false;
    static constexpr int kChunk = 256;     // internal block: fixed scratch, any host size
    std::array<float, kChunk> wetL_{}, wetR_{}, drive_{};
    float levelGain_ = 0.25f, dryGain_ = 1.0f, wetGain_ = 0.0f;  // smoothed per sample
    float smoothCoef_ = 0.998f;
};

} // namespace resonant
