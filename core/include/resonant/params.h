#pragma once

// The one table of musical controls. The plugin, the render CLI and (later) the
// Web API are all generated from it, so a control exists everywhere or nowhere.
// IDs are persisted by hosts (Live Sets): never rename or reuse one. New
// controls go at the end, so existing indices do not move either.

#include <array>
#include <cstddef>
#include <string_view>

namespace resonant {

enum class Param : std::size_t {
    Level,        // output gain, dB
    Hardness,     // mallet hardness: shorter, brighter strike
    Brightness,   // how much the upper modes ring relative to the fundamental
    VelocityTone, // how much velocity changes tone, not only gain
    Contact,      // audible mallet-contact transient mixed in at the onset
    Decay,        // T60 of the fundamental, seconds
    Damping,      // how much faster the upper modes decay than the fundamental
    Inharmonic,   // 0 = harmonic partials, 1 = free-bar ratios
    Width,        // spread of the modes across the stereo field
    Release,      // T60 after note-off (the damper), seconds
    ReverbMix,    // dry/wet
    ReverbDecay,  // reverb T60, seconds
    ReverbTone,   // 0 = dark, 1 = bright tail
    Sympathetic,  // strings that ring along with what is played (pedal down or key held)
    Count
};

struct ParamSpec {
    std::string_view id;    // stable, persisted
    std::string_view name;  // shown to the user
    float min, max, def;
    std::string_view unit;
    bool logScale;          // map the knob logarithmically (times)
};

inline constexpr std::array<ParamSpec, static_cast<std::size_t>(Param::Count)> kParams{{
    {"level",         "Level",          -48.0f,  6.0f, -12.0f, "dB", false},
    {"hardness",      "Hardness",         0.0f,  1.0f,   0.45f, "",  false},
    {"brightness",    "Brightness",       0.0f,  1.0f,   0.5f,  "",  false},
    {"velocity_tone", "Velocity tone",    0.0f,  1.0f,   0.7f,  "",  false},
    {"contact",       "Contact",          0.0f,  1.0f,   0.35f, "",  false},
    {"decay",         "Decay",            0.1f, 20.0f,   3.5f,  "s", true},
    {"damping",       "Damping",          0.0f,  1.0f,   0.7f,  "",  false},
    {"inharmonic",    "Inharmonic",       0.0f,  1.0f,   0.12f, "",  false},
    {"width",         "Width",            0.0f,  1.0f,   0.5f,  "",  false},
    {"release",       "Release",          0.03f, 8.0f,   0.8f,  "s", true},
    {"reverb_mix",    "Reverb mix",       0.0f,  1.0f,   0.2f,  "",  false},
    {"reverb_decay",  "Reverb decay",     0.3f, 12.0f,   2.2f,  "s", true},
    {"reverb_tone",   "Reverb tone",      0.0f,  1.0f,   0.2f,  "",  false},
    {"sympathetic",   "Sympathetic",      0.0f,  1.0f,   0.3f,  "",  false},
}};

constexpr const ParamSpec& spec(Param p) { return kParams[static_cast<std::size_t>(p)]; }

// Index of a parameter by its persisted id, or Param::Count if unknown.
Param paramFromId(std::string_view id);

} // namespace resonant
