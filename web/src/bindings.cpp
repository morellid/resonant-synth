// C ABI over the core for the Web build. One engine per WebAssembly instance
// (each AudioWorkletNode instantiates its own), so the state is global here.
// No Emscripten JS glue: the module is instantiated directly in the worklet.

#include "resonant/engine.h"

#include <cstddef>

using namespace resonant;

namespace {
constexpr int kMaxBlock = 4096;
Engine engine;
float outL[kMaxBlock], outR[kMaxBlock];

bool validParam(int i) { return i >= 0 && i < static_cast<int>(Param::Count); }
const ParamSpec& specAt(int i) { return kParams[static_cast<std::size_t>(i)]; }
} // namespace

#define RS_EXPORT extern "C" __attribute__((used, visibility("default")))

RS_EXPORT void rs_prepare(double sampleRate, int maxVoices) { engine.prepare(sampleRate, maxVoices); }
RS_EXPORT int rs_max_block() { return kMaxBlock; }

RS_EXPORT int rs_param_count() { return static_cast<int>(Param::Count); }
// The ids, names and units are string literals, so .data() is NUL-terminated.
RS_EXPORT const char* rs_param_id(int i) { return validParam(i) ? specAt(i).id.data() : ""; }
RS_EXPORT const char* rs_param_name(int i) { return validParam(i) ? specAt(i).name.data() : ""; }
RS_EXPORT const char* rs_param_unit(int i) { return validParam(i) ? specAt(i).unit.data() : ""; }
RS_EXPORT float rs_param_min(int i) { return validParam(i) ? specAt(i).min : 0.0f; }
RS_EXPORT float rs_param_max(int i) { return validParam(i) ? specAt(i).max : 0.0f; }
RS_EXPORT float rs_param_default(int i) { return validParam(i) ? specAt(i).def : 0.0f; }
RS_EXPORT int rs_param_log(int i) { return validParam(i) && specAt(i).logScale ? 1 : 0; }

RS_EXPORT void rs_set_param(int i, float v) {
    if (validParam(i)) engine.setParam(static_cast<Param>(i), v);
}
RS_EXPORT float rs_get_param(int i) { return validParam(i) ? engine.param(static_cast<Param>(i)) : 0.0f; }

RS_EXPORT void rs_note_on(int note, float velocity) { engine.noteOn(note, velocity); }
RS_EXPORT void rs_note_off(int note) { engine.noteOff(note); }
RS_EXPORT void rs_sustain(int down) { engine.setSustain(down != 0); }
RS_EXPORT void rs_all_notes_off() { engine.allNotesOff(); }
RS_EXPORT void rs_reset() { engine.reset(); }
RS_EXPORT int rs_active_voices() { return engine.activeVoices(); }

RS_EXPORT float* rs_out_left() { return outL; }
RS_EXPORT float* rs_out_right() { return outR; }
// Renders n frames (n <= rs_max_block()) into the buffers above.
RS_EXPORT void rs_process(int n) {
    if (n > 0) engine.process(outL, outR, n > kMaxBlock ? kMaxBlock : n);
}
