# Kit84

A drum machine plugin (AU / VST3 / Standalone) with two machine models:

- **Analog**: analog-style synthesized kick, snare, toms, rim, clap. Hats and cymbals are built from metallic oscillators and noise, then crushed to 6-bit like the original cymbal ROMs.
- **Digital**: the same voices retuned and run through 8-bit µ-law companding with ~25 kHz sample-and-hold, for an early-80s sample-ROM character.

Everything is synthesized, so no samples are used.

## MIDI map (GM, works with Logic Drum Machine Designer / Ableton Drum Rack layouts)

| Note | Instrument | Note | Instrument |
|---|---|---|---|
| 36 (C1) / 35 | Kick | 42 / 44 | Closed HH (chokes Open HH) |
| 38 / 40 | Snare | 46 | Open HH |
| 37 | Rim | 49 / 52 / 55 / 57 | Crash |
| 39 | Clap | 51 / 53 / 59 | Ride |
| 41 / 43 | Low Tom | 56 | Cowbell |
| 45 / 47 | Mid Tom | 54 | Tambourine |
| 48 / 50 | Hi Tom | 69 / 70 | Cabasa |

Every instrument has Level, Tune (±12 st), Decay and Pan. The global controls are Machine, Lo-Fi, Drive, Velocity sensitivity and Master. Click an instrument's name in the UI to audition it.

## Install

Builds come from GitHub Actions (see `.github/workflows/build.yml`). Push to `main`, or start the workflow by hand, then download the artifacts from the run. Pushing a `v*` tag also creates a release.

**Mac (Logic):**
```
unzip Kit84-mac-AU.zip -d ~/Library/Audio/Plug-Ins/Components/
unzip Kit84-mac-VST3.zip -d ~/Library/Audio/Plug-Ins/VST3/
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Kit84.component ~/Library/Audio/Plug-Ins/VST3/Kit84.vst3
killall -9 AudioComponentRegistrar
```
Then rescan in Logic: Settings → Plug-in Manager → Reset & Rescan Selection.

**Windows (Ableton Live 12):** unzip `Kit84-win-VST3.zip` into `C:\Program Files\Common Files\VST3\`, then Rescan under Preferences → Plug-Ins.

## Build locally

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DKIT84_COPY_AFTER_BUILD=ON
cmake --build build --config Release
```
JUCE 8.0.4 is fetched automatically. To use your own JUCE checkout, pass `-DJUCE_DIR=/path/to/JUCE`.

## Code layout

- `Source/dsp/DrumEngine.h`: all the sound generation. It doesn't depend on JUCE, so you can render it offline.
- `Source/PluginProcessor.cpp`: parameters, MIDI handling, presets, state.
- `Source/PanelEditor.h`: the UI.

## Signing the Mac installer
Add these repository secrets (Settings > Secrets and variables > Actions). Until they exist, Mac builds are unsigned.

- `MAC_CERTS_P12`: your Developer ID Application and Developer ID Installer certificates exported together as a .p12, then base64 encoded (`base64 -i certs.p12 | pbcopy`)
- `MAC_CERTS_PASSWORD`: the password you gave the .p12
- `APPLE_ID`, `APPLE_TEAM_ID`, and `APPLE_APP_PASSWORD` (an app-specific password from account.apple.com)
