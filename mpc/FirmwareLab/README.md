# Firmware Lab V0.1 — firmware emulator adapter
This is the user's requested firmware-driven path. Native Morph Lab is a separate rejected experiment, not part of this signal path. The original ADSP-2105 emulation runs the user-provided 64K Vortex ROM via Lemus LX-FX-V 0.1.2 (commit 60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76). The SDK adapter controls the emulated physical panel, analog/resampling and codec via Unit, not an approximation of the effects.

## Build
Use Python 3.12+ and official inMusic Plugin Builder SDK 1.2 commit 0e1866d2bb7d7527b4a1bde532aa754516bd0544. In a checkout of this project run:
```
python prepare_force.py /path/to/local/lemus
python /path/to/sdk/tools/build.py . --target all
```
Core is materialized from git archive of the pinned commit, preserving its AGPL and MAME-derived BSD source notices. SDK is MIT; preserve SDK LICENSE. No proprietary firmware or emulated RAM/checkpoint is in this repository. Local testing: set TROLLFX_VORTEX_ROM to the user ROM path, then use the SDK host_sim on build/native/firmware-lab.dll. On standalone, user privately provides Content/firmware.bin in the plugin folder; no ROM is included in the distributable. Missing/wrong ROM is dry bypass (not an emulation test).
UID TFLX; six host parameters: Output, Program, Bank, Pedal Jack, Pedal Position, Input Pot. A/B selected by panel lamp feedback, 150ms physical switch pulse and cooldown; program change traverses physical detents. Pedal is a real modeled jack, not an arbitrary morph slider: behavior depends on firmware assignment. No exposed firmware parameter edits or EEPROM persistence yet. Host state restores six parameters, not full firmware RAM. Transport reset deliberately leaves running state intact; this must be tested in real host. Idle sleep disabled for exact active processing. No clipping limiter added to firmware output; high input can exceed full scale. 
## Local build evidence (2027-01-02)
SDK native/ARM32/ARM64 compile passed; static validation 0 errors/0 warnings after shortened knob label. UI preview 0 problems and visual inspection. Host_sim with actual ROM: 19 passes, 1 warning, 0 failures; firmware boot logged at 44.1kHz, latency 106 samples; main -6.50 dBFS peak, no clipping/nonfinite/denormals. In-place/out-of-place parity, 32/512 blocks, 200 parameter changes, six-parameter state recall passed. Warning -76 dBFS during silence (possible modeled noise, not isolated). Random sweep peaked +2.57 dBFS; keep input/output headroom. Desktop timing average 22.84%, worst 45.89% of 128-frame block. Not an ARM performance estimate. First-generation Force realtime performance is a major risk. No on-device test or deployment in this workbench experiment unless separately documented.
ARM32 SHA256 784f6bb9260e12364aee0af538f7231509586f8e83124d3e8afda7cf1484ef1a
ARM64 SHA256 d3644f6ced751ec774ddb22a18e35c4593ef15dcd6367e55318dbd3ebfc46627
ROM-free SDK package SHA256 a155b105626aaee3b1c86ae6bf698678d6c6a16a624857a4415af0862af8b12a.
