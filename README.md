# Resonant Synth

Working name for an original software instrument, playable as a VST3/AU in a DAW and as a real-time JavaScript instrument in browser games.

- [Product and sound requirements](docs/REQUIREMENTS.md) — intent, scope, acceptance and decisions.
- [Contributor instructions](AGENTS.md) — shared instructions for Codex and Claude Code.

**Status:** Phase 1, sound feasibility. One struck (modal) voice with sympathetic strings, a sustain pedal and a built-in reverb; a render CLI, analysis tools and a minimal plugin with generic controls. A Web build (WebAssembly in an AudioWorklet, with a JS API and a test demo) in [web/](web/). No sustained voice or designed UI yet. Releases are built by CI on `v*` tags; the site source is in [docs/](docs/README.md).

## Parts

| Part | Where | What it does |
| --- | --- | --- |
| Core | [core/](core/) | C++17, no dependencies, no allocation while playing. Voices, the modal voice, the reverb, and the one table of parameters ([params.h](core/include/resonant/params.h)) every target is generated from. MIT. |
| Web | [web/](web/) | The core compiled to WebAssembly, an AudioWorklet and a JS API for games and composition engines; a demo page. MIT. |
| Render CLI | [render/](render/) | Plays an event fixture through the core into a 48 kHz / 24-bit WAV. The fast loop for sound design. |
| Plugin | [plugin/](plugin/) | JUCE wrapper: VST3, AU (macOS) and Standalone. Follows the sustain pedal (CC64). AGPLv3. |
| Analysis | [analysis/](analysis/) | Python (uv): loudness, suspected clicks, mono loss, level-matched copies for A/B, spectrograms, fixture to MIDI. |
| Fixtures | [fixtures/](fixtures/) | Original test phrases. `phrase.json`: soft and firm strikes across the register, chords, repeats, an exposed tail. `pedal.json`: two lines over a triad with the sustain pedal held through each phrase (`{"t": 1.0, "pedal": true}` events). |

## Build

CMake 3.22+, a C++17 compiler, [uv](https://docs.astral.sh/uv/) for the analysis tools. The plugin downloads JUCE 8 at the first configure (about 100 MB).

```bash
cmake -S . -B build -DRESONANT_PLUGIN=ON -DRESONANT_COPY_PLUGIN=ON
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

`RESONANT_COPY_PLUGIN=ON` installs the plugin into `~/Library/Audio/Plug-Ins/` on macOS. Without `RESONANT_PLUGIN` only the core, tests and render CLI build (no JUCE).

## Sound design loop

```bash
./build/render/resonant-render --events fixtures/phrase.json --out renders/try.wav --set decay=6 --set hardness=0.3
cd analysis && uv run rsa metrics ../renders/try.wav
uv run rsa match ../renders/a.wav ../renders/b.wav --lufs -20 --out ../renders/matched
cd .. && tools/listen.sh "Compare a and b on timbre" renders/matched/a.wav renders/matched/b.wav
```

To compare against another instrument in Live, `uv run rsa midi ../fixtures/phrase.json --out ../renders/phrase.mid` gives the same events as a MIDI clip (120 BPM). Renders go in `renders/`, which git ignores: no audio in the repository.

## Licence

MIT, except [plugin/](plugin/), which links JUCE and is AGPLv3. See [LICENSE](LICENSE).
