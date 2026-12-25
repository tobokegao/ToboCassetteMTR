[Tobo Cassette MTR](../README.md) › Version history

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

## Version history

### 0.1.3 (2026-12-25)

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

---

← [License and credits](license-and-credits.md)   |   [Contents](../README.md#documentation)
