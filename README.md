# Pocket Studio
Nintendo 3DS sequencer and groovebox

## Native Test 02 (experimental performance test)
Native Test 01 successfully ran on the original 3DS XL with sound and touchscreen controls, as reported by the owner. Stuttering occurred after several minutes. This revision targets that issue; hardware measurements are still required.

- Tap CFG (or SELECT) for performance settings. Default: 32 kHz PCM16, three 32 ms buffers, 30 Hz UI redraws. Input is still polled at VBlank.
- Rate: 16/24/32 kHz. Lower rates reduce synthesis work but also bandwidth and high-frequency quality. Rate and buffer changes stop playback. UI FPS 15/30/60 changes visual redraw frequency, not musical timing.
- MIX MAX is worst observed audio buffer generation/submission time (ms); DRAW MAX is worst render/present time (ms). QUEUE MIN is the fewest outstanding buffers observed; EMPTY is the number of service observations where none were queued/playing, not a precise DSP underrun count. Reset counters before each test; note values and audible drops. Queueing adds latency and playheads can lead the audio.
- CHECK, then PLAY: isolated accent, glide, chord and overlap test. DEMO restores the original demonstration sequence. A toggles transport; L/R select parts; START exits.
- SEQ edits polyphonic notes or drum triggers; XOX edits selected step notes and modifiers; TIM adjusts lengths and divisions. LAST retains notes outside loop; empty parts idle.
- All changes in this test are volatile. No project saving, actual sampler, recording, external MIDI, or private drum-pattern library.

Full backlog: [docs/ROADMAP.md](docs/ROADMAP.md).

## Build and installation
GitHub Actions runs portable C regression tests, devkitARM compilation, CIA packaging, structural checks and publishes experimental releases. The CIA shares the original homebrew title ID and increments its version. Keep Native Test 01's release for comparison; remove Test 02 before reinstalling the previous version if necessary. Neither test stores projects.
Hardware verification on both 3DS generations is required.

Source license not yet selected. Rasterized UI glyph attribution: FONT-LICENSE.txt.
