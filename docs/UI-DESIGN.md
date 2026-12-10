# Pocket Studio UI rules — draft v0.7.2

Browser design workshop only. Native implementation and stylus usability still need testing. Theme switching is a presentation change: no effect on sequence data, timing, audio or control locations.

## Pixel geometry
- Top screen: 400 × 240 pixels in 2D; bottom touchscreen: 320 × 240. Same on both XL models.
- Author at native backing resolution; use integer-positioned bitmap glyphs. Browser comparison at 1× or nearest-neighbor 2×; never use high-resolution fonts to simulate extra 3DS detail.
- Keep permanent global toolbar (top), eight-part strip, and navigation (bottom). Use SEQ as home. Keep LAST in the same position in sequencer views.
- Aim for 4 px outer margin, 2–3 px gaps, flat rectangular faces with no gratuitous borders or shadows.
- Baseline target: 20–24 px tall main buttons; 20 px navigation; 24–40 px wide compact action targets. Tiny labels must not imply tiny touch targets.
- Dense grid exception: ~16–18 px step-column pitch and ~10–11 px note-row pitch; test with an actual stylus.
- Keyboard pads should fill the remaining area. v0.7 uses ~50 × 64 px pads (6 columns, 2 rows).
- Measure actual bounds, not scaled screenshots. Use space for important controls before adding more tools.

### Sequencer spacing refinement (v0.7.2)
Shared physical touchscreen rows, in half-open pixel coordinates:
- Global transport: y=4–25 (21 px).
- Part selector strip: y=28–44 (16 px, down from 21 px); retain 37 px width and all eight selectors.
- Sequencer context buttons: y=47–61 (14 px); retain bar, editor mode, octave, SNAP and LAST controls.
- POLY/ROLL step-number strip: y=64–75 (11 px), separate from context controls. Use the existing 5×7 glyphs; at one-bar zoom show 1–16, at two-/four-bar zoom mark 1/5/9/13 in each bar.
- Note grid: approximately y=76–202 (126 px); retain the twelve rows. Note modifiers below it, navigation at y=216–236.
- XOX reuses recovered space for taller numbered triggers; drum editor reuses it for taller sound selectors. No control removals.
- Keep a minimum 2 px clearance between text and adjacent unrelated rows. Measure actual rendered pixel bounds, not pre-transform coordinates.
- Browser checks passed on all five themes for part/context/header geometry, step selection, LAST, XOX, ROLL zooms and drum trigger interaction. Native Test 04 adapts the same part/context/header/grid bands to its currently implemented native editor subset, with drum instrument strip y=64–87, drum step header y=90–101 and note modifiers y=204–216. Physical stylus validation remains pending.

## Typography
Pocket Pixel: original fixed 5 × 7 bitmap glyph design, 6 px advance (7 px visible height). Two sizes only:
- Small: 5 × 7, for navigation, step numbers, labels and compact controls.
- Large: 10 × 14, 12 px advance, for note pads, BPM and key transport symbols.
No third micro-font, fractional glyph scaling, or squeezing/stretching to fit. Prefer shortening the label or widening its control. Use upper-case for UI words; preserve lowercase b in flat note names. Keep the labels of notes visually distinct, including accidentals and octave numbers. Use clear, standardized symbols, not mystery abbreviations. Provide longer names in off-screen/browser help and in context help when needed.

## Information hierarchy
- Upper screen: overview, tempo, selected part and play state. Bar boundaries already communicate the bars. Remove repeated BAR 1–4 labels; show edited bar with a thin strip and retain one status readout. A loop outline still marks actual LAST; the moving head is distinct.
- Lower screen: controls and editable musical data. Remove obvious instructions such as "One stylus press can trigger a chord." Keep essential status, warnings, and current values. Move educational explanations to optional help outside the editor.
- Avoid duplicate navigation and record controls inside individual pages. The keyboard uses one compact root/octave/scale/chord/step row and the global record button.
- Use step bars for dense velocity levels, not three digits in 16 px cells. Keep exact selected velocity visible nearby.
- Avoid destructive or unrelated actions on unused space unless there is a musical reason. User testing determines whether reclaimed space should become larger pads or more controls.

## Themes
Five themes share the same control geometry and musical semantics. No theme-specific navigation, extra screen areas or costly effects.
- Lite: bright neutral background, high contrast, stronger chromatic part colors, dark accent text for daylight.
- Dark: dark blue-gray surface, soft note colors, bright readable text; subdued inactive controls.
- Minimal: strictly neutral grayscale. Every element (notes, parts, recording, accent, slide, playheads, controls, shell and workshop chrome) uses equal R, G and B channels. Distinguish state by brightness, outlines, position and symbols rather than hue. No colored highlights or exceptions.
- VintageWIN: Windows 95/98-inspired silver-gray control surfaces, navy title/selection areas, teal accents and simple one-pixel raised/inset button edges. The bevel stays inside existing button bounds; no additional control space.
- Vintage909: original Roland TR-909-inspired cream/off-white faceplate, charcoal sequencer lanes, pale ivory keys, orange/amber active accents and red LED-style tempo display. This is a palette interpretation, not a reproduction of Roland's physical panel.
Use contrasting text on filled buttons (choose light/dark ink based on actual fill). Keep active and inactive controls distinct in brightness/shape as well as color. Semantic roles retain their meaning, but hue varies across themes; grayscale uses no hue. Recheck contrast on small text in each palette. Test daylight and low light on hardware.
Browser v0.7.1 tests confirmed both Minimal canvas buffers contain only grayscale pixels across all main pages, XOX, LAST and CFG, including playback and recording states. The surrounding workshop view is also grayscale. The five themes can switch during playback without changing the saved-in-session project or transport state. Physical hardware and native port remain untested.

## Naming
Persistent controls: play/stop, record, undo/redo as symbols; CLR; R1/R2; CP/PS; ellipsis for tools.
Pages: SEQ, ROLL, KEYS, XY, FX, TIM, PART, CFG.
Retain LAST (loop length) and LEN (note duration) as different terms. ACC/SLD and VEL.
R / OCT in keyboard = root / octave; scale and chord mode shown directly.
Short forms and color choices are provisional. Prefer readable and predictable over maximal density.

## Acceptance checks
1. Compare same exact pattern and screen under each palette at native pixels.
2. Check no clipped glyphs, overlaps, hidden touch targets, or meaningless tiny type. Test every editor and modal, including longest labels and accidental pitches.
3. Switch themes during playback and after editing; sequence, undo, timing and audio must stay intact.
4. Test original 3DS XL and New 3DS XL before porting as defaults. Never trade audio stability for graphical complexity.
5. Native code uses the same fixed font metrics, semantic palette roles and control geometry. Avoid redraw work simply because a theme changed; invalidate caches only as needed.

v0.7.2 is the current visual candidate. Do not mark the UI rules as hardware-validated yet.

## Native-renderer reference and restoration (v0.8 / Test 05)
- Native C is the visual source of truth. Compile identical renderer, font, editor and sequencer to WebAssembly for an offline preview; compare raw BGR rotated buffers against host C framebuffers byte for byte. Never infer physical colors from raw pixels alone. The Dark photo-look LUT approximates the owner's original 3DS XL photograph separately for the two screens; it is not display calibration, does not alter native assets and must not tint Minimal. Keep photo private; share only numeric derived palette if needed.
- Use integer 1x/2x preview sizing; clearly label experimental workshop vs exact native build. Preserve original v0.8 as reference for Test 04; new native releases should have a matching preview. Browser cannot measure real 3DS CPU, DSP deadlines, LCD response or touch precision.
- Test 05 reclaims the toolbar for CP/PS and bounded 8-edit undo/redo; CHECK/DEMO move into tools. ROLL shares the 126-pixel grid, 11-pixel header and LAST coordinates; 1/2/4-bar zoom changes only the visible range. Gesture changes commit on release. 4-bar zoom is for overview; zoom in for fine stylus editing. No pretend REC/FX buttons before working functionality.
- Same data model, bounded memory, no extra DSP. Hardware test original first; compare CFG counters. Keep earlier working CIA releases.

Reusable tool: [tools/preview](../tools/preview/README.md), built and published by CI. The hardware photo itself remains in the private chat; the public toolkit stores only numeric palette samples. Validate 100 framebuffers including roll zooms and tools. Keep unported features listed in roadmap.

## Native Test 06 randomiser overlay
R1 on melodic parts opens the dedicated panel in y47–216 (same global toolbar/part row/nav). 3 columns ×5 rows, 97×20 px buttons, 22 px row pitch. Root, scale, low octave, range, density, rhythmic weighting, voicing, length, velocity, accents, slides, jumps, mutate strength, selected onset lock, live amount. Bottom GENERATE/MUTATE buttons; status on final text line. Existing 5×7 font and semantic palettes, no new microfont. Live indication on upper status line. Test all five themes and native/WASM parity including panel; physical usability pending.
