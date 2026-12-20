# Magnetic Tape Machine — Jerzy Audio / MPC One Gen 2

**Development milestone 0.5.1. Not a finished MPC plugin. Do not install the host-test binary on hardware.**

Original stereo insert project: TAPE (magnetic record/reproduce), four-head ECHO, DOUBLETRACK (DECO-style stereo doubletracking, not a copy of Strymon's product), LO-FI playback devices, and PERFORMANCE (Q-Link, touch XY, scene and pad control).

![Five reference GUI screens](gui/Magnetic_GUI_Boards.png)

## Stage 5 — Tape response and navigation
Tape DSP recalibrated for distinct machine/formula/speed, independent bias and memory, stronger compression, resonant head bump, hiss/crosstalk and wow/flutter. Tape power is visible on each Tape page and directly editable on TAPE and ROUTING. Default Echo Init and all parameter IDs/ranges/defaults remain unchanged; presets with Tape enabled intentionally sound different. See [Stage 5 test report](docs/STAGE5_STATUS.md). Physical button/pad remapping is not exposed by the documented effect SDK.

## Stage 4 — ergonomic native layout, serial routing, multi-target performance
22 native pages, 132 editable controls with one explicit slot each, 160-pixel native knobs, 24 actual DSP orders with dry-transition switching, a larger momentary XYPad and four signed assignments per axis. The first 117 IDs and old preset sound are preserved. Meter telemetry now includes bounded host notification callbacks; hardware refresh and XY gesture-end remain unverified. See [Stage 4 status and validation](docs/STAGE4_STATUS.md).

## Stage 3 — assignable performance and live transport
With 0.2.0 confirmed by the owner on MPC, 0.3.0 implements 15 native pages, 113 editable controls, four non-automatable telemetry parameters, two assignable XY axes and real audio-derived peak meters. Open the PERFORM and MACHINE host tabs. Original 106 IDs and programs are preserved; eight old/new preset renders were bit-identical. See [stage 3 verification and known limits](docs/STAGE3_STATUS.md). Hardware rendering/refresh of new components is not verified.

## Stage 2 — four-module development chain
All four DSP modules now run in one stereo chain with 106 actual parameters and eight programs. Native developer UI uses six host tab groups and 13 subpages, with all controls in the safe area left of the Q-Link sidebar. The original GUI design kit is still the target for the final animated visual implementation.

![Native SDK-rendered MAIN screen](docs/stage2-main.png)

See [all UI pages](docs/stage2-ui-overview.jpg) and [full stage-2 technical report](docs/STAGE2_STATUS.md) for functionality, verified tests, limits and remaining work. The original 45 parameter indices are unchanged; new modules are off by default. Through-zero is relative lag without implemented PDC; profiles are musical approximations, not measured hardware. Performance XY/pads, IR, reorderable routing, hardware tests and production install remain outstanding.

## Repository structure
- `gui/`: complete GUI Design Kit 0.1, original art assets, clean static layers, 50 PNG resources, 116 proposed parameter IDs and 23 proposed Q-Link banks, offline HTML prototype. The five design boards are visual specifications, not native screenshots.
- `plugins/MagneticTapeMachine/`: native MPC SDK development project: four real DSP modules, adapter, manifest, 22 native developer subpages; original knob and transport assets, assignable XY; hardware pad/scene support pending.
- `tests/`: independent desktop DSP tests.
- `scripts/`: adapter generation and repeatable native test.
- `docs/`: status, source audit and actual DSP parameter-index map.

## Stage 1 / implemented
- One preallocated stereo recording loop, four independently adjustable playback taps with level, stereo balance, relative delay, feedback send, enable and polarity.
- Free / tempo sync, 20–1200 ms base time, 25–200% motor speed, smoothed control transitions, wow/flutter, correlated flutter drift, rare slip, nominal tape splice attenuation, age/HF loss, noise, bounded nonlinear feedback, output level, bypass and master output.
- Tape Stop fades wet while simulated delay lengthens; motor speed glides. Freeze is currently **input-gated decaying recirculation**, not an infinite lossless freeze. Oscillate raises loop gain, but actual sustained oscillation requires sufficiently high head sends and remains subject to tuning.
- Telemetry peak/phase computed in the core; not yet published to the native UI. No fictitious signal/CPU meters in the deployed adapter.
- 45 real parameters: Master Out first (SDK's parameter-0 load quirk) plus 44 ECHO parameters. See [native map](docs/echo_native_parameter_map.json); this implemented subset is separate from the 116 planned IDs. Do not reorder after projects exist.

Motor is an approximation using modulated fractional reads and fixed-time buffer writes; not an actual stop-and-resume tape-position integrator. Effective read delay is capped at 20s, so extreme BPM/head-position/speed combinations saturate at the limit. No claim of measured hardware emulation, lossless freeze, full oversampling, perfectly click-free mode transitions, phase-accurate physical transport, or CPU on MPC yet.

## Reproduce tests on Linux
Use the official inMusic MPC Plugin Builder SDK revision `0e1866d2bb7d7527b4a1bde532aa754516bd0544`. No SDK library or earlier proprietary DSP source is copied verbatim into this repository. Stage 2 adapts the owner’s TapeDrive compression / biased saturation concept. See STAGE2_STATUS.md.
```bash
git clone https://github.com/inmusic-software/mpc-plugin-builder-sdk.git ../mpc-sdk
git -C ../mpc-sdk checkout 0e1866d2bb7d7527b4a1bde532aa754516bd0544
./scripts/test-native.sh ../mpc-sdk
```
Requirements: C++17 GCC, Python 3, Pillow. The native test produces an x86-64 simulator library and PNG skin previews in ignored `build/`.

For ARM32 and ARM64, run the official SDK build with the generated skin (requires both cross compilers):
```bash
./scripts/build-mpc.sh ../mpc-sdk all gcc
```
The Actions ARM job attempts the same; its result must be verified before an installer is supplied.

## Original roadmap (stage 1 snapshot; see STAGE2_STATUS.md for current status)
1. Test ARM64 via the real SDK cross compiler, then physical MPC One Gen 2. ARM32 optional for collection compatibility.
2. Implement the TAPE module with actual model-dependent magnetics using Jerzy's own inspected previous source and retaining regression coverage; verify third-party dependencies separately.
3. Implement independent dual deck and relative lag, measured PDC for through-zero; implement LO-FI playback devices and authorized IR assets.
4. Integrate the original approved-style graphical layout (custom Q-Link bank mapping, heads, tape animation, dynamic meters, XY and performance scenes). The current native UI is explicitly a development skin, not the finished GUI.
5. Native preset, routing, stress, latency, CPU, mono, and real-device validation before any release.

## License
Original project materials published at the repository owner's direction; **no open-source license has been selected for this repository**. The official SDK is an external dependency, under its own license. Jerzy confirmed that the earlier projects are his own and authorized their reuse. External dependencies and third-party code remain subject to their own terms. No production binary is distributed in this milestone; test binaries are explicitly marked.
