# Pocket Studio MIDI Link Probe — staged for next build

**Status: source prepared; host PCM regression checks passed at 32,000 / 32,728 / 47,605 Hz with GCC and UBSan. ARM compilation, packaging and physical measurements are pending. Not a released CIA or proven MIDI encoder.**
This is an isolated diagnostic executable, separate from the groovebox. No project data, codec-register writes, Wi-Fi, or custom electronic hardware. The test only generates known PCM signals for an ordinary line-level capture input. It deliberately does not pretend to send valid USAMO/MIDI signals.

## Build and package gate

1. Run `make -C tools/midi-link-test host-check` to validate and write three reference WAVs.
2. Run `make -C tools/midi-link-test` in the same pinned devkitPro image as the native build. Check all warnings and the actual libctru SDK API.
3. For the next release, package the diagnostic ELF with a **separate title ID** verified not to overwrite Pocket Studio or another installed title. Adapt the existing pinned makerom/bannertool procedure. Add `csnd:SND` to the diagnostic RSF service allowlist; retain the CSND system dependency. Do not edit the main app's access list or reuse its title ID. The standalone probe should be an additional CIA with its own FBI QR code, never a replacement of the user's sequencer. CIA packaging and ARM compilation are pending.
4. Capture and compare both the original 3DS XL and New 3DS XL before deciding which backend to use.

## Measurement protocol

Start with low console volume, a suitable existing line input, and input gain low enough to avoid clipping. Do not connect headphone output directly to MIDI IN; do not listen to the test through headphones/speakers. If only a mic input is available, check input compatibility and disable gain processing/AGC; its bandwidth may not be suitable. Record unprocessed PCM at 48 or preferably 96 kHz if supported. Same cable/input gain/volume for the four recordings per console. Note any init failure or routing anomaly; do not force register changes to make CSND work.

- A = NDSP requested 32 kHz.
- L = NDSP requested 32,728 Hz (nearest integer to nominal output).
- X = CSND requested 32 kHz.
- Y = CSND requested 47,605 Hz (nearest integer to documented I2S clock).
- B stops and releases service; START exits.
- Each playback is a 12 s left-channel mono file, peak 4096/32768 (-18.1 dBFS), with no loop. Actual DAC path and clock must be measured, not inferred from requested source rate.
- Slot 0 silence; slots 1–7 respectively 1,4,8,11,14,18,20 kHz tones (above/equal Nyquist omitted); slots 8–9 continuous-phase 4/8 kHz binary FSK at 1/4 kbaud respectively (repeatable PRNG sequence); slots 10–11 silence. Each active slot has 100 ms silent guards and 5 ms fades. Reference samples match probe.c exactly.
- Evaluate actual frequency, gain vs 1 kHz, clipping, unwanted output, signal-to-noise, distortion, clock drift and symbol errors. FSK is diagnostic only; 4 kbaud FSK alone cannot prove full MIDI throughput. Compare recorded WAV against reference (resample to measured source rate and align using pilot tone); if capture cannot resolve high-frequency content, do not claim a limitation of the console without controlling for input bandwidth.
- A successful signal test does not prove a particular USAMO encoder. Validate USAMO reference waveform and recovered DIN messages separately if obtained.

## Relevant existing code

- [amodem](https://github.com/romanz/amodem), MIT: audio-cable OFDM modem, 8/16/32 kHz sample rates and 1–80 kbit/s raw profiles. Inspect config.py, send.py, recv.py and framing: file transfer, 250-byte CRC frames, training and latency are not appropriate unmodified for real-time MIDI. 32 kbit/s profile uses eight 16-QAM carriers at 2–9 kHz. Evidence of feasible bandwidth at 32 kHz, not a measured 3DS result. A compact C transmitter and receiver on an approved finished programmable device would need separate latency tests.
- [Quiet](https://github.com/quiet/quiet), BSD-3-Clause: C audio modem with explicit cable profiles, error correction and liquid-dsp dependency. Evaluate packet overhead and CPU use. No established compatible standalone MIDI converter.
- [SoftModem](https://github.com/arms22/SoftModem), BSD-3: headphone-jack FSK, up to 1225 bit/s; too slow for general multitrack MIDI. Requires Arduino-side hardware not permitted as a proposed solution.
- [ggwave](https://github.com/ggerganov/ggwave), MIT: FSK/ECC, documented 8–16 bytes/s; far too slow for MIDI clock alone at 120 BPM (48 bytes/s).
- [NoiseCommander3DSMidi](https://github.com/gearmo3ds/NoiseCommander3DSMidi) and [dsmi](https://github.com/gearmo3ds/dsmi): network MIDI rather than headphone data.
- [NitroTracker](https://github.com/0xtob/nitrotracker), [DSMI/DSerial hardware history](https://cdm.link/hacked-midi-support-for-nintendo-ds-dserial/), [Moody-DS](https://github.com/HobbyChop/Moody-DS): wired DS MIDI via legacy cartridge accessories; not a 3DS headphone-jack solution.
- [Bard Beats](https://github.com/kiyoshithekidd/Bard-Beats): 3DS groovebox with local synthesis, recording and MIDI file export; useful UI/engine comparison, not evidence of wired MIDI OUT.
- [Mutable Instruments Tight](https://pichenettes.github.io/mutable-instruments-documentation/trivia_and_history/cancelled_projects/): closest documented alternative to USAMO; 16-QAM MIDI-over-audio proof of concept, cancelled product, no independent usable encoder/receiver source located.
- [libctru CSND API](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/csnd.h) and [implementation](https://github.com/devkitPro/libctru/blob/master/libctru/source/services/csnd.c), [I2S registers](https://www.3dbrew.org/wiki/I2S_Registers): source-level evidence for probe, not physical measurements.

The goal remains live MIDI 1.0 OUT (polyphonic multichannel notes, CC, clock and transport) through a commercially manufactured converter if necessary, not SYRO/Volca pattern transfers, wireless or a required computer during performance. No purchase recommendation yet. No open-source USAMO-compatible encoder or already-tested 3DS-headphone-to-DIN product was established in this search.
