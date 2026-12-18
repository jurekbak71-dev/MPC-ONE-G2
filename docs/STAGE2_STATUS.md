# Stage 2 / 0.2.0 — 18 December 2026

**Development build. Not a complete or hardware-qualified release.**

## DSP
- Real stereo chain TAPE → ECHO → DOUBLETRACK → LO-FI, global input / mix / output. Original stage-1 echo implementation kept.
- TAPE: optimized float adaptation of Jerzy TapeDrive's program-dependent compression and biased saturator concept (previous source revision 3ee7f10f69b9488f5cc10087be1a54df097ef789). Separate drive, bias, magnetic memory, compression, bump and HF loss, modulation, tape speed, dropouts, hiss, crosstalk; eight invented machine profiles and six formula profiles. Rational waveshaper avoids sample-rate tanh/pow; no claim of physically accurate hysteresis, measured tape response or oversampling.
- DOUBLETRACK: two relative delay decks, signed lag, stereo width, blend, wobble/drift, feedback, sum/invert/bounce, crossfeed, auto flange; seven musical modes. Relative negative lag delays A rather than reading future signal. No fixed latency/PDC implementation; through-zero is relative and modulation may introduce varying delay.
- LO-FI: nine device profiles with distinct bandwidth, saturation, speaker-body filtering, stereo-to-mono, crackle, hum, rumble, speed drift, four guitar cab variants and two amp profiles. Analytic approximation, no measured IR or electrical model. User IR not exposed; studio and neutral profiles are not bit-transparent except with module bypass.
- 106 declared parameters, all mapped to real functions and accessible from UI. First 45 parameter indices, ranges and defaults remain unchanged; new modules start disabled to preserve stage-1 sound. Stage-1 state file forward compatibility across parameter-count change is not yet verified.
- Eight actual complete built-in programs: Echo Init, Clean Studio Tape, Vintage Cassette, Four Heads, Stereo Double, Tape Flange, Valve Radio, Worn Echo.
- Buffers preallocated; smooth wet bypass, gains and selected controls; disabled new modules stop processing once fades settle. Static mode changes still need listening tests and may cause audible transitions. Random extreme parameter sweep can exceed 0 dBFS by design (gain staging available); no output limiter claimed.

## Ergonomics
- MAIN includes first-row sound shaping and direct on/off and wet balance of every module, input/global mix/output. Six hardware keys with 13 pages: F1 MAIN, F2 TAPE (two), F3 ECHO (two), F4 HEADS (four), F5 DOUBLE (two), F6 LO-FI (two). Repeated press cycles documented sub-tabs.
- All controls x ≤ 1000 of 1280, avoiding usual Q-Link sidebar; consistent rows of four and actual Q-Link bindings. Menu overlay for model/choice selection; 77 px knobs, 84×68 toggle targets, level faders. Group and namespace-specific names, rate resolution .01 Hz, sweep .1 s. New skin is a parameter-bound native developer version, not the finished artwork with animated tape reels and meters.
- Generated skin via SDK then deterministic organizer, packaged by SDK through scripts/build-mpc.sh. See stage2-main.png and stage2-ui-overview.jpg.

## Verified
- GCC x86-64, echo core regression at 44.1/48/96 kHz and 672000 extreme samples.
- Module tests: distinct profiles, separate parameters, relative lag and auto flange, mono and exact bypass, 447045 extreme automated samples; exact block partition invariance. ASan/UBSan pass with detect_leaks=0 (LeakSanitizer blocked by execution environment; leak check not verified).
- Official host simulator: 20 passed, 0 warnings, 0 failures; 106 parameters, byte-identical same-version state, variable blocks, in-place, random tests. One external SDK compiler header warning (format truncation), not a host-simulator warning.
- Eight 2-second drums renders, all non-silent, peak below 0 dBFS; no subjective/AB listening or measured hardware comparison. Random sweeps at high gains can exceed full scale.
- SDK preview 13 pages, zero reported problems. SDK skin-only validator: 0 warnings, 0 errors; all handles and PNG references in range/present, Q-Link rectangles enclose their controls. Rendered overview inspected.
- New GitHub Actions ARM job configured for SDK native + ARM32/ARM64 builds on ubuntu-22.04; outcome pending, not local hardware verification.

## Next
- Verify cross build and native skin on physical MPC One Gen 2: install only after authorization; CPU, audio latency, save/restore across versions, feedback and automation under load.
- Audible/spectral tuning against previous TapeDrive and measured reference devices; dynamic oversampling/anti-aliasing; improved physical tape transport and feedback; exact freeze; safe high-gain handling.
- Real custom animated controls from GUI kit, actual DSP telemetry and meters, touch XY, macro destinations and scene morph, host-specific physical-pad feasibility; flexible module order and IR loading. No unsupported controls exposed yet.
