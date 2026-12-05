# Pocket Studio
Nintendo 3DS sequencer and groovebox

## Native Test 04 (experimental spacing test)

- Slimmer 16 px part selectors, 14 px sequencer context row and separate 11 px step header; 126 px twelve-row grid. Drum step digits now follow the taller instrument strip; XOX selectors are taller. Draw and touch bands share coordinates. Existing native controls are retained.
- Browser v0.7.2 spacing is adapted to the native SEQ/XOX/KEYS/TIM/CFG subset; ROLL, SNAP, DRAW and other unported browser tools are not added by this release.

- CFG (or SELECT): five themes, Lite/Dark/Minimal/VintageWIN/Vintage909. Native 5x7 and 10x14 Pocket Pixel font, identical touch geometry across themes. Theme selection is session-only. Minimal is strictly grayscale.
- KEYS: scale/chord step entry using large pads; notes toggle at the displayed step. Live audition and recording are not yet implemented. SEQ/XOX/TIM retain the native editor; not all browser workshop screens are ported.
- Test 02 audio engine and performance controls remain unchanged.

### Performance test notes
Native Test 01 successfully ran on the original 3DS XL with sound and touchscreen controls, as reported by the owner. Stuttering occurred after several minutes. This revision targets that issue; hardware measurements are still required.

- Tap CFG (or SELECT) for performance settings. Default: 32 kHz PCM16, three 32 ms buffers, 30 Hz UI redraws. Input is still polled at VBlank.
- Rate: 16/24/32 kHz. Lower rates reduce synthesis work but also bandwidth and high-frequency quality. Rate and buffer changes stop playback. UI FPS 15/30/60 changes visual redraw frequency, not musical timing.
- MIX MAX is worst observed audio buffer generation/submission time (ms); DRAW MAX is worst render/present time (ms). QUEUE MIN is the fewest outstanding buffers observed; EMPTY is the number of service observations where none were queued/playing, not a precise DSP underrun count. Reset counters before each test; note values and audible drops. Queueing adds latency and playheads can lead the audio.
- CHECK, then PLAY: isolated accent, glide, chord and overlap test. DEMO restores the original demonstration sequence. A toggles transport; L/R select parts; START exits.
- SEQ edits polyphonic notes or drum triggers; XOX edits selected step notes and modifiers; TIM adjusts lengths and divisions. LAST retains notes outside loop; empty parts idle.
- All changes in this test are volatile. No project saving, actual sampler, recording, external MIDI, or private drum-pattern library.

Full backlog: [docs/ROADMAP.md](docs/ROADMAP.md).

## Build and installation
GitHub Actions runs portable C regression tests, devkitARM compilation, CIA packaging, structural checks and publishes experimental releases. The CIA shares the original homebrew title ID and increments its version. Keep Native Tests 01–03 for comparison; remove Test 04 before reinstalling an older version if necessary. No test stores projects.
Hardware verification on both 3DS generations is required.

Source license not yet selected. Rasterized UI glyph attribution: FONT-LICENSE.txt.
