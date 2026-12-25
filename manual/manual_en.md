# Tobo Cassette MTR

Tobo Cassette MTR is a free VST3 effect for Windows. It recreates one input of a 1990s four-track cassette recorder: the mic preamp and the channel fader, the three-band EQ, the recorder's noise reduction, and the tape itself, with its hiss, hum, and wow and flutter. Drive it gently for the warmth of a cassette, or push the tape hard for a crushed lo-fi sound.

![Tobo Cassette MTR](docs/img/screenshot.png)

- **Format**: VST3, 64-bit Windows, mono or stereo
- **Price**: free
- **License**: AGPL-3.0-or-later (the source is in this repository)

This plug-in is an independent work. It is not affiliated with, endorsed by, or sponsored by any hardware manufacturer.

## Features

- **Built from the circuit**: the preamp, the channel fader and the EQ are a simulation of the recorder's circuit diagram, with its part values. The EQ's ranges and frequencies match the recorder's specifications.
- **The recorder's noise reduction**: a two-band sliding compander of the kind that 1990s cassette multitracks used, with its encoder and decoder. You can also play the tape encoded but not decoded, as a sound of its own.
- **The tape**: tape saturation, the high-frequency loss of the head and the tape at 9.5 cm/s and at 4.75 cm/s, tape hiss, mains hum, and wow and flutter.
- **Amounts, not just switches**: HISS, HUM and WOW/FLUT are knobs. 5 is the amount the model gives for the recorder; 0 turns them off; 10 is more than the recorder had.
- **Calibration as on a recorder**: REC CAL and PLAY CAL trim the record and playback levels, and the TAPE LEVEL meter shows how hard the tape is driven.
- **A panel from a 3D model**: one input strip seen from straight above, rendered in Blender. It scales from 50% to 150%.
- **A bypass without a click**: BYPASS crossfades to the input, delayed by the same amount as the processed sound.

## Install

1. Download `ToboCassetteMTR_{VERSION}_win64.zip` from the [latest release](https://github.com/tobokegao/ToboCassetteMTR/releases/latest) and unzip it.
2. Copy the folder `Tobo Cassette MTR.vst3` (the whole folder, not just the file inside it) to `C:\Program Files\Common Files\VST3\`.
3. Start your DAW and let it scan for new plug-ins. In REAPER: `Options` > `Preferences` > `Plug-ins` > `VST` > `Re-scan`.
4. The plug-in appears as **Tobo Cassette MTR** (Tobokegao).

To update, close the DAW and replace the folder with the new one. To uninstall, delete the folder.

No installer or extra runtime is needed. The plug-in is not code-signed. It does not connect to the internet, and it does not read or write files of its own; its settings are saved in the DAW project. (JUCE, the framework it is built with, links the networking libraries of Windows, but the plug-in does not use them.)

## Quick start

1. Put Tobo Cassette MTR on a track or a bus.
2. Play. With the default settings the sound goes through the preamp, the EQ, the noise reduction and the tape at 9.5 cm/s, with a little hiss and wow.
3. To drive the tape harder, turn **REF LEVEL** to the left (toward -30 dBFS). Watch the **TAPE LEVEL** meter. Bring the level back with **OUTPUT**.
4. For a darker, wobblier tape, move the **TAPE** switch down to **4.75**.
5. Turn **HISS**, **HUM** and **WOW/FLUT** to taste. Turn them to 0 for a clean tape.
6. Shape the sound with **HI**, **MID** (with **F-SHIFT**) and **LOW**.
7. Click **BYPASS** to compare with the sound without the plug-in.

## The panel

![The panel](docs/img/panel_parts.png)

| Part | What it does |
|---|---|
| **HISS** | The amount of tape hiss, from 0 to 10. 5 is the modeled amount; 10 is 12 dB more and 2.5 is 12 dB less. Hiss is heard only when the tape is in use. |
| **HUM** | The amount of mains hum (100 Hz and its harmonics), from 0 to 10. 5 is the modeled amount, scaled like HISS. 0 by default. Like the hiss, it is heard only when the tape is in use. |
| **HI** | The high shelf of the EQ (10 kHz), from -15 to +15 dB. |
| **MID** | The midrange EQ, from -15 to +15 dB, at the frequency set by F-SHIFT. |
| **F-SHIFT** | The frequency of MID, from 0.2 to 6 kHz. |
| **LOW** | The low shelf of the EQ (80 Hz), from -15 to +15 dB. |
| **REF LEVEL** | The level in dBFS that corresponds to the tape's reference level, from -30 to 0 dBFS (default -18). A lower setting drives the preamp and the tape harder. |
| **OUTPUT** | The level out of the plug-in, from -24 to +24 dB. It only changes the volume. |
| **WOW/FLUT** | The depth of wow and flutter, from 0 to 10. 5 is the modeled amount. |
| **TRIM** | The preamp's gain, from 0 to 49.6 dB. More gain drives the preamp into clipping and sends more level into the EQ and the tape. |
| **TAPE switch** | **9.5**: tape at 9.5 cm/s. **OFF**: no tape (the preamp and the EQ only). **4.75**: tape at 4.75 cm/s. At 4.75 the noise reduction is not used, as on the recorder. |
| **NR switch** | **ON**: encode before the tape and decode after it. **OFF**: no noise reduction. **ENC**: encode only, so the tape is heard as it was recorded, without decoding (brighter and more compressed). |
| **FADER** | The channel fader, from -60 to +10 dB, before the EQ and the tape. Raising it drives the tape harder. |
| **TAPE LEVEL meter** | The level into the tape, after REC CAL: 26 segments from -30 to +10 dB, where 0 dB is the tape's reference level. The segments are yellow up to 0 dB and red above it. |
| **REC CAL** | Record level trim, from -6 to +6 dB. **-** and **+** step by 0.1 dB (1 dB with Shift). Hold - or + to repeat. Double-click the readout to reset it to 0. |
| **PLAY CAL** | Playback level trim, from -6 to +6 dB, used the same way as REC CAL. |
| **BYPASS** | Turns the plug-in off and on, with a short crossfade. The key stays down while the plug-in is bypassed. |

All knobs turn by dragging up and down. Double-click a knob or the fader to reset it. Right-click the panel to change its size or open the About page.

## How it works

The signal goes through the same stages as one input of the recorder:

1. **Preamp** (TRIM) and **channel fader** (FADER). Both are part of the circuit simulation, so a high TRIM clips like the real preamp.
2. **EQ**: HI, MID with F-SHIFT, LOW.
3. **Noise reduction, encoder** (NR switch ON or ENC, 9.5 cm/s only).
4. **Tape**: REC CAL, saturation, the losses of the head and the tape, hiss, wow and flutter, PLAY CAL.
5. **Noise reduction, decoder** (NR switch ON, 9.5 cm/s only).
6. **Hum** (with the tape only) and **OUTPUT**.

REF LEVEL sets where your DAW's levels sit on this chain: the level you set corresponds to the tape's reference level (0 dB on the TAPE LEVEL meter). The rest of the chain is fixed by the circuit, as on the recorder.

The model runs inside the plug-in at 96 kHz, whatever the project's sample rate. The clipping of the preamp and EQ, and the saturation of the tape, run at four times that rate to keep aliasing low. When a switch changes, the new path starts quietly in the background and is crossfaded in after about 50 ms, so switching does not click.

## Parameters for automation

| Name in the DAW | Range | Default |
|---|---|---|
| Trim | 0 to 49.6 dB | 0 dB |
| Fader | -60 to +10 dB | 0 dB |
| EQ High | -15 to +15 dB | 0 dB |
| EQ Mid | -15 to +15 dB | 0 dB |
| EQ Mid Freq | 200 to 6000 Hz | 1000 Hz |
| EQ Low | -15 to +15 dB | 0 dB |
| Tape | off, on | on |
| Tape Speed | 9.5 cm/s, 4.75 cm/s (no NR) | 9.5 cm/s |
| Noise Reduction | Off, On, Encode only | On |
| Rec Cal | -6 to +6 dB | 0 dB |
| Play Cal | -6 to +6 dB | 0 dB |
| Hiss | 0 to 10 | 5 |
| Hum | 0 to 10 | 0 |
| Wow & Flutter | 0 to 10 | 5 |
| Reference Level | -30 to 0 dBFS | -18 dBFS |
| Output | -24 to +24 dB | 0 dB |
| Bypass | off, on | off |

**Bypass** is the BYPASS key on the panel. Some DAWs list a second Bypass, which is the DAW's own. Both do the same thing.

The TAPE switch on the panel sets two parameters: Tape (off in the middle position) and Tape Speed.

## Latency and CPU

The plug-in reports its delay to the DAW, which compensates for it. The delay comes from converting to and from the model's 96 kHz, and from the filters that keep aliasing low:

{LATENCY}

On the development PC, one instance (stereo, 44.1 kHz, noise reduction on) used about 15% of one CPU core. Paths that are not heard are stopped, so OFF positions cost less.

## Tested environment and known limits

- Tested on Windows 11 with REAPER 7.86, at 44.1, 48 and 96 kHz. The output in REAPER was checked against the development model. Other DAWs have not been tested yet.
- The recorder itself was not available to measure. The model is built from its circuit diagram, its specifications and its service adjustment values, and from published data for the tape. Treat the result as a model of the recorder, not as a copy of one unit.
- A switch (TAPE, NR) takes effect about 50 ms after it is moved.
- The hiss is random noise. Two renders of the same project differ slightly when HISS is above 0.
- Windows only. There is no macOS version yet.

If something does not work, please open an [issue](https://github.com/tobokegao/ToboCassetteMTR/issues) with the name and version of your DAW.

## Troubleshooting

| Problem | What to try |
|---|---|
| The plug-in does not appear in the DAW | Check that the whole folder `Tobo Cassette MTR.vst3` is in `C:\Program Files\Common Files\VST3\`, then re-scan the plug-ins. |
| Windows blocks the plug-in | This may be Smart App Control in Windows 11: the plug-in is not code-signed, so it can be blocked. Windows has no way to allow a single app. The only way to use the plug-in is to turn Smart App Control off (Windows Security > App & browser control), which lowers the protection of the whole PC, so decide with care. Recent versions of Windows let you turn it on again later. See [Microsoft's explanation](https://support.microsoft.com/en-us/windows/smart-app-control-frequently-asked-questions-285ea03d-fa88-4d56-882e-6698afdb7003). |
| The sound is distorted | Turn REF LEVEL to the right, or lower TRIM and FADER. Look at the TAPE LEVEL meter: if the top segments light up, the tape is being driven past its reference level. |
| The sound is too quiet or too loud after driving the tape | Use OUTPUT. It changes only the volume. |
| There is noise even with nothing playing | That is the tape hiss and the hum. Turn HISS and HUM to 0, or set the TAPE switch to OFF. |
| The panel is too large for the screen | Right-click the panel and choose a smaller size. Sizes that do not fit the screen are greyed out. |

## Building from source

You need Windows, Visual Studio 2022 or later with the C++ tools, CMake 3.22 or later, and JUCE 9 in a folder named `JUCE` next to `CMakeLists.txt`.

```
cmake -S . -B build
cmake --build build --config Release --target ToboCassetteMTR_VST3
```

The plug-in is written to `build\ToboCassetteMTR_artefacts\Release\VST3\`. Two test programs are built the same way: `ProcTest` (the processor without a host: switching, bypass, saved settings, odd block sizes, invalid input) and `PanelShot` (draws the panel to PNG files).

## License and credits

Tobo Cassette MTR is free software under the GNU Affero General Public License, version 3 or later (`LICENSE`). It is built with JUCE and the VST 3 SDK. Their licenses, and those of the libraries that JUCE compiles into the plug-in, are in `THIRD_PARTY_LICENSES.txt`. See `CREDITS.md` for more.

VST is a registered trademark of Steinberg Media Technologies GmbH.

## Version history

### 0.1.3 ({DATE})

- Driving the preamp and the EQ into clipping (with TRIM, for example) now makes much less aliasing. Sounds that do not clip stay the same.
- The reported delay is a little longer (2.2 ms at 48 kHz; it was 1.9 ms). The DAW compensates for it.
- The CPU load is a little higher (about 15% of one core in stereo on the development PC; 0.1.2 used about 13%).
- The TAPE LEVEL meter is now yellow up to 0 dB and red above it.
- The panel opens smaller (60% instead of 75%), and a 50% size has been added. Projects saved with an earlier version keep their panel size.
- The manual explains what to do when Smart App Control in Windows 11 blocks the plug-in.

### 0.1.2 (2026-12-25)

- Tape saturation now has much less aliasing. Previously, with loud high notes, tones that do not belong to the sound could appear, even far below the notes. The sound of ordinary material changes only very slightly.
- The CPU load is a little higher (about 13% of one core in stereo on the development PC; 0.1.1 used about 11%). The manual used to say 6%, which was the load of one channel.

### 0.1.1 (2026-12-25)

- Fixed the timing of the sound when the plug-in is bypassed from the DAW. In DAWs that keep running a bypassed plug-in, the sound came out too early by the reported delay (1.9 ms at 48 kHz). The BYPASS key on the panel was not affected.
- Bypassing from the DAW now uses the same crossfade as the BYPASS key.

### 0.1.0 (2026-11-29)

- First release.
