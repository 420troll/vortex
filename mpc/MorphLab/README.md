# TROLLfx Morph Lab 0.1.0

Original stereo insert inspired by morphing as a creative workflow; **not a Lexicon firmware emulation**. Four independent fractional delay lines share a persistent feedback network; phase-shifter, delay diffusion, damped orthonormal/identity feedback interpolation, moving delay taps and routing gains continuously change together. No firmware or proprietary assets included. Tail history is retained while morphing; delay glides intentionally pitch-shift. All parameter values are saved through SDK state. No MIDI, tempo sync, freeze, sample import or direct firmware core in V0.1. Morph Time is a one-pole time constant, not a fixed exact A/B duration.

MORPH: Morph (A=0 B=100), Morph Time, Mix, Output; Scene A/B (6 original endpoints), Feedback scale, Size scale.
NETWORK: four independent line time scales, Damping, Crossfeed, Diffusion, Width, Mod Rate, Mod Depth. Six built-in scene-pair programs.

First audition: insert after a drum or synth track, start with Phase to Space, set Mix 55–70%, move Morph slowly, then reverse before reaching B. Try Flange to Echo, adjust per-line scales. Leave output headroom; high feedback, large time movement and bright sources may produce intentionally resonant effects. No device CPU or audible verification until tested on Force.

Standalone target SDK 1.2, UID TFEe. Requires OS 3.10.1+ and External Plugin Support. Knob FX mapping for MPC Sample firmware 1.4+ (Morph/Mix/Feedback; shift Time/Size/Mod). Not yet tested on Sample.

Offline engine test: g++ -std=c++17 -O2 tests/engine_test.cpp -o /tmp/morph-test && /tmp/morph-test
