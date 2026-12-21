# Resonant Synth — product and sound requirements

Status: initial brief, 2026-12-20. Working name. This document distinguishes requirements from proposals; it does not select an implementation.

## 1. Job and why

Build an original family of expressive synthetic timbres in one project. Davide wants to write and perform music in a DAW, and to let a game or an independent composition engine play the same family of sounds in a browser. The instrument produces sound from note and parameter events; it does **not** decide which notes to play.

C418's Minecraft work is a reference for sonic quality: quiet sounds with a clear identity, soft but defined attacks, evolving tails, and depth without washing away the source. It is not a request for recognizable music or a reconstruction of any studio patch. The analysis is a design hypothesis grounded in references, not a measurement of stems or a claim about exact production settings.

## 2. Scope and rules

| ID | Requirement |
| --- | --- |
| R1 | VST3 instrument for music production. First acceptance host: Ableton Live on the Mac. It receives MIDI and outputs stereo audio, can be played from a keyboard or clip, exposes meaningful automatable parameters to the host, and restores settings when a saved Set reopens. |
| R2 | JavaScript-usable, real-time browser instrument. A game or external composition engine can schedule note-on and note-off with pitch, velocity and timing, control timbre, and stop active notes safely. A tiny static demo is enough for the integration test. No server, API key, account, network dependency at playback, or pack of prerendered clips in place of synthesis. |
| R3 | Both targets must offer the same intended sound families and equivalent musical control ranges. Bit-for-bit equality, a shared preset file format, and a single DSP core are not assumptions. Define any stronger parity requirement before choosing architecture. |
| R4 | Produce an original sound across new pitches, dynamics, chords, and articulations. Do not ship reference recordings, sampled stems, reconstructed melodies, or clones of specific presets. An original test phrase is a test fixture, not a built-in composition engine. |
| R5 | Make audio robust: stable tuning, no unintended click or pop on repeated notes and release, bounded polyphony, adequate headroom, and recovery after stop/suspend. Reverb is optional in use and can be bypassed for testing. |
| R6 | Leave the project ready for a future, explicitly approved GitHub Pages release. No Pages activation or public release during the requirements/bootstrap phase. |

Out of scope for the first implementation: automatic composition, a soundtrack, product-branding or final artwork, DAW-agent MCP integration, third-party account integration, realistic acoustic piano emulation, extra plug-in formats, and store distribution. Live control via an external MCP is a separate task; host parameter exposure in R1 makes the two compatible without coupling them.

## 3. Sound design and what to preserve

- **Timbre target, percussive:** a close, touch-sensitive onset that reads at low volume; a pitched body and a short set of resonances that decay at different rates; tails that do not become metallic hiss. Changing velocity should change tone, not merely gain.
- **Timbre target, sustained:** a warm soft onset, gentle internal motion and depth, with enough pitch definition to play chords. Optional stereo motion must not make the dry sound unusable in mono.
- **Spatial character:** test dry signal separately from reflections/tail. Aim for perceived distance without turning everything down or blurring all attacks. Space should be controllable, not baked in.
- **Proposed first prototypes, not requirements on the algorithm:** struck/modal voice first; dark evolving pad second. Compare the smallest credible DSP approaches before committing. A convincing struck voice is more useful evidence than a large preset count.

Reference listening: [Sweden](https://c418.bandcamp.com/track/sweden) for intimacy and restrained dynamics; [Subwoofer Lullaby](https://c418.bandcamp.com/track/subwoofer-lullaby) for distance; [Aria Math](https://c418.bandcamp.com/track/aria-math) for a resonant percussive character. [Composer interview](https://www.20k.org/episodes/minecraft) gives context, not a recipe. Listen legally from the published sources; do not copy them into fixtures.

## 4. Phases and definition of done

| Phase | Deliverable and check | Not included |
| --- | --- | --- |
| 0. Bootstrap | This brief and agent instructions committed to the local repository and matching private GitHub main. | Architecture selection, synthesis code, site. |
| 1. Sound feasibility | One original struck voice, an agreed reference palette, and level-matched audio evidence reviewed with Davide. Compare at least dry and spatial versions against a good existing preset. Only then add the sustained voice. | Final UI, distribution, a full synth feature list. |
| 2. Two playable targets | VST3 and Web demo satisfy the host and game integration checks below. Keep evidence for both and note any differences. | Public release, MCP deployment, acoustic-piano emulation. |
| 3. Publication readiness | Documentation, reproducible builds, license and asset review, a static demo, and explicit approval of repository visibility and Pages. | Publishing before approval. |

### Listening acceptance (before polishing UI)

Use the same short original MIDI fixture at matched perceived volume, with soft and firm strikes, single notes across the register, chords, repeated notes and a gap where the tail is exposed. Hold arrangement and playback level fixed. First compare dry, then matched spatial variants. Listen in headphones and on ordinary speakers; audition in a sparse mix and in a game scene with effects. Record renders, preset values, sample rate, commit, judgment and rejection reasons. Davide must hear an instrument he would choose for his own music: distinct at low velocity, recognizably itself across notes, and not tiring over repeats. Spectra and meters diagnose differences; they do not prove this acceptance criterion.

### Technical acceptance

- **VST3:** scan it in Live, instantiate on a MIDI track, play single notes and chords, vary velocity, automate one exposed timbre parameter, save/reopen the Set, verify recall, and bounce a clip. Check 44.1/48 kHz, small and large host buffers, and stop/restart. Run an automated plug-in validator as a separate check, not as a substitute for Live.
- **Web:** on desktop Chrome, iPhone Safari and Android Chrome, start from a user gesture, play a short chord and scheduled game events, change a timbre parameter, test background/resume and mute, and exercise the polyphony cap alongside game audio. Record device/browser, sample rate and audible failures; no stuck notes or audible glitches in the smoke run.
- **Across outputs:** use the same event fixture and document meaningful differences in attack, decay, pitch and parameter response. Use original/generated fixtures only. Establish quantitative performance thresholds on named devices before declaring a release ready.

## 5. Decisions

Agreed with Davide on 2026-12-20:

1. **One DSP core.** A JUCE-free C++17 core (`core/`) runs in the plugin, the render CLI and, compiled with Emscripten, in an AudioWorklet. Parity between targets comes from sharing the code, not from matching two implementations.
2. **Licensing.** The core, render CLI, analysis tools and Web build are MIT, so games can embed the Web build freely. Only `plugin/` links JUCE and is AGPLv3.
3. **Reverb is part of the core**, bypassable, the same on both targets: the browser has no DAW to add space.
4. **Blueprint for custom instruments.** The project should also become a template for building new instruments on demand. The engine (voices, parameter table, render, plugin wrapper, Web build) stays separate from the voice from the start; the reusable template is extracted after the second instrument (the sustained pad), when it is clear what is really shared.
5. **Listening aid.** An audio-capable model (Codex, `tools/listen.sh`) gives qualitative timbre feedback between iterations. It is fair on timbre and timing, unreliable on pitch; pitch and spectra are measured with code, and acceptance stays with Davide's ears.

Agreed with Davide on 2026-12-21:

6. **A functional change to the synth reaches every target** (plugin, render CLI, Web) in the same change, unless Davide says otherwise.
7. **Sustain pedal and sympathetic strings** are part of the instrument: CC64 in the plugin, pedal events in fixtures, `sustain()` on the Web. Composition engines that use the Web build (such as Tintinnabuli in process-music) stay separate: they decide the notes, the instrument only plays them.

Still open:

- **Minimum device range and performance budget.** Measure one patch on an actual target phone and Mac before choosing limits, voice count, or quality tiers.
- **Preset interchange and parameter stability.** Parameter IDs in `core/include/resonant/params.h` are persisted by hosts from the first Live Set saved with the plugin: renaming one breaks saved Sets. Agree the shared musical controls before a release.
- **Packaging, supported platforms beyond the first hosts, name, and release model.** Defer until the sound has been accepted. GitHub Pages is planned, not configured.
