# FUIMADANE – SEIÐR

A granular instrument and a live audio effect for Linux. Start with a voice recording, turn it into four layers, or freeze a few seconds of live sound and scan through it.

## 0.1.3 desktop test builds

See [TESTING.md](TESTING.md) for CLAP, VST3, standalone and macOS AU instructions. This branch is for testing. The existing public alpha is available below.

## Linux x86_64 · 0.1.2 Public Alpha

Download the Linux ZIP from [Releases](https://github.com/Chmod666music/Fuimadane-SEIDR/releases). Extract it before launching. Use copies of important projects during the alpha.

| Tool | Standalone | Search in your VST3 host |
| --- | --- | --- |
| SEIÐR | Fuimadane-SEIDR-0.1.2-x86_64.AppImage | Fuimadane - SEIDR |
| SEIÐR FX | Fuimadane-SEIDR-FX-0.1.2-x86_64.AppImage | Fuimadane - SEIDR FX |

**Upgrading from 0.1.0** · Close your DAW. Move the old `Fuimadane - Granular Synth Lab.vst3` and previous FX bundle to a backup outside all plug-in scan folders. Both VST3 class IDs are unchanged. Avoid scanning two copies of the same plug-in. Check a copy of an existing session before saving over it.

**Installation** · Copy both complete .vst3 folders from VST3 to ~/.vst3 and rescan. To run standalone, allow execution in your file manager. If FUSE is unavailable, try the argument `--appimage-extract-and-run`.

The four Linux binaries reference GLIBC up to 2.35 and GLIBCXX up to 3.4.30. Your system also needs compatible audio and desktop libraries.

## Try it

**Instrument** · Choose SAMPLE and LOAD SAMPLE, open a recording and play a MIDI note. Set START and END around a sustained sound. Add more layers, open MIX and try XY MORPH with an Infinity path. SAVE ALL stores a .fui13 preset.

**Effect** · Insert SEIÐR FX on a stereo track. Play audio for a few seconds, press FREEZE and drag the loop markers. Switch SCAN to Ping Pong and adjust DRY/WET. A .fuifx preset stores settings. Captured audio is temporary. Render the track to keep a particular frozen sound.

For standalone FX, start with headphones at low volume. Select an input and output in Options and check monitoring before unmuting the input.

## Known issue and recovery

Version 0.1.2 checks the actual X11 window size and restores a collapsed FX window automatically. This applies only to the standalone effect. If a narrow strip persists, close the app and back up your FX settings before using safe mode. From the extracted Linux directory run once:

```bash
FUI_FX_SAFE=1 ./Fuimadane-SEIDR-FX-0.1.2-x86_64.AppImage
```

This skips the previous FX session. Closing the app normally may replace that session. Quit and reopen without the variable. Please report repeat occurrences with your desktop environment, display scaling and screen size.

## Feedback

[Report an issue](https://github.com/Chmod666music/Fuimadane-SEIDR/issues) with your distribution, DAW, sample rate, buffer size and steps to reproduce. Please remove private paths and recordings from logs and attachments.

## Credits

Developed by Fuimadane, based on [Granular Lab](https://github.com/gatovillano/granular-lab) by the Granular Lab Contributors. See Notices for the original MIT notice and third-party licence texts.

## Licence and source

SEIÐR changes © 2026 Fuimadane. Published under the GNU Affero General Public License version 3 only (AGPL-3.0-only). See LICENSE. The original Granular Lab code retains its MIT notice. JUCE 8.0.6 is used under AGPLv3 and the included Steinberg VST3 SDK 3.7.12 under GPLv3. Other components retain their own licences.

## Building

Use the complete source ZIP from the release for an offline copy of the build sources, or clone with the JUCE submodule:

```sh
git clone --recurse-submodules https://github.com/Chmod666music/Fuimadane-SEIDR.git
cd Fuimadane-SEIDR
```

For the Linux packaging build, run the complete source ZIP directly with Python 3 on Linux x86_64. This requires Docker or Podman and network access to Debian and the AppImage tools. GitHub's automatic source archives omit submodules.

```sh
python3 SEIDR-0.1.3-test-source.zip
```

For a local native build with CMake 3.22+ and a C++20 compiler run `cmake -P BUILD.cmake` from the source directory. The Linux dependencies are listed in packaging/linux.sh. Windows and macOS builds are experimental. The scripts target VS 2022 x64 on Windows and require Xcode tools on macOS. No signing or notarization is configured.
