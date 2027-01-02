# Jerzy Bass 0.5.0

## 0.5.0 — Hybrid Virtual Bassist
- Six damped harmonic resonance modes excited by the actual sampled string signal, with position and pickup weighting, damping, pitch tracking and a bounded parallel mix. This is a reduced modal model, not a fully simulated physical bass.
- Four-string fret/position allocation, same-string retrigger damping, per-note round robin, soft overlap legato (sustain offset and fade), recorded key-release noises. No true recorded hammer-on/pull-off or pitched slap/pop yet.
- 319 individual recordings: previous 187 plus 78 Baby Blue picked notes (13 roots, two dynamics, three RR), 28 Dark Black ghost recordings and 26 Swagbass releases. All pinned and Git blob verified. Sample velocity gain is DSP; bank peak normalization is retained. The separate pickup/color model still does not select true multiple string/fret recordings.
- Parallel DI/amp/cab path, clean low-frequency split, time-constant compressor; all 86 parameter IDs and existing riff/song editor preserved. Slap/pop still hybrid approximations.
- `tests/modal_string.cpp` checks mode tuning and damping; `tests/hybrid_demo.cpp` renders matched riff comparisons.

## 0.4.0 — tile grid, arrangement and expanded sample bank
- F2 RIFF: 16 columns of eight selectable musical roles; manual pitch, velocity, gate, microtiming and articulation per step; clear/reset/copy/paste bar. Five independently editable section patterns, 1–16 bars each; persistent edits in state. Generated notes preserved unless overridden. Manual pitches remain absolute when the chord changes.
- F3 SONG: chord progression, style, section and variation; eight arrangement slots, each repeats the selected section and shares the global progression and bar length. Up to 128 bars. Preview/sync and exact MIDI export include manual edits and arrangement. F1 BASS stays unchanged.
- Bank expands to 187 records: 156 Swagbass finger notes (13 roots, 3 dynamic layers, 4 real round robins), 25 Yamaha and 6 noise recordings; improved velocity and brightness curves and natural sustain. Pick, slap/pop and fretless remain limited as described below.
- Improved generated phrasing with varied rhythm and muted ghost notes; standard MIDI exports pitches, velocity and timing, not internal articulation.
- Tests/grid_song.cpp validates edit state, copy/paste, reset, section independence and byte-exact SONG MIDI export. Hardware touchscreen and direct MIDI routing remain unverified/unsupported.

## Previous versions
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

## 0.3.0 — Bass Riff Generator
F1 BASS stays unchanged (original parameter IDs and indices, presets only affect instrument sound). F2 RIFF:
- 8 chord slots (choose -- for unused, major/minor/7/m7/maj7/dim/sus4 in 12 roots); one chord per 4/4 bar, used slots repeat over 1–16 bars.
- Intro / Verse / Chorus / Bridge / Outro control density, phrasing and accents; Rock, Funk, Blues, Pop, Metal, Reggae, Jazz rhythm templates with generative chord tones, passing notes, octave, swing, humanisation, dynamics, density and variation.
- 16 Q-Links on RIFF page: chord slots 1–8, section, style, bars, density, complexity, swing, humanize, register. Other knobs via touch: dynamics, passing, variation, riff articulation and fallback BPM.
- GENERATE toggles a trigger, advances the persistent Variation seed; changing settings immediately regenerates. 128 deterministic variations. No chord text keyboard: select chord names with the knobs. One chord per bar, 4/4.
- STOP / PREVIEW / SYNC. Preview runs locally using host tempo when valid, otherwise Local BPM. Sync requires host playing and valid PPQ; transport stop/seek handled. LOOP toggles one-shot vs repeat. Synth voices retain normal instrument playback. 
- EXPORT MIDI queues the exact current riff on a background worker; standard format-0 MIDI, 480 PPQ, tempo and 4/4 metadata, balanced note on/off events and end-of-track at pattern length. File created in installed plugin Content/ as Jerzy-Bass-Riff-<timestamp>.mid. Status Ready/Saving/Saved/Error. Export requires writable plugin location and audio callback running (preview or host). Import MIDI via MPC Browser/Load; physical MPC import and file permissions not yet tested. MPC SDK explicitly states host ignores plugin MIDI output. No automatic insertion into sequence, no track/clip routing claim. Articulation parameter stays per-instrument; MIDI file stores pitches, durations, velocity, not individual proprietary articulation metadata.
- Original DSP and sound bank unchanged. Generator runs in audio thread without allocation; disk writes only on worker. Tests in tests/riff_generator.cpp.
