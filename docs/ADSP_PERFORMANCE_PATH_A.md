# Path A — ARM interpreter performance workbench, 2027-01-02
Pinned Lemus V0.1.2 60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76. All experiments materialize temporary core source from git archive, preserving the reference. No original firmware, audio or RAM contents are distributed.
Run Python 3.12+ on WSL/Linux:
```
python performance.py /path/to/lemus /private/vortex.bin --out private_performance.json --repeat 2
python opcode_profile.py /path/to/lemus /private/vortex.bin private_opcode_profile.json
python state_diag_all.py /path/to/lemus /private/vortex.bin private_state_diagnosis.json
```
Three seconds/pair at 44.1 kHz, 48 seconds per variant, stereo deterministic synthetic noise, A/B press and reversal, tail, real detent movements, fresh board from initialized saved state; exact hashes of host float output and serialized board bytes, instruction counts, underruns and clipping count. Each variant compiles independently (g++ -O2 / -ffp-contract=off, compiler variant -O3 -flto). Output per block timing uses wall time; single run is exploratory, not statistically robust. 
| Variant | Audio matches | Raw state matches | Avg block cost % | Worst block % |
|---|---:|---:|---:|---:|
|reference|16/16|16/16|15.842|62.018|
|fastregs|16/16|16/16|16.625|66.528|
|predecode|16/16|1/16|15.927|85.719|
|gain tables + noise cache|16/16|16/16|16.902|282.529|
|combined|16/16|1/16|18.681|167.697|
|compiler O3 LTO|16/16|16/16|16.127|89.819|
All 96 cases: instruction count matches reference, converter underruns 0. No candidate demonstrated reliable improvement; none promoted. High worst-block values may include OS scheduling jitter. Predecode raw saved-state discrepancies need diagnosis; isolated pair 2 retest showed identical 137386 bytes (CPU 5681, DRAM and peripheral bytes all identical). Do not infer padding-only until full sequential diagnosis. Exact cached-op word guard handles boot/program writes/restore; does not prove correctness independently. Keep raw-state strict gate. 
## Dynamic opcode mix (firmware actually running)
439,132,466 guest instructions; 16 pairs A/B/reverse; aggregate categories, no proprietary words:
| Category | Count | % |
|---|---:|---:|
| NOP | 16,749,409 | 3.814 |
| group-0 load immediate | 8,652,376 | 1.970 |
| direct DM group-0 (includes external & MMIO) | 123,591,209 | 28.144 |
| parallel ALU/MAC dual read | 32,894,316 | 7.491 |
| other MAC/ALU read/write | 127,089,073 | 28.941 |
| other | 130,156,083 | 29.639 |
This changes priority: memory operations then ALU/MAC forms. Not all direct DM accesses are internal; do not claim 28.1% native coverage. 
## ARM-specific NEON candidate
Original resampler's four-lane reduction order preserved with explicit nonfused multiply/add intrinsics and scalar tail. x86 scalar fallback 6144 cases pass (not NEON parity). Cross-compiled actual ARMv7 NEON test using Zig 0.17.1 arm-linux-gnueabihf.2.31 cortex_a17 -ffp-contract=off. No ARM execution or performance result. Test NEON on authorized ARM target before integrating; verify denormal/FTZ, alignment, compiler, full output parity and worst-case timing. 
No Force write or restart. Existing firmware VST is unchanged. Next: collect actual ARM cost using standalone harness on authorized test host/emulator; investigate state mismatch, profile internal vs external direct accesses and MAC/ALU operations, evaluate hot execution loops and dispatch under ARM toolchain rather than assuming desktop speedup.
