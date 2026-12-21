# Changelog

The release job copies the section of the tagged version into the GitHub release notes.

## v0.2.0

- **Sustain pedal.** The instrument follows MIDI CC64: released notes keep ringing while the pedal is down, and lifting it stops them through *Release*.
- **Sympathetic strings.** New control *Sympathetic* (0 … 1, default 0.3): 61 strings from C2 to C7 ring along with what you play, all of them while the pedal is down, only the held keys' strings without it. 0 switches them off. Existing parameter IDs are unchanged; a session saved with v0.1.0 opens with *Sympathetic* at its default, so set it to 0 to hear it exactly as before.
- **Soft mallets stay audible in the treble.** The strike now follows the pitch, with a gentle taper, so soft patches no longer vanish above C5. This changes the treble of every preset a little: the site's audio examples were recorded before it.
- **Web build.** The same engine in WebAssembly with an AudioWorklet and a small JS API (`web/`), playable on the site's Play page, sustain pedal included.
- **Fix:** decayed modes are flushed before they turn denormal, which made long tails up to 8x slower to compute without flush-to-zero.

## v0.1.0

First release: struck modal voice with a built-in reverb, as VST3, AU and standalone app, plus the `resonant-render` CLI.
