# Lemus LX-FX-V 0.1.2 beta reference
2026-12-28

## Decision
Pause dual-DSP experiments; retain as a future concept. Study and validate the single-DSP reference first. No changes to upstream or the existing emulator in this audit.

Upstream: https://github.com/lemus-dev/lemus/tree/lx-fx-v-v0.1.2
Tag: lx-fx-v-v0.1.2
Commit: 60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76

## Architecture
- ADSP-2105 at 10 MHz, hardware audio rate 31.25 kHz, 320 DSP cycles per stereo audio frame.
- Emulated SPORT1 serial/autobuffer, timer, wait states, external delay RAM (64K 16-bit words), panel and EEPROM.
- The original firmware drives the effect processing and morph behavior; the exact internal morph law remains a research question. The firmware can modify its interrupt template dynamically.
- Lemus includes modeled analog filtering, gain, codec and resampling; see machines/vortex/core/unit.cpp and docs/research.md. Analog matching is not fully verified.
- Upstream ADSP core includes arithmetic fixes to the MAME-derived implementation (mixed/unsigned multiplication, accumulator sign extension and rounding); do not assume a stock MAME core is numerically equivalent.

## PC test
Unmodified tagged source compiled with g++ 13.3.0 under WSL Ubuntu 24.04 on the user's Windows PC. Built core and headless firmware, bench, corners and render executables. Used the user's existing local 64 KiB firmware; SHA-1 c50543fbb67fc8406072f448a7a6b601ea63aa01. Firmware is not included or redistributed. No native Windows VST3 was installed or tested.

Upstream firmware check: **All passed**. Verified boot, panel/encoders, switches/footswitches, pedal range, DRAM, ROM checksum, EEPROM, resonator, tone frequencies/levels, all sixteen parameter ranges (1–64), bank switching, store/clear/step, bypass/tap, pedal assignment, persistence and input indicators.

Upstream bench (time 1): percentages of a single CPU core; short headless test, not DAW CPU measurement.

| Workload | Average core % | Worst % |
|---|---:|---:|
| Idle | 3.63 | 50.53 |
| Reflexion | 15.67 | 43.86 |
| Reflexion 44k | 14.47 | 45.21 |
| Atmosphere | 12.90 | 30.96 |
| Deja Vu | 13.79 | 39.86 |
| Shimmer | 18.43 | 34.75 |
| Fractal | 18.09 | 36.28 |

No corners sweep or hardware audio A/B comparison run yet.

## Next development/research priorities
1. Offline reference renders of representative factory A/B effects using a synthetic impulse, swept tone and noise; test pedal positions, timing, feedback tails and repeatability.
2. Determine whether morphing across a given pair updates coefficients, delay addresses, program instructions and/or routing. Do not assume simple crossfade or universal arbitrary effect-to-effect morph.
3. Explore an original editor/controller for the 16 selected parameters, safe serialized panel operations, MIDI learn, morph and tap controls. Upstream currently exposes five host parameters: input, program, parameter selector, pedal connected, pedal position; MIDI is not consumed for mapping.
4. Save morph scenes as endpoint pair + pedal position + edits. Do not claim interpolation creates a new firmware endpoint until tested. State snapshots containing audio RAM are not equivalent to clean presets.
5. Review component licensing before any integration: upstream full project is AGPL; MAME-derived DSP core files carry BSD terms. Preserve applicable notices and obligations. Keep copyrighted firmware external, and use a distinct interface.

Sources: upstream machines/vortex/docs/research.md, firmware.md, improvements.md; core/adsp2105.h, core/adsp2105.cpp, core/unit.cpp; plugin/PluginProcessor.cpp; tools/checks/firmware.cpp, tools/bench/main.cpp.
