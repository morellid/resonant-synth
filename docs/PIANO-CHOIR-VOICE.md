# Piano/choir voice: sound-design specification

**Status:** proposed experiment, 2026-12-20. The core product brief is [REQUIREMENTS.md](REQUIREMENTS.md). This specification does not authorize implementation, a release, a new product, or an architecture change.

## Goal

Add a candidate second voice to Resonant Synth, alongside the struck modal voice. A soft, pitched key strike should gradually give way to a dark, almost vocal body. Even a single note, dry and in mono, should sound like **one evolving instrument**, not a piano layered with a pad. It must remain playable from externally supplied notes and velocity in Live and in a browser game. No built-in composition, reference samples, copied melodies, exact patch recreation, or Spectrolith changes.

The [Phase 1 draft PR](https://github.com/morellid/resonant-synth/pull/1) contains the struck voice, render CLI, original phrase fixture, measurement tools and minimal plugin. Its [branch requirements](https://github.com/morellid/resonant-synth/blob/2f4c8ee/docs/REQUIREMENTS.md#5-decisions) record the shared C++17 core, Web target via Emscripten/AudioWorklet, and shared bypassable reverb. Preserve that direction; the draft does not demonstrate a Web build or host acceptance. Do not change existing parameter IDs or extract a new framework for this experiment.

## Reference evidence

Astra 6.3 received and listened to four official-stream excerpts in mono at 24 kHz. A separate analysis measured their stereo signal before downmixing: 2048-sample Hann windows with 1024-sample hop, channel powers summed, relative band energy reported in 3-second windows. These are observations of the mixed stream, not isolated layers, an uncompressed master, or measurements of an instrument preset.

| Reference | Listening and measurement | Design implication |
| --- | --- | --- |
| [Sweden](https://c418.bandcamp.com/track/sweden), 0–12 s | Rounded but distinct strike, followed by a darker spacious tail. Below 1.1% of measured energy was above 1 kHz in each window; stereo correlation was about −0.02. | Keep an intelligible onset without adding lots of treble. Keep core definition separate from tail width; do not copy the mix's stereo correlation. |
| [Key](https://c418.bandcamp.com/track/key), 0–12 s | Almost concealed onset; hollow texture that blooms and gently wavers. About 92–94% of energy in 250–1000 Hz; L/R correlation about +0.61. | A soft endpoint should still have pitch, identity, and motion without requiring wide stereo or an obvious strike. |
| [Clark](https://c418.bandcamp.com/track/clark), 0–12 s | Bowed-sounding swell and an ensemble impression, then a fuller low layer. Energy below 250 Hz goes from about 0.1% in the first two windows to about 64% in the next two. | Maintain separate control of growth and colour. Do not impose the full mix's bass entry on each note. |
| [Moog City](https://c418.bandcamp.com/track/moog-city), 26–38 s | Articulate electronic foreground over an evolving background. The 1–4 kHz share falls from about 15% to 3% across the excerpt's windows. | Leave room for a firmer, still rounded touch without turning every note into a slow pad. |

Rosenfeld [describes an organic, orchestral and piano-rich direction](https://www.20k.org/episodes/minecraft), and separately credits the Mellotron for the wobble of the jukebox records. He [describes using a Voyager as a bass synth](https://daily.redbullmusicacademy.com/2015/08/c418-interview/), not a particular patch in these clips. [Forum discussion about Key](https://www.reddit.com/r/C418/comments/1vgo7pq/what_piano_was_used_for_key/) and [discussion of early plugins](https://www.reddit.com/r/C418/comments/hd2rb1/) contain competing preset guesses, not production credits. A mixed recording cannot tell us whether late sound is the instrument, another layer, automation or reverb. **Piano-to-choir is our proposal**, not a documented effect in the records.

## Candidate voice

These values are starting points for listening, not fitted C418 values or fixed product limits.

| Dimension | Proposed behaviour |
| --- | --- |
| Touch | Velocity controls both tone and level. Start with a 4–18 ms attack and an 80–250 ms decay of the high/strike component. Compare a harmonic two-operator FM/PM strike (start at carrier:modulator 1:1, low index that increases with velocity and then decays) with a fundamental plus two or three independently decaying additive partials. Use the same body in both. [Chowning's FM paper](https://aes.org/publications/elibrary/elibrary-page/?id=1954) motivates independent spectral evolution, not a reconstruction. |
| Bloom | The body is faintly present from the start. Let it gain relative weight over 300–900 ms while the strike darkens. Keep the same fundamental, without a second onset or obligatory rise in loudness. Try two broad bands around 350–500 Hz and 750–1000 Hz for an “oo” impression, tapered in extreme registers, and slow optional per-voice motion. No sampled or intelligible choir. |
| Articulation | Short notes remain articulate instead of forcing the bloom. Try a 0.4–1.8 s body release. Repeated notes and chords must retain definition. Note-off, stop and voice stealing must obey the agreed core behaviour without clicks or stuck notes; no new pedal/MIDI features. |
| Space | The core tone must remain intelligible dry and in mono. Keep the core pitch centred; any width belongs to the body or shared bypassable space. No new chorus, tape or reverb algorithm in the first trial. |
| Controls | **Touch** (soft to defined), **Bloom** (body weight), **Bloom time** (rate). At zero Bloom the key sound stands alone; at maximum it retains pitch. Reuse shared release/space where they match. CLI parameters are enough for the trial; do not freeze new public parameter IDs yet. |

## Smallest useful test and definition of done

1. **Risk:** it sounds like a piano with a pad underneath. Blind, dry A/B/C on the [same original phrase](https://github.com/morellid/resonant-synth/blob/2f4c8ee/fixtures/phrase.json): fixed-balance piano + body; proposed changing balance; current modal voice. Add isolated long and short notes at soft/firm velocities, three registers, a chord, a retrigger and an exposed stop. Compare FM/PM and additive onset with the same body. Keep the simpler solution if the difference is not useful.
2. Level-match full phrases to within 0.5 LU, report peak and mono loss, and retain separate dry and wet renders. Dry and mono first; no clipping or stuck notes. In isolation, listeners should hear the key strike and the later body as one gesture, with the pitch stable and no second unrelated entry. Test release/retrigger, then check whether the distinction survives a sparse mix and a game scene. Meters diagnose but cannot approve the sound.
3. Davide's listening approval is the gate before integrating the second voice. Subsequently verify plugin scan, playing, automation, save/reopen and bounce in Live, plus scheduled browser notes, stop, and polyphonic performance on a real phone; check 44.1/48 kHz where supported. Reuse the same event fixture to compare targets. That acceptance is separate from this document and is not yet demonstrated.

Keep all reference audio out of the repo. Use only generated test material for renders and fixtures.
