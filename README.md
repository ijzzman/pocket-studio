# Pocket Studio
Nintendo 3DS sequencer and groovebox

## Native Test 01 (experimental)
A small hardware feasibility build, not the complete browser prototype.
Eight independently looping tracks, a polyphonic grid, XOX entry, accent, velocity, pitch slide, basic tones, percussion and per-part timing. Empty tracks remain idle. No samples, recording, external MIDI, project persistence or private drum-pattern library in this test.

- Tap CHECK, then PLAY for the 16-step isolated sound check.
- DEMO restores the original demonstration sequence.
- A toggles transport; L/R select parts; START exits.
- SEQ edits polyphonic notes or drum triggers; XOX edits selected step notes and modifiers; TIMING adjusts lengths and divisions.
- If the top screen reports NO DSP AUDIO, check the console's DSP setup. Hardware compatibility remains unverified.

## Build
Install devkitPro's 3DS development tools and run make.
GitHub Actions will be configured for CIA packaging. An actual successful build and hardware test are required before considering the app usable.

Source license not yet selected. Rasterized UI glyph attribution: FONT-LICENSE.txt.
