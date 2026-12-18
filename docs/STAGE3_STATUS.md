# Magnetic Tape Machine 0.3.0 — development test milestone

18 December 2026. The owner reported 0.2.0 works on their MPC One Gen 2: all GUI pages display, Q-Link and touch work, sound is satisfactory. That is user-reported hardware evidence for 0.2.0, **not** for 0.3.0.

## Changes
- All 106 previously implemented IDs, ranges, defaults, VST UID and eight programs preserved.
- 117 parameters total: 113 editable controls and four non-automatable display telemetry parameters. Fifteen native pages on six function keys; F1 twice for PERFORM and F3 three times for MACHINE.
- Assignable two-axis macro with nine destinations, independent X/Y selection or None, shared Amount, Glide, XY On, neutral 50% axes, default off. Motion adds bounded offsets to DSP values without writing over manual settings. Modulation smooths at audio block rate. Positive XY feedback is capped at 98%, unless the manual setting already exceeds 98%, in which case it cannot increase it further. Explicit oscillate and direct feedback retain their original semantics. XY does not enable a bypassed module. In sync mode time is governed by tempo division.
- Native parameter-bound images on MACHINE: echo-loop phase controls reel frames and a derived capstan display; four head images follow the actual enable settings (not audio level). Input/output peak envelopes are calculated from the actual stereo signal, with a 30 Hz nominal publication rate and decay, in dBFS; not calibrated VU meters. Lo-Fi image follows selected device profile. Original provided reel artwork and metal texture reused.
- No periodic or synthetic UI activity as a substitute for audio telemetry. Telemetry uses atomic parameter values, no host automate callbacks in DSP processing. Whether the MPC skin polls them continuously needs physical testing.
- Original 13 developer pages remain reachable; compact controls preserve the 1000-pixel Q-Link-safe area. XY can be controlled through Q-Link/normal controls even if native XYPad rendering or touch is unsupported.

## Local verification
- All previous echo/module core tests at 44.1/48/96 kHz, finite output, exact bypass and block-partition test.
- New performance integration tests: XY disabled or centered yields exactly equal stereo samples; all nine destinations produce changes to the audio path; feedback cap, smoothing, display peak calibration, decay, phase/bypass and non-automatable metadata verified.
- Official host simulator: 20 passed, 0 warnings, 0 failures; byte-identical same-version state roundtrip; no automate callbacks.
- Compared actual previously compiled 0.2.0 adapter to current 0.3.0 using SDK host simulator: default and non-default 0.2.0 state chunks preserve all 106 parameters; new controls neutral/off. All eight presets produced bit-identical stereo 24-bit rendered WAV (3-second SDK drums input).
- SDK preview and static skin validation: 15 pages, zero reported problems. The SDK preview explicitly substitutes a placeholder for XYPad; this is not evidence that the hardware supports it.

## Unverified / remaining
- This is a software development test, not a production release. Physical MPC integration, screen refresh, XY touch, hardware CPU, project reload, Q-Link page switching and audio audition on 0.3.0 remain unverified. ARM Actions must pass and binaries inspected before the test package is provided.
- No MPC pad event integration or scene mode added: host routing is unverified. No new measured device IR, oversampling, PDC, reorderable routing or truly lossless freeze. Stage 2 tonal DSP algorithms intentionally unchanged so defaults are regression-safe.
- Reel rotation illustrates the simulated echo loop, not an actual electromechanical tape transport; meters display peak, not VU/RMS. Telemetry is excluded from manual/Q-Link UI, but SDK state chunks still include those non-automatable parameters. DSP overwrites readings during processing.
- SDK compiler emitted the existing framework snprintf warning on x86-64; no warning from the core test code. Hardware CPU figures cannot be inferred from desktop timings.

SDK dependency: inMusic MPC Plugin Builder SDK commit 0e1866d2bb7d7527b4a1bde532aa754516bd0544; docs/ui-reference.md sections 6.6 and 6.14, framework/mpc_plugin.h. 
