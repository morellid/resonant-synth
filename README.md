# Resonant Synth: materiali della demo

Nove suoni di Resonant Synth, ognuno con un esempio musicale originale, la frase di test comune, uno screenshot del plugin e uno spettrogramma. In più la demo completa montata in Live, renderizzata in un file solo.

| Suono | Carattere | Esempio |
| --- | --- | --- |
| 1-default | lo strumento com'è | melodia con accompagnamento |
| 2-mazzuola-dura | colpo duro e brillante, corto | arpeggio in sedicesimi |
| 3-campane-inarmoniche | parziali metallici, code lunghe | accordi di campane |
| 4-morbido-lontano | colpo di feltro in una stanza grande e scura | accordi morbidi |
| 5-basso-scuro | basso rotondo, poco riverbero | linea di basso |
| 6-legno-corto | secco, pizzicato, ritmico | ritmo sincopato |
| 7-vetro | molto brillante, risonante, sensibile alla velocity | note sparse con dinamica ampia |
| 8-gong-lontano | del tutto inarmonico, lunghissimo | rintocchi gravi |
| 9-carillon | piccolo, brillante, vicino | melodia da carillon |

## Cartelle

- `presets/`: i parametri di ogni suono (`{"params": {id: valore}}`, valori reali, gli assenti restano al default).
- `events/`: le note di ogni esempio, nel formato di `resonant-render` (secondi; a 60 BPM un beat = 1 s).
- `audio/`: un esempio per suono, normalizzato a -1 dBFS di picco; `0-demo-completa.wav` è la demo di Live (circa 92 s).
- `audio/phrase/`: la frase di test del repo (`fixtures/phrase.json`) con ogni suono, senza normalizzazione: serve per confrontarli alla pari.
- `audio/stems/`: le parti della demo completa, una per clip.
- `immagini/plugin/`: la finestra del plugin standalone con ogni suono caricato. Mostra i primi 10 controlli; i tre del riverbero sono sotto, fuori dalla finestra.
- `immagini/0-schede-dei-suoni.png`: tutti i 13 parametri di ogni suono, riverbero compreso.
- `immagini/*--spettrogramma.png`: lo spettrogramma di ogni esempio.

## Rigenerare

```bash
cd ~/personal/resonant-synth/analysis && uv run python ~/Music/Resonant-Synth-demo/make_demo.py && uv run python ~/Music/Resonant-Synth-demo/schede.py
```

Gli screenshot si rifanno con `set_preset.py NOME` (scrive il suono nello stato salvato dello standalone), poi si apre l'app e si cattura la finestra. Prima fai una copia di `~/Library/Application Support/Resonant Synth.settings` e rimettila a posto alla fine.

Nota: `make_demo.py` passa i parametri con `--set` perché in `resonant-render` l'opzione `--preset` non applica niente (il ciclo scorre un oggetto JSON temporaneo già distrutto).
