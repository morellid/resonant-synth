---
layout: doc
lang: it
ref: install
title: Installa
lead: Resonant Synth è gratuito e i suoi pacchetti non sono firmati da Apple né da Microsoft. L'installazione richiede pochi minuti, più un passo in più perché il sistema lo lasci partire.
---

## Scarica

Apri l'[ultima release]({{ site.releases }}) e scarica lo zip per il tuo sistema:

| Sistema | File | Contenuto |
| --- | --- | --- |
| macOS 11 o successivo, Apple Silicon e Intel | `resonant-synth-macos-<versione>.zip` | `Resonant Synth.vst3`, `Resonant Synth.component` (AU), `Resonant Synth.app`, `resonant-render` |
| Windows 10 e 11, 64 bit | `resonant-synth-windows-<versione>.zip` | `Resonant Synth.vst3`, `Resonant Synth.exe`, `resonant-render.exe` |
| Linux x86-64 | `resonant-synth-linux-<versione>.zip` | `Resonant Synth.vst3`, `Resonant Synth` (Standalone), `resonant-render` |

Ogni zip contiene anche un `INSTALL.txt` con gli stessi passi di questa pagina. Con `SHA256SUMS.txt` della release puoi verificare lo scaricamento: `shasum -a 256 -c SHA256SUMS.txt --ignore-missing`.

## Installare su macOS

1. Fai doppio clic sullo zip per estrarlo.
2. Copia ogni file nella sua cartella. Nel Finder usa **Vai › Vai alla cartella…** (<kbd>⇧</kbd><kbd>⌘</kbd><kbd>G</kbd>) e incolla il percorso. Se la cartella non esiste, creala.

   | File | Cartella | Per |
   | --- | --- | --- |
   | `Resonant Synth.vst3` | `~/Library/Audio/Plug-Ins/VST3/` | Live, Bitwig, Reaper, Cubase e gli altri host VST3 |
   | `Resonant Synth.component` | `~/Library/Audio/Plug-Ins/Components/` | Logic, GarageBand, Live (AU) |
   | `Resonant Synth.app` | `/Applicazioni` | App autonoma |
   | `resonant-render` | dove vuoi | Renderer da riga di comando, facoltativo |

3. Togli il blocco di quarantena, come spiegato nella prossima sezione. **Non saltare questo passo:** senza, il DAW può ignorare il plugin senza dire nulla.
4. Riavvia il DAW e rifai la scansione dei plugin (vedi [Trovarlo nel DAW](#trovarlo-nel-daw)).

## Aprirlo su macOS

macOS segna come *in quarantena* ogni file scaricato da Internet. Per un'app non notarizzata da Apple, Gatekeeper si rifiuta di aprirla ("Apple non può verificare…" oppure "è danneggiata e non può essere aperta"), e i DAW saltano i plugin in quarantena, spesso senza spiegare perché. Resonant Synth non è ancora notarizzato, perché serve un account sviluppatore Apple a pagamento; i pacchetti sono compilati dalla CI pubblica del progetto a partire dal codice pubblico.

### Il modo rapido: un comando nel Terminale

Apri il **Terminale** (in *Applicazioni › Utility*) e incolla questo, dopo aver copiato i file nelle cartelle indicate sopra:

```bash
xattr -dr com.apple.quarantine "/Applications/Resonant Synth.app" \
  ~/Library/Audio/Plug-Ins/VST3/"Resonant Synth.vst3" \
  ~/Library/Audio/Plug-Ins/Components/"Resonant Synth.component"
```

Se funziona non stampa nulla. Toglie il segno di quarantena dai tre file e non cambia nient'altro sul Mac. Lascia le virgolette: i nomi contengono uno spazio. Se tieni `resonant-render`, esegui lo stesso comando anche su di lui: `xattr -d com.apple.quarantine /percorso/di/resonant-render`.

### Senza Terminale: solo l'app autonoma

1. Fai doppio clic su `Resonant Synth.app`. macOS dice che non può verificare l'app: premi **Fine** (non *Sposta nel Cestino*).
2. Apri **Impostazioni di Sistema › Privacy e sicurezza**, scorri fino a *Sicurezza* e premi **Apri comunque** accanto al messaggio su Resonant Synth. Conferma con la password.
3. Da quel momento l'app si apre normalmente.

Su macOS 14 e precedenti puoi anche fare Ctrl-clic sull'app, scegliere **Apri**, poi di nuovo **Apri**. Nessuna delle due strade sblocca in modo affidabile i plugin, che vengono caricati dal DAW e non aperti da te: per quelli usa il comando nel Terminale.

> **Ancora non compare in Logic?** Apri *Logic Pro › Impostazioni › Gestione plug-in*, seleziona Resonant Synth e premi *Reimposta e riesegui scansione della selezione*. Se continua a mancare, riavvia il Mac una volta: il sistema tiene in memoria l'elenco delle Audio Unit.

## Installare su Windows

1. **Sblocca lo zip prima di estrarlo.** Clic destro sullo zip scaricato › **Proprietà**, spunta **Annulla blocco** in fondo alla scheda *Generale*, premi **OK**. Poi estrailo: tutto quello che contiene esce già sbloccato. Se preferisci PowerShell, sblocca lo zip indicando il percorso completo:

   ```powershell
   Unblock-File "$env:USERPROFILE\Downloads\resonant-synth-windows-<versione>.zip"
   ```

   L'hai già estratto? Punta il comando alla cartella estratta, mai alla tua cartella utente (da `C:\Users\<nome>` entra in cartelle di sistema protette e si ferma con "accesso negato"):

   ```powershell
   Get-ChildItem -Recurse "$env:USERPROFILE\Downloads\resonant-synth-windows-<versione>" | Unblock-File
   ```

2. Copia `Resonant Synth.vst3` in `C:\Program Files\Common Files\VST3\`. È una **cartella**: copia la cartella intera, non i file che contiene. Per aprire la destinazione incolla il percorso nella barra degli indirizzi di Esplora file; Windows chiede il permesso di amministratore, premi **Continua**. Se la cartella `VST3` non c'è, creala.
3. Metti `Resonant Synth.exe` (l'app autonoma) e, se ti serve, `resonant-render.exe` dove preferisci.
4. Riavvia il DAW e rifai la scansione dei plugin.

La prima volta che avvii `Resonant Synth.exe`, SmartScreen può dire *Windows ha protetto il PC*: premi **Ulteriori informazioni › Esegui comunque**.

## Installare su Linux

1. Estrai lo zip.
2. Copia `Resonant Synth.vst3` in `~/.vst3/` (crea la cartella se serve).
3. `Resonant Synth` (Standalone) e `resonant-render` possono stare dove vuoi, per esempio in `~/.local/bin/`. Sono già eseguibili.
4. Riavvia il DAW (Bitwig, Reaper, Ardour) e rifai la scansione dei plugin.

Le build sono per distribuzioni recenti (compilate su Ubuntu 24.04); servono ALSA, FreeType e fontconfig, che i sistemi desktop hanno già.

## Trovarlo nel DAW

Resonant Synth è uno **strumento**, del produttore **Controtempo**. Cercalo tra gli strumenti, non tra gli effetti.

| DAW | Dove |
| --- | --- |
| Ableton Live | *Browser › Plug-in › VST3 › Controtempo* (o *Audio Units*). Se manca: *Impostazioni › Plug-in › Riesegui scansione*. |
| Logic Pro | Nuova traccia *Strumento software* › slot dello strumento › *AU Instruments › Controtempo › Resonant Synth*. |
| Reaper | *Insert virtual instrument on new track* › cerca "Resonant". |
| Bitwig | Browser dei device › cerca "Resonant Synth". |

## Compilarlo da te

È tutto open source. Con CMake 3.22+ e un compilatore C++17:

```bash
git clone {{ site.repo }}.git
cd resonant-synth
cmake -S . -B build -DRESONANT_PLUGIN=ON
cmake --build build -j8
```

La prima configurazione scarica JUCE 8 (circa 100 MB). Il [README]({{ site.repo }}#readme) spiega i test e gli strumenti per lavorare sul suono.

## Disinstallare

Cancella i file che hai copiato: il `.vst3`, il `.component` (macOS), l'app e `resonant-render`. Il plugin non scrive altro: le sue impostazioni stanno dentro i progetti del DAW. L'app autonoma salva le impostazioni audio e MIDI in un piccolo file `Resonant Synth.settings` nella cartella delle impostazioni utente (su macOS, `~/Library/Application Support/`).
