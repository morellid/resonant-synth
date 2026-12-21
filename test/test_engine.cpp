// Core checks taken from docs/REQUIREMENTS.md (R5 and the struck-voice targets):
// stable tuning, no clicks on repeated notes, release and stealing, bounded
// polyphony, headroom, recovery after reset, velocity that changes tone.

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "resonant/engine.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace {
constexpr double kPi = 3.14159265358979323846;  // M_PI is not standard (MSVC lacks it)
}

using namespace resonant;

namespace {

struct Stereo {
    std::vector<float> l, r;
};

// Renders `seconds`, calling `at(sampleIndex)` hooks to inject events.
struct Event {
    double time;
    std::function<void(Engine&)> apply;
};

Stereo render(Engine& e, double sampleRate, double seconds, std::vector<Event> events = {}) {
    const auto total = static_cast<std::size_t>(seconds * sampleRate);
    Stereo out{std::vector<float>(total), std::vector<float>(total)};
    std::sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.time < b.time; });
    std::size_t pos = 0, next = 0;
    while (pos < total) {
        std::size_t until = total;
        if (next < events.size()) until = std::min(total, static_cast<std::size_t>(events[next].time * sampleRate));
        if (until > pos) {
            e.process(out.l.data() + pos, out.r.data() + pos, static_cast<int>(until - pos));
            pos = until;
        }
        while (next < events.size() && static_cast<std::size_t>(events[next].time * sampleRate) <= pos) {
            events[next].apply(e);
            ++next;
        }
        if (next >= events.size() && pos < total) {
            e.process(out.l.data() + pos, out.r.data() + pos, static_cast<int>(total - pos));
            pos = total;
        }
    }
    return out;
}

Engine makeEngine(double sampleRate, int voices = 16) {
    Engine e;
    e.prepare(sampleRate, voices);
    e.setParam(Param::ReverbMix, 0.0f);  // dry: these checks are about the voice
    return e;
}

float peak(const std::vector<float>& x, std::size_t from = 0, std::size_t to = SIZE_MAX) {
    float p = 0;
    for (std::size_t i = from; i < std::min(to, x.size()); ++i) p = std::max(p, std::fabs(x[i]));
    return p;
}

// Click checks turn the contact noise off: it is broadband by design and would
// hide a discontinuity behind its own sample-to-sample jumps.
Engine makeQuietEngine(double sampleRate, int voices = 16) {
    Engine e = makeEngine(sampleRate, voices);
    e.setParam(Param::Contact, 0.0f);
    return e;
}

// A click is a discontinuity: it shows up in the second difference, which for
// smooth partials is tiny ((2*pi*f/fs)^2 * amplitude) and for a step is the step.
float maxSecondDiff(const std::vector<float>& x, std::size_t from = 2, std::size_t to = SIZE_MAX) {
    float m = 0;
    for (std::size_t i = std::max<std::size_t>(from, 2); i < std::min(to, x.size()); ++i)
        m = std::max(m, std::fabs(x[i] - 2 * x[i - 1] + x[i - 2]));
    return m;
}

// Frequency of the strongest component in [lo, hi] Hz (Hann-windowed Goertzel scan).
double strongestFrequency(const std::vector<float>& x, double sampleRate, double lo, double hi, double step) {
    double best = lo, bestMag = -1;
    const std::size_t n = x.size();
    for (double f = lo; f <= hi; f += step) {
        const double w = 2.0 * kPi * f / sampleRate;
        const double c = 2.0 * std::cos(w);
        double s1 = 0, s2 = 0;
        for (std::size_t i = 0; i < n; ++i) {
            const double win = 0.5 - 0.5 * std::cos(2.0 * kPi * static_cast<double>(i) / static_cast<double>(n - 1));
            const double s0 = x[i] * win + c * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        const double mag = s1 * s1 + s2 * s2 - c * s1 * s2;
        if (mag > bestMag) {
            bestMag = mag;
            best = f;
        }
    }
    return best;
}

// Share of energy in the first difference: higher means brighter.
double brightnessIndex(const std::vector<float>& x, std::size_t from, std::size_t to) {
    double e = 0, d = 0;
    for (std::size_t i = from + 1; i < to; ++i) {
        e += static_cast<double>(x[i]) * x[i];
        const double dx = x[i] - x[i - 1];
        d += dx * dx;
    }
    return d / e;
}

} // namespace

TEST_CASE("A4 sounds at 440 Hz at 44.1 and 48 kHz") {
    for (double sr : {44100.0, 48000.0}) {
        Engine e = makeEngine(sr);
        e.setParam(Param::Inharmonic, 0.0f);
        e.setParam(Param::Decay, 10.0f);
        auto out = render(e, sr, 1.0, {{0.0, [](Engine& en) { en.noteOn(69, 0.8f); }}});
        CAPTURE(sr);
        CHECK(strongestFrequency(out.l, sr, 420.0, 460.0, 0.1) == doctest::Approx(440.0).epsilon(0.001));
    }
}

// Click checks compare a render with an event against the same render without
// it. The voice is linear, so the difference is exactly what the event added:
// a smooth new strike, a gradual damper, a short fade. A click would put a step
// into that difference, which the second difference exposes at full size.
std::vector<float> minus(const std::vector<float>& a, const std::vector<float>& b) {
    std::vector<float> d(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) d[i] = a[i] - b[i];
    return d;
}

TEST_CASE("Striking a ringing note again adds a clean strike, no click") {
    const double sr = 48000.0;
    auto strikeAt = [](double t) { return Event{t, [](Engine& en) { en.noteOn(60, 1.0f); }}; };
    Engine a = makeQuietEngine(sr), b = makeQuietEngine(sr), c = makeQuietEngine(sr);
    auto twice = render(a, sr, 1.0, {strikeAt(0.0), strikeAt(0.3)});
    auto once = render(b, sr, 1.0, {strikeAt(0.0)});
    auto fresh = render(c, sr, 1.0, {strikeAt(0.3)});  // the same strike from silence
    const auto added = minus(twice.l, once.l);
    // Not exactly equal: each strike jitters mallet and modes by a few percent.
    CHECK(maxSecondDiff(added) <= 1.25f * maxSecondDiff(fresh.l));
    CHECK(a.activeVoices() == 1);
}

TEST_CASE("Note-off and voice stealing do not click") {
    const double sr = 48000.0;
    const auto at = [&](double t) { return static_cast<std::size_t>(t * sr); };
    const std::size_t window = at(0.003);
    // A cut that lands on a zero crossing is only a kink; trying several phases
    // makes sure at least one lands near a peak, where a cut is a full step.
    const std::vector<double> times{0.1, 0.1011, 0.1023, 0.1037, 0.1049};

    SUBCASE("the hardest damper") {
        for (double t : times) {
            CAPTURE(t);
            Engine a = makeQuietEngine(sr), b = makeQuietEngine(sr);
            a.setParam(Param::Release, 0.03f);
            auto damped = render(a, sr, 0.3, {{0.0, [](Engine& en) { en.noteOn(67, 1.0f); }},
                                              {t, [](Engine& en) { en.noteOff(67); }}});
            auto ringing = render(b, sr, 0.3, {{0.0, [](Engine& en) { en.noteOn(67, 1.0f); }}});
            const float level = peak(ringing.l, at(t) - window, at(t));
            REQUIRE(level > 0.01f);
            CHECK(maxSecondDiff(minus(damped.l, ringing.l), at(t), at(t) + window) < 0.05f * level);
        }
    }
    SUBCASE("stealing the only voice mid-ring") {
        for (double t : times) {
            CAPTURE(t);
            Engine a = makeQuietEngine(sr, 1), b = makeQuietEngine(sr, 1);
            auto stolen = render(a, sr, 0.3, {{0.0, [](Engine& en) { en.noteOn(55, 1.0f); }},
                                              {t, [](Engine& en) { en.noteOn(67, 1.0f); }}});
            auto ringing = render(b, sr, 0.3, {{0.0, [](Engine& en) { en.noteOn(55, 1.0f); }}});
            const float level = peak(ringing.l, at(t) - window, at(t));
            REQUIRE(level > 0.01f);
            // Only the fade-out window: the new strike starts once the old note is gone.
            CHECK(maxSecondDiff(minus(stolen.l, ringing.l), at(t), at(t) + window - 2) < 0.05f * level);
            CHECK(a.activeVoices() == 1);
        }
    }
}

TEST_CASE("Polyphony stays bounded and output stays finite") {
    const double sr = 48000.0;
    Engine e = makeEngine(sr, 8);
    std::vector<Event> ev;
    for (int i = 0; i < 40; ++i) ev.push_back({0.01 * i, [i](Engine& en) { en.noteOn(36 + i, 0.9f); }});
    auto out = render(e, sr, 1.0, ev);
    CHECK(e.activeVoices() <= 8);
    for (float s : out.l) REQUIRE(std::isfinite(s));
}

TEST_CASE("Default patch leaves headroom on a full-velocity chord") {
    const double sr = 48000.0;
    Engine e;  // defaults, reverb included
    e.prepare(sr);
    std::vector<Event> ev;
    for (int n : {48, 55, 60, 64, 67, 72}) ev.push_back({0.0, [n](Engine& en) { en.noteOn(n, 1.0f); }});
    auto out = render(e, sr, 3.0, ev);
    CHECK(std::max(peak(out.l), peak(out.r)) < 0.71f);  // below -3 dBFS
}

TEST_CASE("Release ends the voice; reset silences everything at once") {
    const double sr = 48000.0;
    Engine e = makeEngine(sr);
    auto out = render(e, sr, 3.0,
                      {{0.0, [](Engine& en) { en.noteOn(60, 1.0f); }},
                       {0.3, [](Engine& en) { en.allNotesOff(); }}});
    CHECK(e.activeVoices() == 0);
    CHECK(peak(out.l, out.l.size() - 4800) == 0.0f);  // dry: nothing left, not even reverb

    Engine wet;
    wet.prepare(sr);
    wet.setParam(Param::ReverbMix, 1.0f);
    render(wet, sr, 0.5, {{0.0, [](Engine& en) { en.noteOn(60, 1.0f); }}});
    wet.reset();
    auto after = render(wet, sr, 0.2);
    CHECK(peak(after.l) == 0.0f);
    CHECK(peak(after.r) == 0.0f);
}

TEST_CASE("Velocity changes tone, not only level") {
    const double sr = 48000.0;
    auto strike = [&](float vel) {
        Engine e = makeEngine(sr);
        auto out = render(e, sr, 0.3, {{0.0, [vel](Engine& en) { en.noteOn(60, vel); }}});
        return brightnessIndex(out.l, 0, static_cast<std::size_t>(0.1 * sr));
    };
    CHECK(strike(1.0f) > 1.3 * strike(0.3f));
}

TEST_CASE("A soft mallet stays audible up the keyboard") {
    // A fixed contact pulse filtered the treble away: with a soft patch, C6
    // peaked 15 dB under C4 and E7 23 dB under. The pulse now partly follows
    // the pitch: a warm taper is wanted, a vanishing treble is not.
    const double sr = 48000.0;
    auto strike = [&](int note) {
        Engine e = makeEngine(sr);
        e.setParam(Param::Hardness, 0.15f);
        e.setParam(Param::Contact, 0.0f);
        auto out = render(e, sr, 0.1, {{0.0, [note](Engine& en) { en.noteOn(note, 0.5f); }}});
        return 20.0 * std::log10(peak(out.l));
    };
    const double c4 = strike(60), c6 = strike(84), e7 = strike(100);
    CHECK(std::fabs(c6 - c4) < 9.0);
    CHECK(std::fabs(e7 - c4) < 16.0);
}

TEST_CASE("Longest reverb stays stable and decays") {
    const double sr = 48000.0;
    Engine e;
    e.prepare(sr);
    e.setParam(Param::ReverbMix, 1.0f);
    e.setParam(Param::ReverbDecay, 12.0f);
    e.setParam(Param::ReverbTone, 1.0f);
    auto out = render(e, sr, 20.0, {{0.0, [](Engine& en) { en.noteOn(60, 1.0f); }},
                                    {0.05, [](Engine& en) { en.allNotesOff(); }}});
    for (float s : out.l) REQUIRE(std::isfinite(s));
    const auto sec = static_cast<std::size_t>(sr);
    CHECK(peak(out.l, out.l.size() - sec) < 0.1f * peak(out.l, 0, sec));
}

TEST_CASE("Parameters clamp to their range and resolve by id") {
    Engine e;
    e.setParam(Param::Decay, 1000.0f);
    CHECK(e.param(Param::Decay) == spec(Param::Decay).max);
    CHECK(paramFromId("reverb_mix") == Param::ReverbMix);
    CHECK(paramFromId("nope") == Param::Count);
}

// Found in review: each of these failed before its fix.

TEST_CASE("A note-off during the steal fade still releases the new note") {
    const double sr = 48000.0;
    Engine e = makeEngine(sr, 1);
    render(e, sr, 3.0, {{0.0, [](Engine& en) { en.noteOn(55, 1.0f); }},
                        {0.2, [](Engine& en) { en.noteOn(67, 1.0f); }},
                        {0.201, [](Engine& en) { en.noteOff(67); }}});
    CHECK(e.activeVoices() == 0);
}

TEST_CASE("Level automation glides even when the host sends 1-sample chunks") {
    const double sr = 48000.0;
    Engine e = makeQuietEngine(sr);
    auto ring = render(e, sr, 0.2, {{0.0, [](Engine& en) { en.noteOn(60, 1.0f); }}});
    const float baseline = maxSecondDiff(ring.l, ring.l.size() / 2);
    e.setParam(Param::Level, spec(Param::Level).max);
    std::vector<float> l(ring.l.end() - 2, ring.l.end()), r(2);  // continue from the ringing
    l.resize(66);
    r.resize(66);
    for (std::size_t i = 2; i < 66; ++i) e.process(&l[i], &r[i], 1);
    CHECK(maxSecondDiff(l) < 3.0f * baseline);
}

TEST_CASE("The reverb tail ends in exact silence, not in denormals") {
    const double sr = 48000.0;
    Engine e;
    e.prepare(sr);
    e.setParam(Param::ReverbMix, 1.0f);
    render(e, sr, 0.1, {{0.0, [](Engine& en) { en.noteOn(60, 1.0f); }},
                        {0.05, [](Engine& en) { en.allNotesOff(); }}});
    render(e, sr, 40.0);
    auto after = render(e, sr, 0.5);
    CHECK(peak(after.l) == 0.0f);
    CHECK(peak(after.r) == 0.0f);
}

TEST_CASE("Long, bright reverb and fast rolls stay below full scale") {
    const double sr = 48000.0;
    SUBCASE("full-velocity chord, longest reverb") {
        Engine e;
        e.prepare(sr);
        e.setParam(Param::ReverbMix, 1.0f);
        e.setParam(Param::ReverbDecay, 12.0f);
        e.setParam(Param::ReverbTone, 1.0f);
        std::vector<Event> ev;
        for (int n : {48, 55, 60, 64, 67, 72}) ev.push_back({0.0, [n](Engine& en) { en.noteOn(n, 1.0f); }});
        auto out = render(e, sr, 4.0, ev);
        CHECK(std::max(peak(out.l), peak(out.r)) < 1.0f);
    }
    SUBCASE("two-note roll at full velocity") {
        Engine e;
        e.prepare(sr);
        std::vector<Event> ev;
        for (int i = 0; i < 40; ++i) ev.push_back({0.065 * i, [i](Engine& en) { en.noteOn(i % 2 ? 49 : 56, 1.0f); }});
        auto out = render(e, sr, 3.0, ev);
        CHECK(std::max(peak(out.l), peak(out.r)) < 1.0f);
    }
}

TEST_CASE("The sustain pedal holds released notes until it is lifted") {
    Engine e = makeQuietEngine(48000.0);
    e.setParam(Param::Release, 0.05f);
    e.setParam(Param::Sympathetic, 0.0f);  // the voices alone
    const auto out = render(e, 48000.0, 3.0, {
        {0.0, [](Engine& en) { en.setSustain(true); }},
        {0.01, [](Engine& en) { en.noteOn(60, 0.7f); }},
        {0.2, [](Engine& en) { en.noteOff(60); }},
        {1.5, [](Engine& en) { en.setSustain(false); }},
    });
    // Still ringing a second after its note-off, while the pedal is down...
    CHECK(peak(out.l, 48000, 60000) > 0.01f);
    // ...and gone within the release once it is lifted.
    CHECK(peak(out.l, 90000) < 1e-3f * peak(out.l));
    CHECK(maxSecondDiff(out.l, 70000, 80000) < 0.01f);  // the damper does not click
}

TEST_CASE("Lifting the pedal keeps notes whose keys are still held") {
    Engine e = makeQuietEngine(48000.0);
    e.setParam(Param::Release, 0.05f);
    e.setParam(Param::Decay, 10.0f);
    const auto out = render(e, 48000.0, 2.0, {
        {0.0, [](Engine& en) { en.setSustain(true); }},
        {0.01, [](Engine& en) { en.noteOn(60, 0.7f); }},
        {0.5, [](Engine& en) { en.setSustain(false); }},
    });
    CHECK(peak(out.l, 80000) > 0.01f);
    CHECK(e.activeVoices() == 1);
}

TEST_CASE("All notes off lifts the pedal: nothing is left hanging") {
    Engine e = makeQuietEngine(48000.0);
    e.setParam(Param::Release, 0.05f);
    render(e, 48000.0, 1.5, {
        {0.0, [](Engine& en) { en.setSustain(true); }},
        {0.01, [](Engine& en) { en.noteOn(60, 0.7f); en.noteOn(64, 0.7f); }},
        {0.5, [](Engine& en) { en.allNotesOff(); }},
    });
    CHECK_FALSE(e.sustain());
    CHECK(e.activeVoices() == 0);
}

namespace {
// Energy (dB) of a 1 s window after a short chord, with or without pedal and strings.
double haloDb(float sympathetic, bool pedal) {
    Engine e = makeQuietEngine(48000.0);
    e.setParam(Param::Sympathetic, sympathetic);
    e.setParam(Param::Release, 0.3f);
    const auto out = render(e, 48000.0, 3.0, {
        {0.0, [pedal](Engine& en) { en.setSustain(pedal); }},
        {0.01, [](Engine& en) { en.noteOn(57, 0.6f); en.noteOn(60, 0.6f); en.noteOn(64, 0.6f); }},
        {0.3, [](Engine& en) { en.noteOff(57); en.noteOff(60); en.noteOff(64); }},
    });
    double s = 0;
    for (std::size_t i = 96000; i < 144000; ++i) s += static_cast<double>(out.l[i]) * out.l[i];
    return 10.0 * std::log10(s / 48000.0 + 1e-30);
}
} // namespace

TEST_CASE("Sympathetic strings ring with the pedal and stay quiet without it") {
    const double dry = haloDb(0.0f, true), halo = haloDb(1.0f, true);
    CHECK(halo > dry + 6.0);                       // the strings add a halo you can hear
    CHECK(haloDb(1.0f, false) < dry - 20.0);       // dampers down: no pedal halo
}

TEST_CASE("Sympathetic resonance stays stable, finite and below full scale") {
    Engine e = makeEngine(48000.0);
    e.setParam(Param::Sympathetic, 1.0f);
    e.setParam(Param::Decay, 20.0f);
    e.setParam(Param::Level, 6.0f);
    std::vector<Event> ev{{0.0, [](Engine& en) { en.setSustain(true); }}};
    for (int k = 0; k < 40; ++k)
        ev.push_back({0.01 + 0.1 * k, [k](Engine& en) { en.noteOn(36 + (k * 7) % 48, 1.0f); }});
    const auto out = render(e, 48000.0, 8.0, ev);
    for (float x : out.l) REQUIRE(std::isfinite(x));
    CHECK(peak(out.l) < 1.0f);
    CHECK(peak(out.l, out.l.size() - 4800) < peak(out.l));  // and it decays
}
