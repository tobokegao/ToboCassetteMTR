[Tobo Cassette MTR](../README.md) › How it works

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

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

---

← [The panel](the-panel.md)   |   [Contents](../README.md#documentation)   |   [Parameters for automation](parameters-for-automation.md) →
