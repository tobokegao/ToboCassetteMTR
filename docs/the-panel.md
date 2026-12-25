[Tobo Cassette MTR](../README.md) › The panel

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

## The panel

![The panel](img/panel_parts.png)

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

---

← [Quick start](quick-start.md)   |   [Contents](../README.md#documentation)   |   [How it works](how-it-works.md) →
