[Tobo Cassette MTR](../README.md) › Tested environment and known limits

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

## Tested environment and known limits

- Tested on Windows 11 with REAPER 7.86, at 44.1, 48 and 96 kHz. The output in REAPER was checked against the development model. Other DAWs have not been tested yet.
- The recorder itself was not available to measure. The model is built from its circuit diagram, its specifications and its service adjustment values, and from published data for the tape. Treat the result as a model of the recorder, not as a copy of one unit.
- A switch (TAPE, NR) takes effect about 50 ms after it is moved.
- The hiss is random noise. Two renders of the same project differ slightly when HISS is above 0.
- Windows only. There is no macOS version yet.

If something does not work, please open an [issue](https://github.com/tobokegao/ToboCassetteMTR/issues) with the name and version of your DAW.

---

← [Latency and CPU](latency-and-cpu.md)   |   [Contents](../README.md#documentation)   |   [Troubleshooting](troubleshooting.md) →
