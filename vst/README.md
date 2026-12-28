# TROLLfx Morph Lab v0.1 (Windows VST3)
Original control interface around Lemus LX-FX-V 0.1.2 (commit 60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76), with native Unit analog and codec stages. These files and the upstream integration are AGPL-3.0-or-later. Retain all upstream copyright/license notices; upstream code obtained from https://github.com/lemus-dev/lemus . No ROM or proprietary panel graphics included.

## Build
Clone Lemus and check out lx-fx-v-v0.1.2, then initialize its pinned JUCE submodule. Copy machines/vortex/plugin/PluginProcessor.cpp and .h beside these files (unmodified upstream processor, except optional getName return string change to TROLLfx Morph Lab). Our PluginEditor.h replaces the original panel interface. CMake uses a separately located upstream source tree.
```powershell
cmake -S . -B build -G 'Visual Studio 18 2026' -A x64 -DLEMUS_ROOT=C:/path/to/lemus
cmake --build build --config Release --target TROLLfxMorphLab_VST3
```
Place the user's own firmware v1.1 (64 KiB, SHA1 c50543fbb67fc8406072f448a7a6b601ea63aa01) at %APPDATA%/TROLLfx/MorphLab/vortex.bin or set TROLLFX_VORTEX_ROM to the file path. Never distribute the firmware. Copy generated .vst3 bundle to the host's scanned VST3 directory.

## Functionality
All factory programs and both A/B banks, editable 16 firmware parameters via selector and relative value detents, input level, expression pedal, register store/clear/step, preset/register switch, pedal/tap and footswitches, bypass. Session state is upstream board state serialization. Host automation: upstream input, program, selector, pedal presence/position. The A/B and value detents are panel commands, not independent host automation parameters. No direct absolute parameter controls or arbitrary intermediate endpoint capture yet. The expression pedal controls its firmware-assigned parameter, not a universal continuous morph. A/B uses firmware morph timing. No direct MIDI mapping yet.

The distinct editor does not reproduce the original physical panel. Experimental build: real DAW and state recall testing still required.
