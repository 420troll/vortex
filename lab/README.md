# TROLLfx Vortex DSP Laboratory v0.1

Interactive local-only observation of Lemus LX-FX-V tag lx-fx-v-v0.1.2. Probe uses public board/CPU inspection APIs without patching firmware or writing RAM. The user supplies their own verified firmware 1.1; no binary ROM is supplied.

## Build (Linux/WSL)
Checkout upstream Lemus exact tag; let LEMUS point to its machines directory.
```sh
g++ -O3 -std=c++17 -I"$LEMUS" trollfx_lab.cpp "$LEMUS/vortex/core/adsp2105.cpp" "$LEMUS/vortex/core/board.cpp" "$LEMUS/vortex/core/unit.cpp" "$LEMUS/vortex/core/adsp21xx_dasm.cpp" -o trollfx_lab
```
Edit ROM path in trollfx_lab.py to your private firmware location (default expects sibling mame-vortex/roms/vortexexec/vortex.bin). Run python3 trollfx_lab.py, open http://localhost:8765/. One browser tab at a time.

## What is measured
100 ms codec-rate simulation chunks (not wall-clock realtime), program and data RAM snapshot differences, delay RAM snapshot differences (256 words per pixel), CPU PC and instruction delta, baseline difference counts, sampled codec input/output, signal RMS, relay and lamp state. Scope is decimated to 125 points per chunk without anti-aliasing; impulse or higher frequencies may be missed. Memory changes are observed differences, not write counts or decoded DSP parameters. Mark baseline before an A/B transition, then record / export CSV. A/B invokes the firmware's own morph. The expression pedal is a separate assignable control; not guaranteed to be a morph-position control. Cycle A/B and sweep pedal are independent scripted controls. This digital-only diagnostic skips the analog simulation; no live audio playback or DAW routing. Trace records summary metrics (not full memory or waveforms).

## Tested
On Windows PC via WSL Ubuntu 24.04: compiled and ran smoke test, version-specific ROM verified by Lemus, two 100ms samples, 256 delay blocks, 20 PM words changed on A/B event. Windows HTTP 200 and POST validated: 125 scope points, observed RAM changes. Browser launched via Windows; visual rendering not independently inspected.

These original lab files are AGPL-3.0-or-later to match upstream integration. Keep upstream notices and source available. Firmware stays private.
