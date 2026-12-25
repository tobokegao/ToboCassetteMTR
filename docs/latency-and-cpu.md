[Tobo Cassette MTR](../README.md) › Latency and CPU

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

## Latency and CPU

The plug-in reports its delay to the DAW, which compensates for it. The delay comes from converting to and from the model's 96 kHz, and from the filters that keep aliasing low:

| Sample rate | Delay |
|---|---|
| 44.1 kHz | 104 samples (2.4 ms) |
| 48 kHz | 106 samples (2.2 ms) |
| 88.2 kHz | 141 samples (1.6 ms) |
| 96 kHz | 80 samples (0.8 ms) |
| 176.4 kHz | 267 samples (1.5 ms) |
| 192 kHz | 290 samples (1.5 ms) |

On the development PC, one instance (stereo, 44.1 kHz, noise reduction on) used about 15% of one CPU core. Paths that are not heard are stopped, so OFF positions cost less.

---

← [Parameters for automation](parameters-for-automation.md)   |   [Contents](../README.md#documentation)   |   [Tested environment and known limits](tested-environment-and-known-limits.md) →
