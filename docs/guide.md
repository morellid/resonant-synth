---
layout: doc
lang: en
ref: guide
title: Guide
lead: How Resonant Synth responds to your playing, what each control does, and a few starting points to make it your own.
---

## The first note

1. Create a MIDI (instrument) track in your DAW and load **Resonant Synth** by **Controtempo** on it. Or open the Standalone app and pick your MIDI keyboard and audio output under *Options › Audio/MIDI Settings*.
2. Play a few notes softly, then firmly. Hold one and let it ring: the tail keeps changing as the upper partials die away before the fundamental.
3. Open the plug-in window: every control is a slider with its value and unit. All of them can be automated in your DAW.

<figure><img src="{{ '/assets/img/plugin-default.webp' | relative_url }}" width="430" height="428" alt="The Resonant Synth window: an Options button at the top, then one slider per control with its value: Level, Hardness, Brightness, Velocity tone, Contact, Decay, Damping, Inharmonic, Width, Release. The three reverb controls are further down, after scrolling."><figcaption>The window with the default sound. Scroll down for the three reverb controls.</figcaption></figure>

Resonant Synth plays up to 16 notes at a time. When you go beyond that, the oldest note fades out over 3 ms to make room, without a click.

## How it responds to your playing

- **Velocity** changes the tone, not only the level. Soft strikes are round and dark; firm ones bring out the upper partials and the knock of the mallet. *Velocity tone* sets how strong that effect is.
- **Holding and releasing.** A note rings for its natural decay while you hold the key. When you release it, a damper stops it over the *Release* time, like a mallet bar with a felt damper.
- **Repeating a note** strikes the bar that is still ringing, as a real mallet would: the new strike adds to the old vibration instead of cutting it.
- **Register.** Low notes ring longer and beat slowly (each of the four lowest partials is a pair of slightly detuned modes); high notes are brighter and shorter.

<div class="sounds">
{%- for s in site.data.sounds.behaviour -%}
{% include sound.html sound=s %}
{%- endfor -%}
</div>

## The controls

<div class="params" markdown="1">

| Control | Range | Default | What it does |
| --- | --- | --- | --- |
| **Level** | −48 … +6 dB | −12 dB | Output volume. |
| **Hardness** | 0 … 1 | 0.45 | Mallet hardness. Higher: a shorter, brighter strike. Lower: soft felt. The strike follows the pitch, so a soft mallet stays audible in the treble. |
| **Brightness** | 0 … 1 | 0.5 | How loudly the upper partials ring compared with the fundamental. |
| **Velocity tone** | 0 … 1 | 0.7 | How much velocity changes the tone. At 0 velocity only changes the level. |
| **Contact** | 0 … 1 | 0.35 | The short knock of the mallet touching the bar, mixed in at the attack. |
| **Decay** | 0.1 … 20 s | 3.5 s | How long the fundamental rings at middle C (time to fade by 60 dB). Lower notes ring longer, higher ones shorter. |
| **Damping** | 0 … 1 | 0.7 | How much faster the upper partials fade than the fundamental. High values give a warm, darkening tail. |
| **Inharmonic** | 0 … 1 | 0.12 | 0: partials in a harmonic series, like a string. 1: the stretched ratios of a free bar, closer to a bell or a marimba. |
| **Width** | 0 … 1 | 0.5 | How far the partials spread across the stereo field. 0 is mono. |
| **Release** | 0.03 … 8 s | 0.8 s | How long the damper takes to stop a note after you let go of the key. |
| **Reverb mix** | 0 … 1 | 0.2 | Dry/wet balance of the built-in reverb. 0 switches it off. |
| **Reverb decay** | 0.3 … 12 s | 2.2 s | Length of the reverb tail. Longer is not louder: the send is scaled so the level stays even. |
| **Reverb tone** | 0 … 1 | 0.2 | Colour of the tail: 0 dark and distant, 1 bright. |
| **Sympathetic** | 0 … 1 | 0.3 | Strings that ring along with what you play, as on a piano: all of them while the sustain pedal is down, only the held keys' strings without it. A repeated chord leaves a halo of its own notes under whatever moves on top. 0 switches them off. |

</div>

**Sustain pedal.** The instrument follows the sustain pedal (MIDI CC64): while it is down, released notes keep ringing and every sympathetic string is free; lifting it stops the notes whose keys are up, through *Release*. In the browser the same pedal is `synth.sustain(true)`.

The control names and their internal IDs are fixed, so a project you save today opens with the same sound in later versions.

## Nine starting points

The sounds of the demo, each made only by changing a few controls. Start from a fresh instance (every control at its default) and set the values listed under each one. They were recorded before *Sympathetic* existed: set it to 0 to hear them as in the clips. Each one also opens on the [Play page](play.html), already set.

<div class="sounds">
{%- for s in site.data.sounds.demo -%}
{% include sound.html sound=s params=true %}
{%- endfor -%}
</div>

## Tips

- Play quietly. The instrument is voiced for soft dynamics; it has headroom for chords and fast rolls, and a gentle safety ceiling above −2 dBFS, but it shines below *mezzo forte*.
- Long *Decay* plus long *Release* turns every note into a pad of overlapping tails: keep an eye on the 16-note limit in dense passages.

## Not there yet

This is an early version. There is no sustain pedal, pitch bend or preset browser yet, and the window uses the host's generic sliders rather than a designed interface. A Web version for browser games is planned. Follow the [repository]({{ site.repo }}) for changes.

## The command-line renderer

`resonant-render` plays a list of notes (a JSON file) through the same engine into a 48 kHz, 24-bit WAV. It is the fast loop used to design the sound:

```bash
resonant-render --events phrase.json --out phrase.wav --set decay=9 --set reverb_mix=0.45
```

`--set id=value` takes the IDs in lower case with underscores (`velocity_tone`, `reverb_mix`…), `--sr` the sample rate. The test phrase and its format are in [fixtures/phrase.json]({{ site.repo }}/blob/main/fixtures/phrase.json).
