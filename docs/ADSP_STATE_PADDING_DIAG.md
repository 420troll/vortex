# Save-state diagnostic: predecode and combined

Sequential replay of the 16-pair firmware test isolated each raw save-state mismatch (pairs 2–16) to one byte, offset 583 relative to the end of the CPU + delay RAM region. Pair 1 was byte-identical. CPU and delay RAM contents were identical; no other serialized byte differed. The C++ layout probe on the tested Linux x86-64 compiler ABI reported:

```
EEPROM 552 ADC 8 codec 20 codec_start 565 clipR_offset 17 codec_tail_padding 583..584
```

The differing byte is therefore trailing alignment padding of Cs4216Port, not a codec field. This explains the raw-state comparison result without relaxing checks on any meaningful device state. Audio hashes matched for all tested cases. This is an ABI-specific result, not an assumption about ARM layout. Future tests should serialize named fields or explicitly canonicalize documented padding while retaining the original raw-state checks. No optimization promoted on performance grounds; ARM execution and repeatable target profiling remain outstanding.
