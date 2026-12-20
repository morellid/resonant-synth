# Resonant Synth site

Source of the site published at <https://morellid.github.io/resonant-synth/> with GitHub Pages
(Settings › Pages › *Deploy from a branch* › `main`, `/docs`). It is Jekyll, built by GitHub: no workflow needed.

- `index.html`, `install.md`, `guide.md`: English pages. `it/`: the same in Italian.
- Each page has `lang` and `ref` in its front matter: the EN/IT switch links pages with the same `ref`.
- Interface strings (menu, footer): `_data/t.yml`. Look: `assets/css/site.css` (visual direction "Lucciole", variables at the top).
- Audio examples: `_data/sounds.yml` lists them, files in `assets/audio/`. `demo/` holds the nine sounds of the Live demo (their presets are in the guide); the three behaviour clips are renders of `fixtures/phrase.json` sections with the default patch.
- Analytics: cookieless PostHog on the EU cloud (`posthog_key` in `_config.yml`, script in `_includes/analytics.html`), the same project as davidemorelli.it and Spectrolith: filter by domain in Web analytics. No cookies or localStorage, so no banner. Each play of an example sends a `sound_play` event.
- `REQUIREMENTS.md` lives here too but is excluded from the site.

Local preview:

```bash
gem install github-pages
cd docs && jekyll serve --baseurl /resonant-synth
```
