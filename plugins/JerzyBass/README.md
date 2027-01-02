# Jerzy Bass 0.2.0
Multisampled bass instrument for MPC. The modal oscillator engine of 0.1.0 is replaced by a 58-record sample bank.
- 25 Yamaha RBX finger/pick notes (FreePats YR); 27 Karoryfer Swagbass finger notes across 3 actual velocity layers and 2 round-robin repetitions on two roots; 6 real recorded string/muted percussion sounds. Both collections CC0, exact sources and credits in Content/Sample-Licenses.txt.
- 8 voices, cubic interpolation, pitch correction measured from samples, velocity-dependent amplitude and spectrum, sample articulation and natural envelope; no oscillator or synthetic noise in normal playback.
- Finger models P-style/Fretless use Swagbass; J-style uses Yamaha finger samples. Model names are tonal profiles, not authentic measurements of those named instruments. Pick has one actual recording per root, not true velocity layers. Slap/Pop use real picked bass + real muted slap percussion, not fully recorded pitched slap/pop. Mute uses finger sample damping and palm noise.
- Reduced default compression and amp drive; same 23 parameters, 6 programs, unchanged single-screen interface.
- MIDI note on/off, pitch bend, sustain pedal, note glissando (optional overlap-only), all notes/sound off; morph, amp, EQ, cabinet low-pass.
- Bank loads only in prepare; no file I/O or allocation in audio callback. Missing or corrupt bank gives silence and a diagnostic instead of synthetic fallback.
- Reproduce bank with make_bank.py (Python, numpy, ffmpeg), exact pinned sources in workflow. Official SDK pinned to 0e1866d2bb7d7527b4a1bde532aa754516bd0544.
- tests/audition.cpp and tests/performance.cpp validate audio and MIDI; tests/riffs.cpp renders original rock, funk, finger and velocity demonstrations.
- Actual hardware and subjective realism not verified. Pitched slap/pop and more velocity/round-robin samples for all articulations remain future work.
- Install only a successful target artifact: place its exact manufacturer/name folder as direct child of the drive root's VST2 Plugins folder; enable External Plugin Support on MPC OS 3.11.
