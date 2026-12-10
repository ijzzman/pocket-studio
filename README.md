# Pocket Studio — native randomisation Test 06

MIDI-first sequencer, not a sampler or audio workstation. This test extends the existing Test 05 editor and unchanged monitoring synth with configurable note generation, mutation and real-time variation.

## Test 06 quick use
- Select a melodic part (e.g. BASS). Start PLAY, then tap R1. Tap parameter tiles to cycle choices. GENERATE replaces unlocked note onsets within the current bar and active LAST; MUTATE changes a percentage of existing onset steps, retaining rhythm and number of notes at each onset. Both are one undo transaction, keep playback running and retain notes outside the scope. ROLL SEL before R1 protects selected onset steps including their shared modifiers when LOCK is on.
- Root/scale (chromatic, major, minor, Dorian, Mixolydian, minor pentatonic, harmonic minor), lower octave, 1–3 octave range, density, beat/offbeat weighting, mono/duo/triad, length/velocity range, accent/slide probability, octave jump and mutation strength. Chord generation uses scale-degree thirds where space permits. Duration is capped at end of edited active bar. Slide is a requested step flag, not a guarantee of glide across rests. Higher pitches may be outside the one-octave editor view; use O-/O+.
- LIVE cycles OFF/25/50/75/100% per melodic track. It varies upcoming single-note pitches in scale and velocity, shifts chords only by whole octaves within range, and respects locks captured when settings change. It keeps stored notes, rhythm, gate, accent/slide and phase intact. Existing audio buffers add latency; no physical MIDI transport yet. Close the panel, keep playing and return to it to disable. Settings are session-only. DEMO/CHECK reset live effects. LIVE is not yet a general reorderable MIDI FX rack. GENERATE/MUTATE commit directly; undo instead of a separate audition/commit dialog.
- Drum R1 and R2 quick velocity remain unchanged. Preserve all earlier releases; original hardware retest pending. No new sample engine, audio FX, project saving or full MIDI scheduler. Queued CSND probe remains separate and is not included in this CIA.

## Earlier Test 05 documentation
# Pocket Studio
Nintendo 3DS sequencer and groovebox

## Native Test 05 (experimental editing test)

- ROLL: tap zoom for 1/2/4 bars; DRAW tap toggles notes, drag empty area horizontally to create a duration, drag existing notes to move. SEL tap or marquee selects notes; LEN drag resizes a note. Integer-step snap only. Selection-scoped CLR/CP and shift/transpose. Notes share data with SEQ and XOX.
- Toolbar: play/stop, undo, redo, CLR, R1, R2, CP, PS, ... tools. Undo/redo stores up to eight edits. CP copies selected notes or bar; PS merges melodic notes into the destination bar and copies step settings; drum paste replaces only the selected instrument or global accent lane. Repeated paste is in tools. Shift/transpose modifies notes, not independent step modifiers. CHECK/DEMO moved to tools. No record button until real recording is implemented.
- Still uses the Test 02 audio engine. Native gestures commit on release; no continuous mutation during drag.

- Slimmer 16 px part selectors, 14 px sequencer context row and separate 11 px step header; 126 px twelve-row grid. Drum step digits now follow the taller instrument strip; XOX selectors are taller. Draw and touch bands share coordinates. Existing native controls are retained.
- Browser v0.7.2 spacing adapted to native SEQ/XOX/ROLL/KEYS/TIM/CFG. Free snap, live keyboard, XY, FX and other browser tools remain unported.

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
GitHub Actions runs portable C regression tests, devkitARM compilation, CIA packaging, structural checks and publishes experimental releases. The CIA shares the original homebrew title ID and increments its version. Keep Native Tests 01–04 for comparison; remove Test 05 before reinstalling an older version if necessary. No test stores projects.
Hardware verification on both 3DS generations is required.

Source license not yet selected. Rasterized UI glyph attribution: FONT-LICENSE.txt.

## Matching browser preview
Each release includes a self-contained native-pixel HTML preview. See [tools/preview](tools/preview/README.md). It shares the same C renderer and editing/sequence engine, validates host/WASM pixels, and has an optional approximate Dark LCD look; no hardware performance claims follow from browser tests.
