# Algorithm and hardware evidence — 2026-12-28

Independent TROLLfx research. This is a behavioral and hardware reference, not an extracted firmware implementation. Supersedes the provisional panel-OCR names previously in this document.

## Primary documentation

- [Lexicon Vortex Basic Operation](https://adn.harmanpro.com/product_documents/documents/1193_1340218913/Vortex_Basic_Op_original.pdf), Audio Morphing and Pedal Control.
- [Vortex user manual index](https://loopersdelight.com/tools/vortex/vortexman.html), with individual A/B block diagrams.
- [Vortex service manual](https://civade.com/AudioPro/Lexicon/lexicon_vortex_sm.pdf), theory of operation, diagnostic timing, schematics.
- [Vortex main board schematic](https://civade.com/AudioPro/Lexicon/Vortex.pdf).
- [ADSP-2105 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ADSP-2105.pdf).

## Verified program index

| Position | Factory pair | Selected documented behavior |
|---:|---|---|
| 1 | Reflexion | Envelope-sensitive detune, echoes and panning |
| 2 | Atmosphere | Echoes and stereo vibrato |
| 3 | Orbits | A/B fast and slow variations of rotary effects |
| 4 | Centrifuge | Rotary modulation |
| 5 | Aerosol | Modulators into cascade looper (A) |
| 6 | Mosaic | Refer to manual diagrams |
| 7 | Maze | Refer to manual diagrams |
| 8 | Duo | Refer to manual diagrams |
| 9 | Deja Vu | Cascade looping and envelope-dependent echo output (A) |
| 10 | Choir | Refer to manual diagrams |
| 11 | Shimmer | Refer to manual diagrams |
| 12 | Sweep | Refer to manual diagrams |
| 13 | Shadow | Refer to manual diagrams |
| 14 | Cycloid | Refer to manual diagrams |
| 15 | Bleen | Resonator, amplitude modulation, echo and panning (A); ring-modulated echo feedback (B) per basic operation |
| 16 | Fractal | Envelope-dependent input/feedback blend, cascade echoes, panning and glide (A/B) |

Bleen A detailed diagram: [manual p54](https://www.easymanua.ls/lexicon/vortex-manual-2/manual?p=57). The short basic operation guide characterizes A differently; use the detailed block diagram as the better starting point. [Aerosol A](https://www.easymanua.ls/lexicon/vortex-manual-2/manual?p=37) and [Fractal](https://www.easymanua.ls/lexicon/vortex-manual-2/manual?p=59) describe two independent feedback controls: input-versus-recirculation mix and blend of the two echo returns. At the pure recirculation extreme new input is excluded; this is not just a feedback gain knob.

## Confirmed morph behavior

- Interpolate parameters, audio connections, LFO destinations and envelope-follower destinations.
- Arbitrary A/B register pairs; user can stop anywhere via pedal, edit either endpoint while hearing the intermediate state.
- Automatic morph duration spans approximately 10 ms to 10 s; both endpoints' rates contribute, exact rate law unknown.
- Two echo subdivisions of tapped time. Exact quantization and behavior at delay memory limits require tests.

## Hardware and emulation leads

| Device | Evidence |
|---|---|
| Vortex | ADSP-2105 at 10 MHz, 1K x 24-bit program RAM, 512 x 16-bit data RAM, four 64K x 4 audio DRAM devices, CS4216 stereo codec. 320 clocks per sample implies nominal 31.25 kHz. 64K 16-bit audio words are approximately 2.1 seconds aggregate, not a guarantee of 2 s per channel. |
| Midway DCS audio | Same ADSP-2105 at 10 MHz; MAME models this complete arcade audio subsystem, but its mono streaming/sample firmware is not the Vortex effects engine. |
| Alex | Z80 host and proprietary Lexichip 1 (not ADSP-2105); 31.25 kHz per service manual. Relevant only as a period Lexicon reference. |
| JamMan (original rack) | Z80 host and Lexichip 2; not interchangeable with Vortex. |
| MPX 1 | Z80 controller plus ADSP-2115 for routing/non-reverb effects and separate Lexichip. Manufacturer describes flexible serial/parallel effect routing and A/B variation morphing. Potentially useful same-family engineering reference; no common source code or identical algorithms established. |
| Ensoniq ESP | ES5510 MAME core is a separate DSP architecture, useful as an emulation methodology reference only. |

Open-source resources:
- [MAME ADSP-21xx CPU core](https://github.com/mamedev/mame/blob/master/src/devices/cpu/adsp2100/adsp2100.cpp) (BSD-3-Clause source header; specifically defines ADSP2105 and ADSP2115).
- [MAME DCS board](https://github.com/mamedev/mame/blob/master/src/mame/shared/dcs.cpp) (BSD-3-Clause source header).
- [MAME ES5510 core](https://github.com/mamedev/mame/blob/master/src/devices/cpu/es5510/es5510.cpp).
- [Alex service manual](https://civade.com/AudioPro/Lexicon/LEXALEXServicemanual.pdf).
- [JamMan schematics](https://civade.com/AudioPro/Lexicon/Jamman.pdf).
- [MPX 1 service manual](https://civade.com/AudioPro/Lexicon/lexicon_mpx1.pdf).
- [MPX 1 product information](https://lexiconpro.com/en-US/products/mpx1) and [manufacturer feature sheet](https://adn.harmanpro.com/product_documents/documents/1118_1340213598/mpx1sheet_original.pdf).

No working Vortex-specific MAME driver verified. CPU emulation alone does not supply the effects firmware. A board simulation would need boot and program memory mappings, DRAM address/data timing, codec SPORT frames and clocking, controls/ADC, panel and EEPROM; validate using original, self-authored diagnostic test programs before considering any legally provided firmware. No ROM requested or obtained.

## Proposed independent morph lab

Existing native prototype interpolates delay length and feedback with scalar smoothing only. Preserve it as a baseline. Build a preallocated graph with shared delay histories, modulatable taps, two feedback returns, resonator/filter, gain/AM, panner, two LFOs and envelope follower. Scene descriptors specify audio edge gains, control edge gains, endpoint parameter mappings and curves. Morph edge gains and parameter values rather than only mixing final outputs. Keep states alive, use sample delays for feedback, limit loop gains, and implement a deliberate freeze state with new input excluded. Define finite automatic transition duration and direct manual position with continuous reversal.

Example original design: two delay return routes interpolate from independent to crossed using gain matrix g * [[1-c,c],[c,1-c]], with 0 <= c <= 1 and normal g < 1. Modulation routing is a separate matrix. These equations are proposals, not verified Lexicon internals.

Research tests: impulse per input at endpoints and intermediate morph positions; compare output against an aligned endpoint crossfade. Inject an impulse before morph and observe its recirculation while input is silent. Measure LFO sidebands, envelope response to level bursts, timing and pitch changes during delay moves, stereo crossfeed and interrupted morphs. Start with controlled synthetic stimuli. Compare floating-point modern and optional 31.25 kHz fixed-point reference modes. Actual hardware measurements still required; no exact firmware equations or preset values established here.
