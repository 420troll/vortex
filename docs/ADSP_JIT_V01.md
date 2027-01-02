# Path B — ADSP-to-ARM dynamic translation prototype
2027-01-02. Original native translation code in a32_emit.hpp (AGPL-3.0-or-later), based on documented opcode semantics observed in pinned Lemus source, not copied firmware. Supports ADSP group-0 load-immediate (0x40–0x4f), no-operation (0x00), all 16 destination registers including SE/MR2 sign-extension and MR1 sign-fill of MR2. Produces A32 MOVW, LDR, STRH and BX LR at runtime, using AAPCS r0 = register pointer table and caller-clobbered r1/r2. Fixed-size block <=64 guest words; exact guest word guard, fallback on first unsupported form. No firmware bytes included. Guest cycle/accounting metadata is block count; **not integrated into the original scheduler**.
## Verification
Host model: 656 cases passed (144 edge tests and 512 randomized bounded blocks), including program-word mutation guard and unsupported opcode fallback. Model decodes emitted ARM instructions independently; not physical execution. 8 representative A32 words matched independently assembled ELF32 .text byte-for-byte. Zig 0.17.1 arm-linux-gnueabihf.2.31 cortex_a17 compiled a32-test-armv7 (ELF ARM EABI5). On ARM/Linux test harness uses private RW mapping then RX, clear instruction cache, invoke and unmap; not executed on ARM. No qemu-arm available. Do not claim a speed increase or deploy JIT code to Force until target execution policy, safety, parity and real-time deadlines verified.
## Reproduce
Host: g++ -O2 -std=c++17 a32_test.cpp -o a32-test-host && ./a32-test-host
ARM assembly oracle: zig cc -target arm-linux-gnueabihf.2.31 -mcpu=cortex_a17 -c a32_oracle.s -o a32_oracle.o; python verify_arm.py a32_oracle.o
ARM execution harness: zig c++ -target arm-linux-gnueabihf.2.31 -mcpu=cortex_a17 -O2 -std=c++17 a32_test.cpp -o a32-test-armv7
Run only on authorized suitable ARM Linux host or QEMU with matching target libc. 
## Next integration gate
1. Measure dynamic opcode *categories* across factory programs. Prioritize hot operations, including MAC+dual reads; do not translate protected firmware to a distributable native binary.
2. Keep firmware-supplied opcodes as runtime data, compile individual guest blocks privately. Full tag guard or PM write generation including boot/restores; never execute stale translation. 
3. Implement scheduler integration preserving PC/loop/interrupt, wait-state, timer/SPORT event ordering and all register side effects. Stop at exact event boundaries; unsupported ops fallback to reference semantics.
4. Preallocate bounded code cache with W^X and prepare/background compilation if target supports executable mappings; no memory mapping or allocation in the audio callback, no device changes. 
5. Use same 16-pair full-state/audio parity tests as interpreter path plus randomized instruction and event-boundary tests. Compare actual ARM CPU cost and worst callback timing.
