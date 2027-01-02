# TROLLfx Morph Lab — recovery and A/B probe (2027-01-02)
## Recovered baseline
- Main 21c8fb4fc89a02e71bbd240ccd8ebcf010c35c92. Keep original ADSP experiments on their existing branches.
- Native `src/dsp/morph_engine.cpp` is deliberately independent: stereo fractional delay with shared delay history, smoothed single delay length, feedback and fixed crossed feedback. No phaser, diffusion, independent tap times, envelope/LFO or variable routing yet.
- `vst/` is separate, an original editor around Lemus 0.1.2 (AGPL). Prior chat reports a Windows x64 build, but installation/playback/state recall not reverified on this date. No Force build.
- Windows recovered `C:\\Users\\Gamer\\TROLLfx-Lemus-Reference-v012` and `C:\\Users\\Gamer\\TROLLfx-Lemus-Reference-tests-v012`. Latter contains existing compiled trollfx_lab, firmware, bench, corners and render tools. User ROM present; no ROM contents or dump in Git.
- Upstream latest per https://lemusdev.org/lx-fx-v and source https://github.com/lemus-dev/lemus/tree/lx-fx-v-v0.1.4 . Reviewed machines/vortex/core/{board.h,unit.h}, docs/{firmware.md,research.md,improvements.md}, README. 0.1.3 fixes idle CPU burst, Windows DAW crash/freeze cases; 0.1.4 improves ROM scan startup. Do not replace working v0.1.2 build before comparison.
## Architecture and evidence
ADSP-2105, 10 MHz, 320 cycles/stereo frame at 31.25 kHz. 1K x 24 PM, 512 x 16 DM, external 64K x 16 delay RAM (~2.097 s aggregate), banked EPROM and EEPROM. Lemus uses a patched MAME-derived instruction core, board, serial codec and analog/converter simulation. Program interrupt template is patched per effect (upstream research.md); this does not identify exact coefficient/routing transforms. Upstream tests and measured echo timing support firmware fidelity but no aligned dry/wet hardware waveform, stereo and decay verification. Native engine is not firmware-equivalent.
## New read-only experiment
Ran recovered v0.1.2 lab executable through WSL, private user ROM. Per preset and condition start fresh instance/factory initialized state, same deterministic noise, amplitude .35, 30 x 100 ms settle chunks and one baseline chunk; then 40 x 100 ms snapshots, either no action or A/B command (150 ms switch hold in lab). No RAM writes by probe; no live DAW/Force changes.
|Factory pair|Control max PM words differing from baseline|A/B max|Extra PM addresses observed changing over control|
|---|---:|---:|---:|
|1 Reflexion|66|267|208|
|5 Aerosol|54|261|206|
|9 Deja Vu|57|260|207|
|11 Shimmer|62|269|208|
|16 Fractal|64|269|206|
Control bank final A, treatment final B in all cases. Large PM spike in second 100 ms chunk. PM changes also occur without morph, so raw counts alone do not prove routing or identify instructions. Counts are snapshot differences, not write counts. 100 ms sampling misses transient writes; no audio causality inferred. Test input is mono duplicated to both channels. Reproduce via protocol in lab/README.md: pr=pair, pa=1, plug=0, pos=0, signal=3, amp=.35, act=0 or 1, mark=1 for baseline. Compare address sets over snapshots.
## Next work
1. Keep v0.1.2 and test v0.1.4 separately; repeat golden renders on both, verify compiler/CPU/state and automation.
2. Instrument program writes (time, PC, destination, classify runtime interrupt vs overlays), DM coefficient changes and external DRAM reads/writes (address, time, context); make read-only event trace, bounded buffers. Classify legitimate program loading separately from coefficient changes and routine background overlays. Monitor per-channel impulses and full codec output, not existing decimated scope.
3. Independent experiment: two independently variable taps per side plus phased all-pass stages, diffusion and four-line feedback delay network. Shared feedback/history, interpolate audio/control edge gains, delay lengths, damping, modulation depths and output routing; keep endpoints active internally. Smooth fractional reads; provide separate glide versus click-free moving tap mode. Use bounded stability-preserving feedback matrix, finite auto morph time, manual reversal, and controlled freeze. A phaser can open into a diffuse reverb without crossfading two final outputs. This is a proposed original design, not a claim that Vortex contains this reverb topology.
4. Measure controlled impulse, isolated L/R injection, burst then morph into silence, endpoint crossfade null comparison (align latency), reverse at midpoint, long tails, stability and CPU. Monitor feedback return and tap trajectories. Only then integrate desktop VST and assess Force via Plugin Foundry. Keep dual-DSP concept deferred.
5. Preserve AGPL and upstream notices in Lemus-based work. Keep original native DSP separate, no proprietary ROM in repository or packages.
