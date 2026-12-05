# Pocket Studio UI rules — draft v0.7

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
All themes have identical geometry and semantics. No theme-specific navigation, shadows or expensive effects.
- Lite: bright neutral background, high contrast, stronger chromatic part colors, dark accent text for daylight.
- Dark: dark blue-gray surface, soft note colors, bright readable text; subdued inactive controls.
- Minimal: near-white/gray surfaces, fewer hues, one teal functional accent with limited gold/red status colors.
- Vintage: warm charcoal, beige/amber, olive and muted rust; flat hardware-inspired palette, no simulated texture.
Use contrasting text on filled buttons (choose light/dark ink based on actual fill). Keep active and inactive controls distinct in brightness/shape as well as color. Green/teal is transport/active; red recording; gold accent, root or selected edit bar; blue slide; part colors indicate note ownership. Minimal intentionally limits part colors. Recheck contrast on small text in each palette. Test daylight and low light on hardware.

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

v0.7 is the first visual candidate. Do not mark the UI rules as hardware-validated yet.
