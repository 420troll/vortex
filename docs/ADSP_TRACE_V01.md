# ADSP-2105 firmware trace V0.1 — 2027-01-02

## Reproduce

```sh
python3 tools/firmware_trace/trace_v012.py /path/to/lemus-v012 /private/vortex.bin 1 9 16
```

Run in WSL or Linux with g++ and a pinned Lemus checkout (60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76). Optional `--out` writes a new private JSON report containing per-window metadata; never put private ROMs, disassembly, audio dumps or checkpoint states into Git. Compile occurs in a temporary copy of core; existing files are not patched. Source marker strings are validated before edits. Source HEAD checked, not a full dirty-tree check. If distributing a derived Lemus binary, preserve appropriate AGPL and BSD notices and source obligations.

## Method

Factory initialize, power on, choose effect, 3 s pre-roll using deterministic noise at codec rate, then 15 * 100 ms blocks. Fresh instances for control, A/B action (150 ms press), and A/B with trace disabled. Trace groups actual internal program/data RAM writes and external DRAM reads/writes by last executed DSP PC and destination region, counts writes including unchanged values, and tracks changed-write counts per site. Internal boot loader assignments bypass program_write; SPORT DMA/autobuffer may use a stale last-PC and should be separated in a later version. No complete instruction trace, ROM words, memory contents, or decoded coefficients emitted.

Trace-on/off hashes of 46,875 stereo codec frames are identical for each of 3 A/B runs. This tests whether tracing itself affects output in the instrumented binary, not a comparison with separately compiled pristine upstream or physical Vortex. This is non-real-time instrumentation, not suitable for plugin audio callback.

## Observed results

| Factory pair | steady PM writes | A/B PM writes | steady external reads | A/B external reads | external writes in each condition |
|---|---:|---:|---:|---:|---:|
|1 Reflexion|335242|334969|562500|562505|187500|
|9 Deja Vu|311010|310709|562500|562505|187500|
|16 Fractal|381019|380725|562500|562505|187500|

All three: 12 external delay-memory reads and 4 writes per frame in the no-action observation window, 5 additional reads over the A/B window. Each of 12 steady-state read sites and 4 write sites is consistent with one access per frame in the observed totals. Does not establish twelve distinct independent delays or prove a specific topology; writer/site reuse can depend on firmware code. PM is continuously written even without A/B, contradicting any interpretation that all PM writes are effect changes. A/B snapshots had many more different words in the earlier test, but total write counts are similar.

## Next analysis

- Evidence-gated static disassembly via upstream vortexdasm and ADSP instruction reference; distinguish runtime audio interrupt and control overlays.
- Trace ordered per-frame external addresses, group access by actual executed instruction and identify circular buffer wrap/relative offsets. Use isolated L and R impulses, tone sweeps and silence. Report candidate read-to-write relationships with confidence, not inference as proof.
- Reversible panel tests: settle, read display, change one detent, reverse, repeat. Compare no-edit vs edit and trace PM/DM destinations, then validate audible change. Separate asynchronous SPORT writes.
- Automate discovery across 32 endpoints, parameters, morph duration and intermediate states. Only promote mappings with repeatable causal evidence; derive an original graph and validation tests.
- Build AGPL Lemus-based bench separately from independent native DSP; do not copy proprietary firmware or UI artwork into the distribution.

Source and tools: see [previous recovery](LEMUS_MORPH_RECOVERY_20270102.md), [Lemus](https://github.com/lemus-dev/lemus/tree/lx-fx-v-v0.1.2), [ASR10 parameter discovery](https://github.com/420troll/TROLLfx-ASR10-Research/tree/research/asr10-automated-parameter-discovery-v2).
