---
layout: doc
lang: it
ref: guide
title: Guida
lead: Come Resonant Synth risponde a come suoni, cosa fa ogni controllo, e qualche punto di partenza per farlo tuo.
---

## La prima nota

1. Crea una traccia MIDI (strumento) nel DAW e carica **Resonant Synth** di **Controtempo**. Oppure apri l'app autonoma e scegli tastiera MIDI e uscita audio in *Options › Audio/MIDI Settings*.
2. Suona qualche nota piano, poi forte. Tienine una e lasciala suonare: la coda continua a cambiare perché le parziali acute si spengono prima della fondamentale.
3. Apri la finestra del plugin: ogni controllo è un cursore con valore e unità. Tutti si possono automatizzare nel DAW.

<figure><img src="{{ '/assets/img/plugin-default.webp' | relative_url }}" width="430" height="428" alt="La finestra di Resonant Synth: un pulsante Options in alto, poi un cursore per controllo con il suo valore: Level, Hardness, Brightness, Velocity tone, Contact, Decay, Damping, Inharmonic, Width, Release. I tre controlli del riverbero sono più in basso, scorrendo."><figcaption>La finestra con il suono di default. Scorri in basso per i tre controlli del riverbero.</figcaption></figure>

Resonant Synth suona fino a 16 note insieme. Oltre, la nota più vecchia sfuma in 3 ms per fare posto, senza clic.

## Come risponde a come suoni

- **La velocity** cambia il timbro, non solo il volume. I colpi leggeri sono rotondi e scuri; quelli decisi fanno uscire le parziali acute e il colpo del battente. *Velocity tone* regola quanto è forte questo effetto.
- **Tenere e lasciare.** Finché tieni il tasto la nota suona con il suo decadimento naturale. Quando lo lasci, uno smorzatore la ferma nel tempo di *Release*, come il feltro su una barra.
- **Ripetere una nota** colpisce di nuovo la barra che sta ancora suonando, come farebbe un vero battente: il nuovo colpo si somma alla vibrazione invece di interromperla.
- **Il registro.** Le note gravi suonano più a lungo e battono lentamente (ognuna delle quattro parziali più basse è una coppia di modi appena scordati); le acute sono più brillanti e brevi.

<div class="sounds">
{%- for s in site.data.sounds.behaviour -%}
{% include sound.html sound=s %}
{%- endfor -%}
</div>

## I controlli

I nomi nella finestra del plugin sono in inglese.

<div class="params" markdown="1">

| Controllo | Intervallo | Default | Cosa fa |
| --- | --- | --- | --- |
| **Level** | −48 … +6 dB | −12 dB | Volume d'uscita. |
| **Hardness** | 0 … 1 | 0,45 | Durezza del battente. Più alta: colpo più breve e brillante. Più bassa: feltro morbido. Il colpo segue l'altezza, così un battente morbido resta udibile anche negli acuti. |
| **Brightness** | 0 … 1 | 0,5 | Quanto suonano forte le parziali acute rispetto alla fondamentale. |
| **Velocity tone** | 0 … 1 | 0,7 | Quanto la velocity cambia il timbro. A 0 cambia solo il volume. |
| **Contact** | 0 … 1 | 0,35 | Il breve colpo del battente che tocca la barra, mescolato all'attacco. |
| **Decay** | 0,1 … 20 s | 3,5 s | Quanto suona la fondamentale al Do centrale (tempo per scendere di 60 dB). Le note gravi suonano più a lungo, le acute meno. |
| **Damping** | 0 … 1 | 0,7 | Quanto più in fretta della fondamentale si spengono le parziali acute. Valori alti danno una coda calda che si scurisce. |
| **Inharmonic** | 0 … 1 | 0,12 | 0: parziali in serie armonica, come una corda. 1: i rapporti allargati di una barra libera, più vicini a una campana o a una marimba. |
| **Width** | 0 … 1 | 0,5 | Quanto le parziali si allargano nel campo stereo. 0 è mono. |
| **Release** | 0,03 … 8 s | 0,8 s | Quanto ci mette lo smorzatore a fermare la nota dopo che lasci il tasto. |
| **Reverb mix** | 0 … 1 | 0,2 | Equilibrio tra suono diretto e riverbero. 0 lo spegne. |
| **Reverb decay** | 0,3 … 12 s | 2,2 s | Durata della coda del riverbero. Più lungo non vuol dire più forte: la mandata è compensata perché il livello resti uguale. |
| **Reverb tone** | 0 … 1 | 0,2 | Colore della coda: 0 scuro e lontano, 1 brillante. |
| **Sympathetic** | 0 … 1 | 0,3 | Corde che risuonano con quello che suoni, come in un pianoforte: tutte quando il pedale di risonanza è giù, senza pedale solo quelle dei tasti tenuti. Un accordo ripetuto lascia un alone delle sue note sotto tutto ciò che si muove sopra. 0 le spegne. |

</div>

**Pedale di risonanza.** Lo strumento segue il pedale (MIDI CC64): finché è giù le note rilasciate continuano a suonare e tutte le corde simpatiche sono libere; sollevandolo si fermano, con il tempo di *Release*, le note dei tasti già lasciati. Nel browser lo stesso pedale è `synth.sustain(true)`.

I nomi dei controlli e i loro identificativi interni non cambieranno, quindi un progetto salvato oggi si riapre con lo stesso suono nelle versioni future.

## Nove punti di partenza

I suoni della demo, ognuno ottenuto cambiando solo pochi controlli. Parti da una nuova istanza (tutti i controlli al default) e imposta i valori indicati sotto ciascuno. Sono stati registrati prima che esistesse *Sympathetic*: mettilo a 0 per sentirli come nelle clip. Ognuno si apre anche nella [pagina Suona](play.html), già impostato.

<div class="sounds">
{%- for s in site.data.sounds.demo -%}
{% include sound.html sound=s params=true %}
{%- endfor -%}
</div>

## Consigli

- Suona piano. Lo strumento è pensato per le dinamiche leggere; ha margine per accordi e rulli veloci, e un limite morbido di sicurezza sopra −2 dBFS, ma dà il meglio sotto il *mezzo forte*.
- *Decay* lungo più *Release* lungo trasformano ogni nota in un tappeto di code sovrapposte: nei passaggi densi tieni d'occhio il limite di 16 note.

## Cosa manca ancora

Questa è una versione iniziale. Non ci sono ancora pedale di risonanza, pitch bend né un elenco di preset, e la finestra usa i cursori generici dell'host invece di un'interfaccia disegnata. È prevista una versione Web per i giochi nel browser. Segui il [repository]({{ site.repo }}) per le novità.

## Il renderer da riga di comando

`resonant-render` suona una lista di note (un file JSON) con lo stesso motore e la scrive in un WAV a 48 kHz e 24 bit. È il ciclo veloce usato per progettare il suono:

```bash
resonant-render --events phrase.json --out phrase.wav --set decay=9 --set reverb_mix=0.45
```

`--set id=valore` accetta gli identificativi in minuscolo con il trattino basso (`velocity_tone`, `reverb_mix`…), `--sr` la frequenza di campionamento. La frase di prova e il suo formato sono in [fixtures/phrase.json]({{ site.repo }}/blob/main/fixtures/phrase.json).
