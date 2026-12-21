// resonant-render: plays an event fixture through the core and writes a
// 24-bit stereo WAV. The fast loop for sound design: edit a preset, render,
// listen, compare. No JUCE, so it is exactly the code the plugin and the Web
// build run.
//
//   resonant-render --events fixtures/phrase.json --out out.wav
//                   [--preset presets/default.json] [--set decay=6 ...]
//                   [--sr 48000] [--dry]

#include "resonant/engine.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using json = nlohmann::json;
using namespace resonant;

namespace {

struct Ev {
    double t;
    int note;   // -1: a sustain pedal event
    float vel;  // 0 = note-off; for the pedal, 1 = down and 0 = up
};

json readJson(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open " + path);
    return json::parse(f);
}

void applyParam(Engine& e, const std::string& id, float value) {
    const Param p = paramFromId(id);
    if (p == Param::Count) throw std::runtime_error("unknown parameter: " + id);
    e.setParam(p, value);
}

void put(std::ofstream& f, uint32_t v, int bytes) {
    for (int i = 0; i < bytes; ++i) f.put(static_cast<char>((v >> (8 * i)) & 0xff));
}

void writeWav24(const std::string& path, const std::vector<float>& l, const std::vector<float>& r, int sr) {
    std::ofstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot write " + path);
    const auto frames = static_cast<uint32_t>(l.size());
    const uint32_t data = frames * 2 * 3;
    f.write("RIFF", 4);
    put(f, 36 + data, 4);
    f.write("WAVEfmt ", 8);
    put(f, 16, 4);
    put(f, 1, 2);  // PCM
    put(f, 2, 2);
    put(f, static_cast<uint32_t>(sr), 4);
    put(f, static_cast<uint32_t>(sr) * 6, 4);
    put(f, 6, 2);
    put(f, 24, 2);
    f.write("data", 4);
    put(f, data, 4);
    for (uint32_t i = 0; i < frames; ++i)
        for (float s : {l[i], r[i]}) {
            const double c = std::clamp(static_cast<double>(s), -1.0, 1.0);
            put(f, static_cast<uint32_t>(static_cast<int32_t>(std::lround(c * 8388607.0))), 3);
        }
}

int usage() {
    std::cerr << "usage: resonant-render --events FILE.json --out FILE.wav [--preset FILE.json]\n"
                 "                       [--set id=value ...] [--sr 48000] [--dry]\n";
    return 2;
}

} // namespace

int main(int argc, char** argv) {
    std::string eventsPath, outPath, presetPath;
    std::vector<std::string> sets;
    int sr = 48000;
    bool dry = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) throw std::runtime_error("missing value after " + a);
            return argv[++i];
        };
        try {
            if (a == "--events") eventsPath = next();
            else if (a == "--out") outPath = next();
            else if (a == "--preset") presetPath = next();
            else if (a == "--set") sets.push_back(next());
            else if (a == "--sr") sr = std::stoi(next());
            else if (a == "--dry") dry = true;
            else return usage();
        } catch (const std::exception& ex) {
            std::cerr << ex.what() << "\n";
            return usage();
        }
    }
    if (eventsPath.empty() || outPath.empty()) return usage();

    try {
        Engine engine;
        engine.prepare(sr);
        if (!presetPath.empty()) {
            // Keep the JSON alive: a range-for over a member of a temporary
            // iterates freed memory (lifetime extension only reaches C++23).
            const json preset = readJson(presetPath);
            for (const auto& [id, v] : preset.at("params").items()) applyParam(engine, id, v.get<float>());
        }
        for (const auto& s : sets) {
            const auto eq = s.find('=');
            if (eq == std::string::npos) throw std::runtime_error("--set expects id=value, got " + s);
            applyParam(engine, s.substr(0, eq), std::stof(s.substr(eq + 1)));
        }
        if (dry) engine.setParam(Param::ReverbMix, 0.0f);

        const json fixture = readJson(eventsPath);
        std::vector<Ev> events;
        double end = 0;
        for (const auto& e : fixture.at("events")) {
            if (e.contains("pedal")) {  // {"t": 1.0, "pedal": true}: sustain pedal down (false: up)
                const double t = e.at("t");
                events.push_back({t, -1, e.at("pedal").get<bool>() ? 1.0f : 0.0f});
                end = std::max(end, t);
                continue;
            }
            const double t = e.at("t"), dur = e.at("dur");
            const int note = e.at("note");
            events.push_back({t, note, e.at("vel").get<float>()});
            events.push_back({t + dur, note, 0.0f});
            end = std::max(end, t + dur);
        }
        // Offs before ons at the same instant, so a repeated note is struck, not cut.
        std::stable_sort(events.begin(), events.end(), [](const Ev& a, const Ev& b) {
            return a.t < b.t || (a.t == b.t && a.vel == 0.0f && b.vel > 0.0f);
        });
        end += fixture.value("tail", 4.0);

        const auto total = static_cast<std::size_t>(end * sr);
        std::vector<float> l(total), r(total);
        std::size_t pos = 0;
        for (const auto& ev : events) {
            const auto at = std::min(total, static_cast<std::size_t>(ev.t * sr));
            if (at > pos) {
                engine.process(l.data() + pos, r.data() + pos, static_cast<int>(at - pos));
                pos = at;
            }
            if (ev.note < 0) engine.setSustain(ev.vel > 0.0f);
            else if (ev.vel > 0.0f) engine.noteOn(ev.note, ev.vel);
            else engine.noteOff(ev.note);
        }
        if (total > pos) engine.process(l.data() + pos, r.data() + pos, static_cast<int>(total - pos));

        writeWav24(outPath, l, r, sr);
        float pk = 0;
        for (std::size_t i = 0; i < total; ++i) pk = std::max({pk, std::fabs(l[i]), std::fabs(r[i])});
        std::printf("%s: %.2f s, %d Hz, peak %.1f dBFS\n", outPath.c_str(), end, sr, 20.0 * std::log10(std::max(pk, 1e-9f)));
        if (pk >= 1.0f) std::fprintf(stderr, "warning: output clipped\n");
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
