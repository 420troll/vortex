# Morph Lab 0.1.0 build evidence (2027-01-02)
Original native DSP experiment, not an ADSP firmware emulator or a copy of Lexicon effects. SDK 1.2 commit 0e1866d2bb7d7527b4a1bde532aa754516bd0544. Foundry run 20270102T083400Z-22f78de4. UID TFEe. 18 parameters, six presets, stereo. Native DLL and ARMv7/AArch64 compiled with zero errors/warnings. SDK host simulator: 20 pass, zero warnings/failures. Independent C++ test passed at 31250/44100/48000/96000 Hz: bypass, silence, all 36 scene pairs, reversals, late tail and finite outputs. UI preview audit passed. Desktop CPU average 0.79% block, max 3.28%; not an on-device benchmark.
Package SHA-256: 79e5afafce05b9fca1809a90c19ccadf9ee10fac57e0fada3dc3de024a6cc44f
ARM32 SHA-256: d155b2e3efa24f0f060d0a8879e6b1c4d508daf0a2ad5487273bcbed551eaacb
ARM64 SHA-256: fd093388fdee6ff4dc7f58a042707458d527a71c8bc2584632326b8664c40334
Hardware audition and CPU performance remain unverified. No firmware or Lemus ROM in this package. Delay time interpolation can produce pitch movement; morph time is a smoothing time constant. 
