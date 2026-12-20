---
layout: doc
lang: en
ref: install
title: Install
lead: Resonant Synth is free and its packages are not signed by Apple or Microsoft. Installing takes a few minutes, plus one extra step so that your system lets it run.
---

## Download

Open the [latest release]({{ site.releases }}) and download the zip for your system:

| System | File | Contents |
| --- | --- | --- |
| macOS 11 or later, Apple Silicon and Intel | `resonant-synth-macos-<version>.zip` | `Resonant Synth.vst3`, `Resonant Synth.component` (AU), `Resonant Synth.app`, `resonant-render` |
| Windows 10 and 11, 64-bit | `resonant-synth-windows-<version>.zip` | `Resonant Synth.vst3`, `Resonant Synth.exe`, `resonant-render.exe` |
| Linux x86-64 | `resonant-synth-linux-<version>.zip` | `Resonant Synth.vst3`, `Resonant Synth` (Standalone), `resonant-render` |

Each zip also holds an `INSTALL.txt` with the same steps as this page. `SHA256SUMS.txt` in the release lets you check the download: `shasum -a 256 -c SHA256SUMS.txt --ignore-missing`.

## Install on macOS

1. Double-click the zip to extract it.
2. Copy each file to its folder. In Finder, use **Go › Go to Folder…** (<kbd>⇧</kbd><kbd>⌘</kbd><kbd>G</kbd>) and paste the path. If the folder does not exist, create it.

   | File | Folder | For |
   | --- | --- | --- |
   | `Resonant Synth.vst3` | `~/Library/Audio/Plug-Ins/VST3/` | Live, Bitwig, Reaper, Cubase and other VST3 hosts |
   | `Resonant Synth.component` | `~/Library/Audio/Plug-Ins/Components/` | Logic, GarageBand, Live (AU) |
   | `Resonant Synth.app` | `/Applications` | Standalone app |
   | `resonant-render` | anywhere | Optional command-line renderer |

3. Remove the quarantine flag, as explained in the next section. **Do not skip this:** without it, your DAW may silently ignore the plug-in.
4. Restart your DAW and rescan plug-ins (see [Find it in your DAW](#find-it-in-your-daw)).

## Open it on macOS

macOS marks every file downloaded from the internet as *quarantined*. For an app that is not notarized by Apple, Gatekeeper then refuses to open it ("Apple could not verify…" or "is damaged and can't be opened"), and DAWs skip quarantined plug-ins, often without saying why. Resonant Synth is not notarized yet, because that needs a paid Apple developer account; the packages are built by the project's public CI from the public source.

### The quick way: one Terminal command

Open **Terminal** (in *Applications › Utilities*) and paste this, after copying the files to the folders above:

```bash
xattr -dr com.apple.quarantine "/Applications/Resonant Synth.app" \
  ~/Library/Audio/Plug-Ins/VST3/"Resonant Synth.vst3" \
  ~/Library/Audio/Plug-Ins/Components/"Resonant Synth.component"
```

It prints nothing when it works. It removes the quarantine flag from the three files and changes nothing else on your Mac. Keep the quotes: the names contain a space. If you keep `resonant-render`, run the same command on it too: `xattr -d com.apple.quarantine /path/to/resonant-render`.

### Without Terminal: the Standalone app only

1. Double-click `Resonant Synth.app`. macOS says it cannot verify the app: click **Done** (not *Move to Trash*).
2. Open **System Settings › Privacy & Security**, scroll down to *Security* and click **Open Anyway** next to the message about Resonant Synth. Confirm with your password.
3. From now on the app opens normally.

On macOS 14 and earlier you can also Control-click the app, choose **Open**, then **Open** again. Neither route reliably reaches the plug-ins, which are loaded by your DAW and not opened by you: for those, use the Terminal command.

> **Still not showing up in Logic?** Open *Logic Pro › Settings › Plug-in Manager*, select Resonant Synth and click *Reset & Rescan Selection*. If it stays missing, restart the Mac once: the system caches the list of Audio Units.

## Install on Windows

1. **Unblock the zip before extracting it.** Right-click the downloaded zip › **Properties**, tick **Unblock** at the bottom of the *General* tab, click **OK**. Then extract it: everything inside comes out unblocked. If you prefer PowerShell, unblock the zip by its full path:

   ```powershell
   Unblock-File "$env:USERPROFILE\Downloads\resonant-synth-windows-<version>.zip"
   ```

   Already extracted? Point the command at the extracted folder, never at your home folder (from `C:\Users\<you>` it walks into protected system folders and fails with "access denied"):

   ```powershell
   Get-ChildItem -Recurse "$env:USERPROFILE\Downloads\resonant-synth-windows-<version>" | Unblock-File
   ```

2. Copy `Resonant Synth.vst3` to `C:\Program Files\Common Files\VST3\`. It is a **folder**: copy the whole folder, not the files inside it. Open that location by pasting the path into the File Explorer address bar; Windows asks for administrator permission, click **Continue**. Create the `VST3` folder if it is missing.
3. Put `Resonant Synth.exe` (the Standalone app) and, if you want it, `resonant-render.exe` wherever you like.
4. Restart your DAW and rescan plug-ins.

The first time you start `Resonant Synth.exe`, SmartScreen may say *Windows protected your PC*: click **More info › Run anyway**.

## Install on Linux

1. Extract the zip.
2. Copy `Resonant Synth.vst3` to `~/.vst3/` (create the folder if needed).
3. `Resonant Synth` (Standalone) and `resonant-render` can go anywhere, for example `~/.local/bin/`. They are already executable.
4. Restart your DAW (Bitwig, Reaper, Ardour) and rescan plug-ins.

The builds target recent distributions (built on Ubuntu 24.04); they need ALSA, FreeType and fontconfig, which desktop systems already have.

## Find it in your DAW

Resonant Synth is an **instrument**, made by **Controtempo**. Look for it among instruments, not effects.

| DAW | Where |
| --- | --- |
| Ableton Live | *Browser › Plug-ins › VST3 › Controtempo* (or *Audio Units*). If missing: *Settings › Plug-ins › Rescan*. |
| Logic Pro | New *Software Instrument* track › instrument slot › *AU Instruments › Controtempo › Resonant Synth*. |
| Reaper | *Insert virtual instrument on new track* › search "Resonant". |
| Bitwig | Device browser › search "Resonant Synth". |

## Build it yourself

Everything is open source. With CMake 3.22+ and a C++17 compiler:

```bash
git clone {{ site.repo }}.git
cd resonant-synth
cmake -S . -B build -DRESONANT_PLUGIN=ON
cmake --build build -j8
```

The first configure downloads JUCE 8 (about 100 MB). The [README]({{ site.repo }}#readme) covers the tests and the sound-design tools.

## Uninstall

Delete the files you copied: the `.vst3`, the `.component` (macOS), the app and `resonant-render`. The plug-in writes nothing else: its settings live inside your DAW projects. The Standalone app also keeps its audio and MIDI settings in a small `Resonant Synth.settings` file in your user settings folder (on macOS, `~/Library/Application Support/`).
