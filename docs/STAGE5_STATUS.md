# Magnetic Tape Machine 0.5.0 — Tape response development test (2026-12-20)

## Owner report and verified cause
On the physical MPC One Gen 2 Jerzy reports no meaningful audible response from
Machine, Tape Formula, Tape Speed, Tape Bias, Tape Memory, Head Bump, Hiss,
Crosstalk, Wow and Flutter, and a weak Tape Comp range. He confirmed Tape On
and 100% Tape Mix were set correctly and Tape Drive produced audible saturation.
Therefore the default bypass is **not** the cause of the reported test.
Source inspection shows these parameters did reach the Tape DSP in 0.4.0.
The new controlled, matched stimulus tests reproduce the weak algorithm ranges
in the actual 0.4.0 adapter; the physical host's individual parameter updates
are not independently observable here.

## Implementation
- Eight new musical machine profiles and six tape formulas change sensitivity,
  nominal bandwidth, bias, compression and transport; speed affects HF,
  headroom, head-resonance frequency and transport. Not measured emulations.
- Stronger bipolar asymmetry; sample-rate-dependent magnetic relaxation
  with signal history feedback; program-dependent compression with threshold.
- Head bump is now a speed-dependent resonant band instead of a tiny shelf.
- Hiss has an audible, high-passed independent stereo noise path and a true
  zero setting; crosstalk is a smooth stereo blend (100% equals mono).
- Separate wow and flutter variable delay depths, without the previous double
  scaling. Delay storage preallocated (32 ms), modulation smoothed, zero
  motion at zero controls. This is a linear fractional-delay approximation.
- Tape power switch on TAPE in addition to ROUTING, actual parameter-linked
  status on all three Tape pages, Head Bump moved to T LEVEL. The sole extra
  explicit slot is intentional; all 136 parameter metadata, eight factory
  program settings and UID JMT1 are unchanged. Echo Init still has Tape Off.
- Removed misleading F1–F6 legends. The six groups are host tabs; the four
  physical Q-Link knobs are mapped via documented Q-Links.json banks.
  The SDK does not expose a documented arbitrary physical button remap API
  for effects; effects do not receive MIDI. No physical pad or F-key mapping
  claimed. The original layout of other modules remains intact.

## Objective comparison (actual adapter, 48 kHz, live parameter changes)
Signal-specific measurements, not calibrated evaluations of actual decks or
proof of physical MPC operation. Thresholds measured without other modules
or performance modulation, using generated tones; m_mix and t_mix 100%.
The previous source was compiled from Git revision 580ca98 (remote equivalent
2e1922b829420b3aabd8ad5a777b4ed0e51fb3b1).

| Measurement | 0.4.0 | 0.5.0 |
|---|---:|---:|
| Eight machines: minimum pairwise RMS difference | 0.485% | 6.670% |
| Six formulas: minimum pairwise RMS difference | 1.381% | 4.711% |
| All four speeds: minimum pairwise RMS difference | 0.793% | 11.349% |
| Speed 15 vs 3.75 ips HF difference at 7.3 kHz | 1.302 dB | 5.466 dB |
| Bias positive endpoint, second harmonic increase | 27.231 dB | 29.754 dB |
| Memory at 4.3 kHz, 0 to 100 attenuation | -0.137 dB | 5.426 dB |
| Compression, additional high vs low-level reduction | 6.659 dB | 12.759 dB |
| Head bump at 65 Hz | 0.391 dB | 6.000 dB |
| Hiss RMS, silence, 100% | -52.927 dBFS | -34.867 dBFS |
| Crosstalk 100%, hard-left test R/L | -13.171 dB | ~0 dB |
| Wow frequency std dev @ 440 Hz | 0.464 Hz | 3.656 Hz |
| Flutter frequency std dev @ 440 Hz | 0.845 Hz | 9.427 Hz |

Test: `tests/tape_response_tests.cpp`, includes actual adapter, direct plain
set/get; all machines/formulas/speeds pairwise (not merely adjacent),
0/100 control endpoints, independent motion, live on/off and settled exact
bypass. Three sample rates 44.1/48/96 kHz. The new thresholds are deliberately
more demanding than old nonzero-difference checks. Subjective listening,
actual host touch/Q-Link setParameter handling, clipping with high gain,
aliasing and CPU on physical MPC remain unresolved. Tape-on project
sounds deliberately change; parameter state remains compatible.

## Install / rollback
Build requires the official MPC SDK revision
0e1866d2bb7d7527b4a1bde532aa754516bd0544 via scripts/build-mpc.sh.
Use the full ARM package, not the native desktop library. Back up the entire
0.4.0 folder outside scan paths; install only one copy (same VST UID). Save
a project copy; old Tape-on projects will sound different with improved DSP.
Test Clean Studio Tape first in an isolated project; set TAPE On, Tape Mix
100%, master Mix 100%, other modules off. For isolated tests set all Tape
color/transport controls to 0 as appropriate. Hiss can be tested on silence;
Crosstalk on hard-panned material; wow/flutter at 0/100 on sustained notes;
Head Bump with low notes and Comp with wide-dynamic samples. Compare to
0.4.0 only after backing up project and folder. Confirm each actual response
and physical usability; not a production release.

## Sources
- SDK pinned UI reference: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/0e1866d2bb7d7527b4a1bde532aa754516bd0544/docs/ui-reference.md
- SDK FAQ: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/0e1866d2bb7d7527b4a1bde532aa754516bd0544/docs/faq-and-legal.md
- Official MPC One/One+ front-panel diagram in MPC Standalone OS 3.6 manual:
  https://cdn.inmusicbrands.com/Software/36/MPC%20Standalone%20OS%20-%20User%20Guide%20-%20v3.6.pdf#page=347
