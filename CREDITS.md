# Credits

Copyright (C) 2026 tobokegao

Tobo Cassette MTR is free software, released under the GNU Affero General Public License, version 3 or later (see `LICENSE`).

It was made with help from Claude (Anthropic).

## Software it is built with

- **JUCE 9** by Raw Material Software Limited (used under the AGPLv3) - https://github.com/juce-framework/JUCE
- **VST 3 SDK** by Steinberg Media Technologies GmbH (MIT License), as shipped with JUCE - https://github.com/steinbergmedia/vst3sdk
  VST is a registered trademark of Steinberg Media Technologies GmbH.

The licenses of these and of the other libraries that JUCE compiles into the binary (zlib, libpng, the IJG JPEG software, HarfBuzz, SheenBidi, LunaSVG, PlutoVG, FLAC, libogg, libvorbis) are in `THIRD_PARTY_LICENSES.txt`.

## Panel graphics

The panel is a render of a 3D model made for this plug-in with Blender (https://www.blender.org/). The lettering uses Arial Bold.

## The model

The signal processing was written for this plug-in. The preamp, the fader and the EQ are a simulation of a 1990s cassette multitrack's circuit diagram. The noise reduction follows published descriptions of a two-band sliding compander. The tape stage was fitted to the recorder's specifications, its service adjustment values, and published tape data. The recorder itself was not measured.

This plug-in is an independent work. It is not affiliated with, endorsed by, or sponsored by any hardware manufacturer. All product names belong to their respective owners.
