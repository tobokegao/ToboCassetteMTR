[Tobo Cassette MTR](../README.md) › Building from source

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

## Building from source

You need Windows, Visual Studio 2022 or later with the C++ tools, CMake 3.22 or later, and JUCE 9 in a folder named `JUCE` next to `CMakeLists.txt`.

```
cmake -S . -B build
cmake --build build --config Release --target ToboCassetteMTR_VST3
```

The plug-in is written to `build\ToboCassetteMTR_artefacts\Release\VST3\`. Two test programs are built the same way: `ProcTest` (the processor without a host: switching, bypass, saved settings, odd block sizes, invalid input) and `PanelShot` (draws the panel to PNG files).

---

← [Troubleshooting](troubleshooting.md)   |   [Contents](../README.md#documentation)   |   [License and credits](license-and-credits.md) →
