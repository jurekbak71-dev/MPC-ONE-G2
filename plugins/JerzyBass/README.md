# Jerzy Bass 0.1.0 (development)
Original modal string bass instrument for MPC, not a sampled instrument and not a measured model of branded bass guitars.
- 8 voices, 24 damped string modes, velocity-dependent excitation, pickup position, string noise, five techniques, three model profiles, six factory programs.
- MIDI note on/off, pitch bend, sustain pedal, note glissando (optional overlap-only), all notes/sound off.
- Amp saturation, compressor, simple cabinet low-pass, bass/treble EQ, touch morph (brightness + amp drive).
- One screen: 16 Q-Link knobs, five technique radio pads and three model radio pads, four switches, morph strip and stereo output meter (mono duplicated). No input meter; instrument has zero inputs.
- Parameter 21/22 are non-automatable output telemetry. Hardware display refresh and actual physical pad behavior are unverified. Pad buttons use documented radio groups and change the same parameter as the corresponding knob. System MIDI Learn only.
- Model/technique, pluck, pickup, sustain and string noise are applied on subsequent note-on; others change the active sound. Slide is a retriggered note glide, not physical hammer-on/pull-off. No sample layer, measured cabinet impulse responses, string-by-string fret allocation or advanced articulation scripting yet.
- Two original riffs can be rendered by tests/riffs.cpp directly from this DSP.
- Reproduce with official SDK pinned to 0e1866d2bb7d7527b4a1bde532aa754516bd0544. GitHub Actions builds both ARM variants and validates manifests and skins. No physical MPC test claimed.
- To install only a successful target artifact: place its exact manufacturer/name folder as direct child of the drive root's `VST2 Plugins` folder, enable External Plugin Support on MPC OS 3.11. Never copy native test .so.
