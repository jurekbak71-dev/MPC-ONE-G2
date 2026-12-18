# Magnetic Tape Machine 0.4.0 — native ergonomic / routing development test

18 December 2026. Owner's physical MPC One Gen 2 feedback on 0.3.0 GUI Fix 1:
GUI now visible but too small, knobs clipped, sliders tiny, poor visual quality;
meters not moving; repeated controls; wants reorderable chain and larger spring-return
XY with multiple destinations. Owner authorized START, not a production release.

## Changes
- 22 actual native pages grouped into the six hardware function keys, no more
  than 8 ordinary controls on a page. All 132 editable parameter IDs have exactly
  one explicit control slot (Pad X/Y additionally bound to the XY pad for touch,
  and meters/head/device displays are read-only bindings). The original 117 IDs,
  ranges, defaults and VST JMT1 UID remain unchanged; 19 new parameters appended.
- A new machined-knob filmstrip at native 160x160 px (96 frames), with 92x92
  compact frames for XY's top strip. Old 104 px frame had been placed in a 77 px
  bound; the new frame dimensions are identical to the native bounds. Large
  144x68 switch images, no miniature fader strips. Clear dedicated signal path,
  large dBFS bargraph and numeric peak values. No fictional peak or reel activity.
- ROUTING: 24 exact serial permutations of TAPE/ECHO/DOUBLE/LO-FI (touch
  selector/menu or Q-Link, not drag-and-drop), graphic of requested order,
  independent module enable controls and state persistence. During a live
  reorder the serial wet path fades to dry over 12 ms, changes the module
  execution order at zero wet contribution, then fades back over 12 ms; one
  instance of each DSP engine, no audio allocations, no second parallel graph.
  This is a short dry transition, not a simultaneous crossfade between two wet
  graphs. Existing engine tails/state retained. Physical audibility unverified.
- PERFORM: 960x392 px native touch area (376,320 px² vs 578x248 = 143,344 px²
  previously, 2.63x); both momentary axes are new 0..100 default-zero parameters,
  bound using documented ResetOnGestureEnd modifier. This avoids host reset
  default 0 producing negative full-scale old bipolar Macro X/Y. Four slots per
  axis (8 simultaneous assignments), nine previously working destination choices,
  independent signed -100..+100% depth, global amount, attack glide, separate
  release smoothing time constant. Same target sums with bounded modulation.
  Old centered Macro X/Y controls remain on XY MAN alongside pad axes as Q-Link
  fallback. With manual axes centered, release to zero produces unmodulated
  sound; if manually displaced they continue their existing modulation. Firmware
  implements gesture-end, so actual release, orientation and puck rendering
  must be physically verified, not inferred from the SDK placeholder.
- Meter update attempt: actual stereo peak envelope/phase previously written
  atomically but host did not display changing values. The SDK's host-sim
  checks audioMasterAutomate for programmatic updates. Now notify changed
  nonautomatable telemetry parameters at nominal 20 Hz (at most four callbacks
  per tick; value thresholds), with explicit image/label handle remapping.
  Live Meters switch disables host notifications (raw values continue to
  update). No requestDisplayUpdate because docs say that rebuilds the UI.
  Audio-thread host callbacks are bounded but SDK recommends avoiding them
  if possible; no documented editor idle callback on MPC. Hardware update
  and CPU remain unverified. No claim that meter fault is repaired on MPC.

## Tests
- Earlier core tests at 44.1/48/96 kHz, finite output, exact bypass.
- Stage 4: all 24 permutations unique and distinct actual output with four
  enabled modules; sample-boundary dry transition, rapid order changes finite,
  fully bypassed chain bit-exact across order changes. Eight signed mappings
  act on actual DSP, opposing assignment cancellation, saturation, release
  to exact neutral, existing feedback cap and all nine destination controls.
- SDK host simulator 20/20 PASS, state roundtrip, in-place, bounded audio.
  Programmatic Automate notifications observed; no UpdateDisplay rebuild.
  Tested old .3 VST chunks with 117 unchanged values; eight old/new program
  renders of SDK drums 3 s, stereo 24-bit WAV, bit-identical.
- Strict Entry v2 envelope / remap validation; native frame sizes, no ordinary
  slot overlap, all editable controls exactly once, Q-Link maps align with
  slots; 22 SDK preview pages and skin validator.
- SDK preview's XYPad is explicitly a placeholder. Screenshots are renderer
  outputs, not hardware screenshots or proof of touch release.

## Remaining
ARM32/64 workflow and binary check required for downloadable test package.
Physical MPC GUI, Q-Link/touch, peak refresh, auto-return and route switching
must be tested by owner. Tonal DSP intentionally unchanged for regression
safety. No new IR, true freeze, PDC, physical pad integration, measured hardware
models or production-release claim. The previous working package remains
available for rollback. SDK GCC header format-truncation warning is known.
