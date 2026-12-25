[Tobo Cassette MTR](../README.md) › Install

<!-- Generated from manual/manual_en.md by tools/make_docs.py. Change the source, not this file. -->

## Install

1. Download `ToboCassetteMTR_0.1.3_win64.zip` from the [latest release](https://github.com/tobokegao/ToboCassetteMTR/releases/latest) and unzip it.
2. Copy the folder `Tobo Cassette MTR.vst3` (the whole folder, not just the file inside it) to `C:\Program Files\Common Files\VST3\`.
3. Start your DAW and let it scan for new plug-ins. In REAPER: `Options` > `Preferences` > `Plug-ins` > `VST` > `Re-scan`.
4. The plug-in appears as **Tobo Cassette MTR** (Tobokegao).

To update, close the DAW and replace the folder with the new one. To uninstall, delete the folder.

No installer or extra runtime is needed. The plug-in is not code-signed. It does not connect to the internet, and it does not read or write files of its own; its settings are saved in the DAW project. (JUCE, the framework it is built with, links the networking libraries of Windows, but the plug-in does not use them.)

---

← [Features](features.md)   |   [Contents](../README.md#documentation)   |   [Quick start](quick-start.md) →
