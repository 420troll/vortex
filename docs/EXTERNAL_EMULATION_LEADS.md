# External emulation leads — 2026-12-28

## Lemus Vortex

Found [lx-fx-v](https://lemusdev.org/lx-fx-v), announced December 13, 2026, now listed as 0.1.2 beta. [Tagged source](https://github.com/lemus-dev/lemus/tree/lx-fx-v-v0.1.2/machines/vortex) was verified through GitHub file reads. The machine README describes ADSP-2105, 64K audio words, EEPROM, panel, codec and analog simulation. Original firmware is required and not included. No firmware obtained or copied.

The [chip header](https://github.com/lemus-dev/lemus/blob/lx-fx-v-v0.1.2/machines/vortex/core/adsp2105.h) and [implementation](https://github.com/lemus-dev/lemus/blob/lx-fx-v-v0.1.2/machines/vortex/core/adsp2105.cpp) use BSD-3-Clause headers (Aaron Giles, Lemus). They port MAME's instruction set and add control registers, SPORT1 autobuffering, timer, wait states, boot and cycle accounting. Whole Lemus repo AGPLv3; before any reuse, check the complete dependency/license chain and retain required notices. Potential portable core candidate for original TROLLfx microprograms, independent from commercial effect firmware and interface. No code imported yet.

Developer-reported tests: fixed echo timing within 0.2 ms against some recordings, service manual diagnostics passing, about 5.8% of one Apple M5 Max core for the busiest preset at 48 kHz. Not independently replicated. [Known inaccuracies](https://github.com/lemus-dev/lemus/blob/lx-fx-v-v0.1.2/machines/vortex/docs/improvements.md) include absence of matching dry reference, untested per-preset decays, uncertainties in analog taper and filter response. No claim of exact sonic equivalence.

## Other effects emulation

- [Eventide H3000](https://lemusdev.org/ev-fx-3000): Lemus describes three TMS32010 processors based on the MAME TMS320C1x core, 68A09 host, shared delay memory and synchronized execution. Strong reference for our planned dual DSP architecture; different ISA.
- [Alesis QuadraVerb 2](https://lemusdev.org/al-fx-quad2): MAME MCS-51 host and reverse-engineered Alesis DSP1 core; 128 instructions/sample, four LFOs and 256K delay words as reported. Alesis QuadraVerb and GT also in the Lemus catalog. Distinct chip designs.
- [Boss SE-70 upstream MAME](https://github.com/mamedev/mame/blob/master/src/mame/roland/boss_se70.cpp): explicitly skeleton, no sound/not working. Not a completed audio effect emulator.
- [Midway DCS upstream MAME](https://github.com/mamedev/mame/blob/master/src/mame/shared/dcs.cpp): ADSP-2105 at 10 MHz, same processor as Vortex; arcade audio subsystem, not a rack FX library.
- [Audio Centron FXP hardware](https://www.dtech.lv/techarticles_audiocentron.html): board inspection reports ADSP-2105 at 12.288 MHz with CS4215. Interesting exact-CPU sibling, no working emulator verified.

## Next decision

Consider the portable core as a reference or appropriately licensed dependency, keep original chip-bench regression tests, build a separate original dual-DSP board and own programs, and retain the native DSP prototype. No protected firmware or preset data needed for this research path. Do not treat independent third-party claims as our own test results.
