# Resonant Synth for the browser

The same C++ core as the plugin, compiled with Emscripten to a standalone WebAssembly module (about 40 KB, no imports, no Emscripten JS glue) and run in an AudioWorklet. Everything is synthesised live: no samples, no server, no network at playback. MIT.

## Build

```bash
# once: https://emscripten.org/docs/getting_started/downloads.html (CI uses 7.0.5)
source /path/to/emsdk/emsdk_env.sh
emcmake cmake -S . -B build-web
cmake --build build-web
python3 -m http.server -d build-web/web/dist 8000   # then open http://localhost:8000
```

`build-web/web/dist/` is self-contained: `resonant.wasm`, `resonant-synth.js` (the API), `resonant-processor.js` (the worklet) and the demo (`index.html`, `demo.js`). It must be served over HTTP(S); `file://` cannot load worklets.

The site's Play page uses a committed copy in `docs/assets/synth/`: after a change to the core, run `web/sync-site.sh` and commit (CI checks it). The build is deterministic for a given Emscripten version.

## Use it from a game

```js
import { createResonantSynth } from './resonant-synth.js';

const ctx = new AudioContext();                 // browsers only let audio start on a user gesture
button.onclick = () => ctx.resume();
const synth = await createResonantSynth(ctx, { maxVoices: 16 });
synth.connect(ctx.destination);                 // or into your own mixer node

const t = ctx.currentTime + 0.05;               // schedule on the audio clock, not with setTimeout
synth.play(60, 0.7, 0.5, t);                    // note, velocity 0..1, duration s, time
synth.noteOn(64, 0.5, t + 0.25);
synth.noteOff(64, t + 1.0);
synth.setParam('reverb_mix', 0.4, t + 0.5);     // ids from core/include/resonant/params.h
synth.allNotesOff();                            // release: tails ring out
synth.panic();                                  // drop scheduled events and silence now
```

| Member | What it does |
| --- | --- |
| `createResonantSynth(ctx, {wasmUrl, processorUrl, maxVoices, params})` | Loads the worklet and the wasm (next to `resonant-synth.js` by default), resolves when the engine is ready. `params` sets initial values by id. |
| `noteOn(note, velocity, time?)`, `noteOff(note, time?)`, `play(note, velocity, duration, time?)` | MIDI note numbers. `play`'s note-off ends only its own strike (a later strike of the same key keeps sounding) and `play` returns a function that releases that strike early. A time in `ctx.currentTime` seconds lands on that exact sample; no time means now. |
| `sustain(down, time?)` | Sustain pedal (MIDI CC64): while it is down, released notes ring on and the sympathetic strings are free. |
| `schedule(events)` | Many events in one message: `{kind: 'on'\|'off'\|'param'\|'alloff'\|'sustain', note, velocity, id, value, down, time}`. |
| `setParam(id, value, time?)`, `getParam(id)`, `params` | The parameter table (id, name, unit, min, max, default, log) comes from the core, so it always matches the plugin. Values are clamped. |
| `allNotesOff(time?)`, `cancelScheduled()`, `panic()` | Release everything; forget what is scheduled; both plus immediate silence. |
| `onvoices`, `activeVoices`, `maxVoices` | Sounding voices, for meters and polyphony budgets. Beyond `maxVoices` the oldest voice is stolen with a short fade. |
| `sync()` | Resolves when the audio thread has everything sent so far (use before `OfflineAudioContext.startRendering()`). |
| `connect()`, `disconnect()`, `dispose()` | Routing and teardown. |

Suspending and resuming the `AudioContext` (tab in background, game paused) keeps the engine state: notes resume where they were.

## Tests

```bash
node web/test/parity.mjs build-web/web/dist/resonant.wasm native.wav [fixture.json] [preset.json]
node web/test/browser.mjs build-web/web/dist     # needs Playwright with Chromium
```

- `fixtures/pedal.json` also exercises the pedal and the sympathetic strings in both tests (CI runs it).
- `parity.mjs` renders the fixture with the wasm and compares it to a WAV from the native `resonant-render`. On `fixtures/phrase.json` the difference is about -129 dBFS (below one 24-bit step): the two builds differ only in their maths libraries.
- `browser.mjs` plays the whole fixture through the public API in an `OfflineAudioContext` and requires it to match the wasm driven directly in Node sample for sample; then it starts the demo in real time and checks a chord, the polyphony cap under a 40-note burst, panic and the absence of page errors.

Both run in CI (job `web`), which also uploads `dist/` as an artifact. Not covered by CI: real devices, iPhone Safari and Android Chrome, CPU budget, and listening. See the Web checks in [docs/REQUIREMENTS.md](../docs/REQUIREMENTS.md).
