**Resonant Synth VERSION**: an original struck (modal) instrument with a built-in reverb, as a VST3/AU plug-in and a standalone app. Free and open source.

## Download

| System | File | Contents |
|---|---|---|
| macOS 11+ (Apple Silicon and Intel) | `resonant-synth-macos-VERSION.zip` | Resonant Synth.app, .vst3, .component (AU), resonant-render |
| Windows 10/11 (64-bit) | `resonant-synth-windows-VERSION.zip` | Resonant Synth.exe, .vst3, resonant-render.exe |
| Linux x86_64 | `resonant-synth-linux-VERSION.zip` | Standalone, VST3, resonant-render |

`SHA256SUMS.txt` lists the checksums of the three archives.

> **The builds are not signed or notarized.** On macOS, remove the quarantine flag after copying the files, or macOS refuses to open them and your DAW may silently skip the plug-in:
> ```bash
> xattr -dr com.apple.quarantine "/Applications/Resonant Synth.app" \
>   ~/Library/Audio/Plug-Ins/VST3/"Resonant Synth.vst3" \
>   ~/Library/Audio/Plug-Ins/Components/"Resonant Synth.component"
> ```
> On Windows, unblock the zip (Properties › Unblock) before extracting it.

Full install guide and how to play it: https://morellid.github.io/resonant-synth/ (Italiano: https://morellid.github.io/resonant-synth/it/)

Licence: the plug-in and app link JUCE and are AGPL-3.0; the core and render CLI are MIT. Source: https://github.com/morellid/resonant-synth
