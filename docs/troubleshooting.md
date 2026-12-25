[Tobo Cassette MTR](../README.md) › Troubleshooting

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

## Troubleshooting

| Problem | What to try |
|---|---|
| The plug-in does not appear in the DAW | Check that the whole folder `Tobo Cassette MTR.vst3` is in `C:\Program Files\Common Files\VST3\`, then re-scan the plug-ins. |
| Windows blocks the plug-in | This may be Smart App Control in Windows 11: the plug-in is not code-signed, so it can be blocked. Windows has no way to allow a single app. The only way to use the plug-in is to turn Smart App Control off (Windows Security > App & browser control), which lowers the protection of the whole PC, so decide with care. Recent versions of Windows let you turn it on again later. See [Microsoft's explanation](https://support.microsoft.com/en-us/windows/smart-app-control-frequently-asked-questions-285ea03d-fa88-4d56-882e-6698afdb7003). |
| The sound is distorted | Turn REF LEVEL to the right, or lower TRIM and FADER. Look at the TAPE LEVEL meter: if the top segments light up, the tape is being driven past its reference level. |
| The sound is too quiet or too loud after driving the tape | Use OUTPUT. It changes only the volume. |
| There is noise even with nothing playing | That is the tape hiss and the hum. Turn HISS and HUM to 0, or set the TAPE switch to OFF. |
| The panel is too large for the screen | Right-click the panel and choose a smaller size. Sizes that do not fit the screen are greyed out. |

---

← [Tested environment and known limits](tested-environment-and-known-limits.md)   |   [Contents](../README.md#documentation)   |   [Building from source](building-from-source.md) →
