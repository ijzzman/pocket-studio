# Pocket Studio — development roadmap

Last updated: after Native Test 01 ran with working sound and touchscreen controls on the original 3DS XL, as reported by the owner. Audio stuttering was observed after several minutes. New 3DS XL testing is still needed. This is a living backlog, not a release schedule.

## Product rules
- Native 3DS sequencer/groovebox; MIDI-first, offline-first, with local preview tones.
- Original and New 3DS XL support, with optional enhancements on the New model after profiling. Baseline 400 x 240 top (2D), 320 x 240 touch; no extra resolution on New 3DS XL.
- Electribe EMX-1/ESX-1 and TR-style immediate step editing, extended to polyphony. Korg DS-10-inspired XY playing. Original visual design.
- Fixed part lane and navigation. SEQ is home. Every sound/track selection and common edit is stylus-accessible. Hardware buttons are shortcuts, never the only way to edit.
- Default eight parts: DRUMS, BASS, CHORDS, LEAD, PAD, ARP, SAMPLE 1, SAMPLE 2. Renameable; all MIDI by default, switchable sound source without losing notes. Part count is provisional.
- No Wi-Fi for hardware MIDI. FBI QR installation for releases is fine. No firmware changes or system-file modification.
- Preserve upstream licenses/attribution. Existing engine reuse remains an option; Native Test 01 is an original minimal C oscillator test, not a DESCRY fork.
- Private book-derived rhythm grids are not part of this public repository.

## Status key
[X] baseline implemented (hardware confirmation only where explicitly reported).
[~] partial, prototype only, or needs verification.
[ ] outstanding.

## P0 — reliability and native foundations
- [X] GitHub source, native ARM compilation, CIA packaging, release and FBI QR workflow.
- [X] Native launch, touchscreen control, audible output on original 3DS XL (owner report).
- [ ] Verify on New 3DS XL, compare against original at identical pattern/load.
- [ ] Eliminate stuttering and measure audio buffer starvation, synthesis time, graphics time and queue depth; stress-test sustained dense patterns and edits.
- [ ] Audio-first scheduling; optimize per-cell note scans and full redraws; avoid file I/O, allocation and slow UI work in audio path. Consider separate prioritized audio worker with safe edit queue if simpler fixes insufficient.
- [ ] Settings: sample rate/quality, buffer latency, graphics update rate, master level and diagnostic counters; defaults for both models; persist settings later.
- [ ] Verify exact native framebuffers, fonts and pixel hit targets in future browser prototypes. Keep integer geometry and 1x/2x nearest-neighbor views.
- [ ] Check pause/resume, HOME, sleep/wake, audio restart, safe exit and stuck notes.
- [ ] Voice limits/stealing and maximum pattern load; profile rather than assume.
- [ ] Keep old working CIA available and distinguish regression-tested from hardware-tested builds.

## Performance policy — two hardware profiles, one instrument
Agreed direction: original 3DS XL is the minimum target. Optimize for continuous playback before sound fidelity, and use the New 3DS XL for additional audio headroom. The older model should remain a complete MIDI sequencer with basic portable sound monitoring, not a feature-stripped sequencer. Lo-fi sound is an acceptable creative choice, but glitches are not.
- Share project format, sequence engine, editing UI and MIDI behavior across both models. Hardware-specific quality settings must not change stored notes, timing, automation, MIDI export or intended external MIDI events. Wired MIDI output is still a feasibility task, not a working feature.
- Provisional Classic profile: 16 kHz PCM16 preview, three 48 ms buffers, 15 FPS redraw; compare with 24/32 kHz and shorter buffers when stable. Provisional Enhanced profile: 32 kHz PCM16 preview, 30 FPS or higher and shorter buffers if measurements permit; use extra CPU capacity only after testing.
- Keep sample rate, UI refresh rate, buffer latency, preview voice budget and optional DSP quality independently configurable. Add silent local-preview mode while retaining musical timing and MIDI processing. Local voice stealing or disabled audio effects must not delete sequence data or suppress external MIDI notes.
- Favor rate-independent sequencer timing, bounded work, cached graphics and measured audio deadlines. Investigate prioritized audio processing with safe control/event handoff if buffer servicing still competes with the UI. Do not equate larger buffers or lower sample rate with a fix: latency, underruns, CPU spikes and musical correctness must be measured.
- Benchmark on original 3DS XL at every major feature milestone, with dense chords, drum activity, many active parts and editing during playback. Add equivalent New 3DS XL tests. Log processing times, observed queue starvation, active voices, and input-to-audio latency; target clean sustained playback and responsive editing before adding more costly synthesis/effects.
- Settings profiles are starting experiments, not guaranteed performance results. Keep exact hardware behavior and limits explicit; gracefully bypass optional unsupported sound processing instead of silently degrading sequence behavior.

## P1 — sequencer and layout
- [X] Eight horizontal part selectors; native drum lane order BD SD LT MT HT RS CPS CB CY CH OH AC. Preserve abbreviations; AC is not a MIDI note.
- [X] Native one-bar 12-pitch x 16-step note grid, XOX selected-step note toggles, separate drum triggers. Browser four-bar roll exists.
- [X] Polyphonic event model, simultaneous notes and overlaps, integer-step note length; simple tone and basic drum playback; slide into a single sustained preceding voice; per-step accent and velocity 20/60/100/120. Verify all behaviours by ear on both consoles.
- [X] Independent LAST 1–64 for every part; correct loop outline vs edit bar vs playhead; notes outside loop retained; empty parts idle. Native timing panel has division, FWD/REV/PING/RAND and swing.
- [~] CLEAR, RND1 rhythm/notes, RND2 velocity/variation; define precise scope and algorithms later. Native undo is one-state swap, not full undo/redo history.
- [ ] Permanent top tools and lower navigation, compact bitmap icons and short labels, consistent spacing/hitboxes; no changing meaning/position across screens. SEQ return, back/close in same location; consistent horizontal part strip. Context panels over editor, avoid menu maze.
- [ ] True four-bar piano roll with 4/2/1-bar zoom; chromatic 12 visible rows plus octave scroll; shared notes with XOX/poly. Tap empty to add, tap existing to remove, hold/drag pitch/time, resize tail, stylus marquee, group move, audition. Distinguish tap from drag, no accidental delete.
- [ ] XOX 16-step strip above selected-step chord/note editor on same screen; independent trigger, accent checkbox, slide and directly below accent four-detent velocity sliders; individual note velocity overrides.
- [ ] Drum editor: 16 prominent buttons, groups of four, horizontal sound selectors; per-hit velocity/accent vs global AC, drum-specific roll/ratchet, flam, choke, microshift, probability. Optional matrix/grid view. Kit editing and performance/mutes.
- [ ] Copy/paste merge/replace, duplicate selection/bar/part, repeat last paste, repeat xN, copy across parts/patterns, insert/delete bars, rotate, reverse, transpose, stretch/compress timing, clear scoped selection. Undo/redo transactions for gestures and takes.
- [ ] Variable pattern lengths and meter, straight 16- and triplet 12-step grids; independent per-part speed/division, swing/groove, last step, direction, timing offsets; snap/free, microtiming, shift notes/steps, quantize during/after recording; probability, conditions, ratchets, gate, legato/ties and overlapping notes.
- [ ] MIDI note-off bookkeeping; separate local mono glide, ties, external MIDI pitch bend/legato; prevent stuck notes on stop, mute, edits, pattern transitions or disconnect.
- [ ] Parameter locks and automation (including Electribe-style motion sequencing); temporary variation/fill, pattern freeze, ghost notes, scale highlighting, capture performance, scenes and performance FX are optional proposed enhancements.

## P2 — playing, recording and generative tools
- [ ] Stylus keyboard with root/modes/scales and chromatic option, chord toggles: single notes, octaves, intervals, triads, seventh/suspended/extended chords, inversions/voice leading; bypass single-touch limitation.
- [ ] DS-10-style XY repeat with rate on one axis, velocity/assignable parameter on other; latch/gate, beat divisions/free, real-time note repeat and overdub; record notes and optionally gestures.
- [ ] Live recording, overdub and step recording, metronome/count-in, quantize after recording, undo take.
- [ ] RND1/RND2 configurable per context; density, scale, root, range, interval weights, chord tones, rhythm density, syncopation, repetition, voice leading, velocity, gate, seed, preview/commit/cancel; randomize existing vs generate, live vs baked.
- [ ] Per-MIDI-track ordered effect rack, choose effect by name, bypass, reorder, effect-specific controls, automation and saved presets. Arp (up/down/up-down/as-played, weighted/random, octave/rate/gate, chord/scale-degree aware), chord generator, scale quantizer, transpose, strum, note repeat, ratchet, MIDI delay/echo, velocity processing, probability, timing humanize, CC LFO/remap.
- [ ] Live effects can be temporary or recorded/baked; raw vs processed note output and deterministic seed; bounded processing and no stuck notes.

## P3 — projects, drum library and interoperability
- [ ] Save/load named projects and patterns, SD data directory, autosave/backup/recovery, versioned data format, settings persistence. No existing music overwritten.
- [ ] Pattern/clip arrangement, bar-quantized launch, chaining, song mode, breaks and fill return, duplicate/reorder, scenes and mute/solo.
- [ ] Drum pattern browser searchable by style, rhythm/break, meter and length. Import owner's private rhythm library from supplied pages only, verify each against originals, support 16- and 12-step patterns and chaining; do not publicly distribute the book-derived collection.
- [ ] Standard MIDI file import/export; Type 1 conductor tempo/meter, stable track names, channels, note timing/length/velocity and supported CC. Single part, pattern, whole song; raw vs baked MIDI FX; combined drum channel 10 or separate named drum lanes; configurable note mapping.
- [ ] Matching DAW track/kit templates with BD, SD, LT, MT, HT, RS, CPS, CB, CY, CH, OH. Exact DAW and instrument mapping still to choose. WAV mix and stems later.

## P4 — instruments and audio
- [~] Simple built-in tone/drum preview in native test. Keep sound controls simple while validating sequencer; not a true GM bank, sampler or external MIDI output.
- [ ] MIDI mode with local preview presets and optional external output; MIDI channel/bank/program, CC mapping, local monitor and panic.
- [ ] Synth mode: basic presets, oscillator/envelope/filter/level controls and basic FX. Evaluate DESCRY or another licensed, proven low-cost engine on actual hardware; do not assume New-only code runs on old 3DS. Evaluate lightweight sound bank and license.
- [ ] Sampler mode: SD WAV import, mic recording, resample, waveform zoom, start/end trim, loop/one-shot, reverse, slicing/chopping, tune, envelope, normalization/fades, gain, filter, choke and kit mapping; MP3 later if performance allows.
- [ ] Mixer volume/pan/mute/solo, master, meters; filter/drive/distortion/bitcrush/EQ, delay/reverb/chorus and sends, per-sound/part FX assignments and preset recall; profile before adding heavy DSP.

## Parallel research — wired MIDI
- [ ] Physical cable to external synth is a requirement. No Wi-Fi MIDI substitution.
- [ ] Verify a powered audio-data decoder to standard DIN/TRS MIDI OUT (or appropriate USB MIDI role), bandwidth, clock jitter, latency, buffer timing and electrical compatibility. A passive 3.5 mm TRS-to-MIDI cable cannot convert headphone audio to MIDI.
- [ ] Test one-way notes, note-off, CC, transport and clock first; panic/timeout and dense chord/ratchet tests. Stereo vs one-channel audio/data tradeoff; inbound MIDI needs separate verified path. No hardware purchases/modification until feasible.
- [ ] Hardware-specific mapping and preset editors once instruments and protocols are chosen.

## UI pixel budget and next design rules
Bottom display 320 x 240, top 400 x 240. A practical starting partition: x=4..315 (312 px usable); y=4..23 global tools, 28..47 parts, 50..67 bar/length/pitch controls, 70..198 editing, 200..215 contextual controls, 218..235 navigation. One bar at a time: 16 columns x 18 px pitch, 12 rows x 10 px pitch; 2 px beat grouping/separators as space allows. Twelve instrument selectors in one row. Bitmap font at 1 pixel per source pixel; 5–6 px character advance, no high-DPI vector text pretending to be native. Use icons only when meaningful (play/stop, record, undo/redo, settings); keep LAST, R1/R2 and SEQ discoverable with clear upper-screen legend. Test hit targets on stylus, not mouse alone. Avoid 64-step editing at 4 px/step as default; upper overview can show all bars. These measurements are starting proposals, subject to physical testing.

## Development order
1. Performance test and true-pixel UI workshop.
2. Finish core editing and timing; native/browser parity, project saving.
3. Recording/keys/XY and MIDI export.
4. Generative/MIDI FX, arrangements and private pattern library.
5. Mixer, synth/sampler and effects as measured headroom permits.
6. Wired MIDI feasibility in parallel; actual hardware integration only once validated.

Acceptance: test original 3DS XL and New 3DS XL; several minutes of uninterrupted demo and a dense stress pattern, no audible drops, usable input, correct musical timing, zero observed empty-buffer events under normal load, and ability to recover/reinstall a previous release. Results are hardware-dependent; do not mark features complete merely because UI is visible.

## Test 05 restoration checkpoint
- Native candidate restores ROLL 1/2/4 bars, continuous note spans, draw/move/resize gestures, rectangle selection, selected/bar clipboard, lane-specific drum/AC copy-paste, repeated paste, duplicate, shift/transpose, and bounded undo/redo. Verify by stylus and by ear; all feature claims remain subject to actual build and hardware tests. Integer step snap, per-step modifiers, no group drag yet. Next restore live audition/recording, XY repeat, per-hit drum metadata, project saving, MIDI FX and MIDI export. Do not equate older HTML controls with working native implementations.
- Test 04 hardware photo confirmed useful native button readability and physical appearance differences. New reference workflow uses the exact native renderer compiled to WASM, with optional photo-derived Dark appearance and raw pixel checks. Preserve native audio performance baseline.

## Wired output research — no custom electronics (2026-12-06)
- Owner requires a cable-based solution with no homemade external devices. Use existing commercially available equipment if necessary, but verify compatibility before buying. No Wi-Fi MIDI substitution. Previous DIY adapter ideas are superseded, not implementation tasks.
- Korg SYRO SDK (https://github.com/korginc/volcasample, BSD-3-Clause): confirmed encoder supports sample data, sample deletion and stored 16-step/10-part patterns for original Volca Sample (firmware >=1.2). Not a documented live MIDI receiver. Pattern size 0xA40 bytes; 11 blocks of 256 bytes; 138448 stereo frames, about 3.14 seconds at 44100 Hz including gaps. Source paths syro/korg_syro_volcasample.c/.h, syro/korg_syro_func.h, pattern/volcasample_pattern.h, example/korg_syro_volcasample_example.c. 8 samples/cycle, 3 bits/channel, theoretical raw stereo rate 33075 bit/s, not sustained payload rate. Keep both channels; do not mix with music. Accent is explicitly unsupported in the original pattern struct; map only supported parameters. Four-bar export would require separate patterns; cannot preserve arbitrary polyphony or polymeter. Sample2 sample reception is documented; original pattern compatibility unverified.
- 3DS DSP output is approximately 32728 Hz (https://www.3dbrew.org/wiki/Hardware); SYRO SDK example uses 44100 Hz WAV. Generate original data stream, preserve symbol timing via appropriate resampling, check actual headphone signal on both models. Do not equate playback of WAV with successful transfer. Start with one owner-selected disposable slot and backup; no erase-all tests. Do not listen to data waveforms on headphones or play at high volume through speakers.
- Two distinct goals: (A) optional direct Volca-compatible pattern/sample export, with no adapter, after actual receiving-hardware test; (B) live standards-compliant MIDI notes/CC/clock to general synths. No confirmed off-the-shelf SYRO-to-MIDI decoder found. A new arbitrary data protocol alone cannot solve the receiver problem.
- Commercial candidate Expert Sleepers USAMO (https://www.expert-sleepers.co.uk/usamo.html, https://www.expert-sleepers.co.uk/usamocompatibility.html) decodes its own audio encoding to DIN MIDI. Documented compatibility table starts at 44.1 kHz; 3DS output and encoder implementation not verified. Ask manufacturer about 32.7 kHz operation and encoder specifications/permission before purchase. Alternative validation with existing Windows audio input and existing MIDI interface/software receiver (wired, computer required) is useful only as a development test or optional studio workflow. No hardware purchases authorized by this research.
- Optional direct analog sync remains independent of SYRO/MIDI; confirm receiver threshold and pulse timing. Preserve separate modes and musical timing regardless of preview sound quality.

## Wired MIDI acceptance criteria — clarified by owner (2026-12-06)
- The goal is continuous real-time MIDI OUT from Pocket Studio to multiple daisy-chained hardware synthesizers, not transfers of saved patterns or samples. SYRO/Volca export is explicitly out of scope; analog sync alone does not satisfy the requirement.
- One cable from the 3DS (headphone output if feasible), at most a suitable commercially manufactured converter if required, then standard wired MIDI IN/THRU. No DIY electronics, Wi-Fi, or required computer in the finished setup. Each Pocket Studio part can select any MIDI channel 1–16; eight sequence parts currently. A powered commercial THRU splitter is an optional alternative for synths without THRU.
- Required live messages: note on/off with polyphony and velocity/accent, MIDI clock (24 PPQN), start/stop/continue, CC, pitch bend, program change; dependable panic/all-notes-off and bounded event queues. Portamento is receiver-dependent. Measure throughput, timing jitter, latency and errors with simultaneous notes, note-offs and controller bursts. Do not lose or indefinitely delay note-offs under load; musical timing must be independent of internal preview sound quality.
- USAMO remains a candidate, not an approved purchase or a verified solution. Manufacturer confirms analogue audio input and standard DIN MIDI output, but requires its plug-in encoder; published compatibility table starts at 44.1 kHz. Confirm encoder access/implementation and ~32.7 kHz 3DS output compatibility, and verify on both consoles before committing. No confirmed compatible off-the-shelf converter yet.

## Wired MIDI feasibility update — second audio path and commercial programmable fallback (2026-12-06)
- Correct earlier assumption: NDSP is fixed at 32,728.498 Hz (libctru ndsp.h and os.h); 3dbrew I2S_Registers documents the separate CSND I2S2 normally configured to 47,605.088 Hz (0xE000), on original 3DS as well. libctru CSND API offers csndInit/csndPlaySound, PCM16, programmable source sample rate and selectable interpolation. Sources: https://www.3dbrew.org/wiki/I2S_Registers ; https://github.com/profi200/libn3ds/blob/master/include/arm11/drivers/i2s.h ; https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/csnd.h ; https://github.com/devkitPro/libctru/blob/master/libctru/source/services/csnd.c . Current CIA RSF declares csnd dependency but not csnd:SND access; add only for an isolated diagnostic build, verify init and physical output on both consoles. Do not change codec registers or the working native synth engine. Setting a source rate to 48 kHz is not proof of actual headphone bandwidth. No physical capture performed yet.
- At 31,250 serial bits/s, NDSP provides 1.047 samples/bit and CSND 1.523; 48 kHz provides 1.536. These are arithmetic comparisons only, not a model of USAMO's encoding or guaranteed decoding. 47.605 kHz is 0.823% below 48 kHz; actual DAC filtering, resampling, amplitude and edge timing matter. Generate at the measured native clock rather than assuming exact 48 kHz.
- USAMO manufacturer manual and compatibility list confirm analogue input, DIN MIDI output, test loopback, level/polarity sensitivity. Published tested rates start at 44.1 kHz. Plug-in manual describes Level/Space/Balance for compatibility, but no waveform/framing/encoder spec located. https://www.expert-sleepers.co.uk/usamo.html ; https://www.expert-sleepers.co.uk/usamousermanual.html ; https://www.expert-sleepers.co.uk/usamocompatibility.html ; https://manualzilla.com/doc/5868669/expert-sleepers-usamo-plug . Public source search did not establish an independent compatible encoder. Obtain vendor technical details or authorized black-box waveform captures from official plug-in, then validate real hardware MIDI loopback; no support reply or physical test yet. Do not buy based on rate proximity alone.
- Independently documented 2012 Mutable Instruments Tight used 16-QAM audio to DIN MIDI with predictable latency, but product cancelled; not a purchasable solution. https://pichenettes.github.io/mutable-instruments-documentation/trivia_and_history/cancelled_projects/ . Not the USAMO protocol.
- Commercial programmable fallback (no electronics assembly): MOD Dwarf has audio inputs, TRS-A MIDI OUT and officially supports custom LV2 plugins processing audio and MIDI; Organelle S2 has 44.1 kHz stereo input, TRS-A MIDI OUT, official Pure Data/custom externals support. Could deploy our own software decoder on a finished device and avoid proprietary USAMO dependency; neither decoder developed nor tested, not a purchase recommendation. https://wiki.mod.audio/wiki/MOD_Dwarf_Technical_Specs ; https://mod.audio/developers/ ; https://wiki.mod.audio/wiki/Understanding_LV2 ; https://docs.critterandguitari.com/Organelle/organelle_programming/ ; https://docs.critterandguitari.com/Organelle/og_sms2/ . Prefer inexpensive USAMO route if verified; programmable fallback only if owner accepts cost and software installation. No DIY, pattern transfer, Wi-Fi or computer during performance.
- Test gate: isolate CSND/NDSP PCM playback in separate CIA and record via existing line input, measure output frequency and waveform. For actual USAMO use known official plug-in audio as control, compare at each source/physical rate, then verify every transmitted MIDI byte at DIN output with a MIDI monitor, dense chords across channels, clock, note-offs, CC, sustained run and disconnect recovery (cannot promise USAMO itself has watchdog). Target zero corrupted/lost messages in long tests; quantify latency/jitter separately. Single DIN MIDI link capacity 3125 bytes/s with 8N1 framing; serialize messages and protect note-offs/clock. No release or purchase implied by this research.

## Existing projects and queued diagnostic
- [MIDI Link Probe](../tools/midi-link-test/README.md): isolated diagnostic source, portable reference checks and build instructions staged for next native release. Ship as a separate CIA/QR only after ARM compilation and packaging checks, with distinct title ID and csnd:SND permission. No changes to the current sequencer or its audio path.
- GitHub audit: amodem's MIT-licensed 32 kHz OFDM modes (32 kbit/s 16-QAM; up to 80 kbit/s in high SNR conditions) are concrete evidence that a 32 kHz sound path can carry substantial data. Its file-transfer framing must not be used unchanged for low-latency music; needs compatible commercial receiver software. Quiet C cable modem is secondary. SoftModem (1225 bit/s) and ggwave (8–16 bytes/s) are too slow for dense live MIDI. NoiseCommander3DSMidi is Wi-Fi, historic DS wired solutions depend on cartridge hardware, and Bard Beats exports MIDI files. No verified USAMO encoder or off-the-shelf 3DS headphone MIDI decoder found. Detailed source links and measurement protocol in the probe README.
