# Resonant Synth site

Source of the site published at <https://morellid.github.io/resonant-synth/> with GitHub Pages
(Settings › Pages › *Deploy from a branch* › `main`, `/docs`). It is Jekyll, built by GitHub: no workflow needed.

- `index.html`, `install.md`, `guide.md`: English pages. `it/`: the same in Italian.
- Each page has `lang` and `ref` in its front matter: the EN/IT switch links pages with the same `ref`.
- Interface strings (menu, footer): `_data/t.yml`. Look: `assets/css/site.css` (visual direction "Lucciole", variables at the top).
- Audio examples: `_data/sounds.yml` lists them, files in `assets/audio/`. `demo/` holds the nine sounds of the Live demo (their presets are in the guide); the three behaviour clips are renders of `fixtures/phrase.json` sections with the default patch.
- The playable synth (UI in `_includes/play.html`, script `assets/js/play.js`) sits on the home page at `#play`, before the audio examples, and on its own at `play.html` / `it/play.html` (kept for existing links). The controls are built at load from the parameter table read out of the wasm, so they show and work before audio starts. `assets/synth/` holds the build output (`resonant.wasm`, `resonant-synth.js`, `resonant-processor.js`), committed because Pages does not build WebAssembly: after changing the core, build the Web target and run `web/sync-site.sh` (CI fails if the copy is stale). Each demo sound has a `preset` in `_data/sounds.yml` (only the controls that differ from the defaults) and its notes in `assets/synth/examples/<id>.json` (`[t, note, velocity, duration]`, from the `demo-assets` branch); its card on the home page loads it into the synth above (`?sound=<id>#play`). Events: `synth_start`, `synth_sound`, `synth_example`.
- Analytics: cookieless PostHog on the EU cloud (`posthog_key` in `_config.yml`, script in `_includes/analytics.html`), the same project as davidemorelli.it and Spectrolith: filter by domain in Web analytics. No cookies or localStorage, so no banner. Each play of an example sends a `sound_play` event.
- `REQUIREMENTS.md` lives here too but is excluded from the site.

Local preview:

```bash
gem install github-pages
cd docs && jekyll serve --baseurl /resonant-synth
```
