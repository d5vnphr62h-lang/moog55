# M55 Pocket v0.7

A Moog System 55-inspired synthesizer web app with an **FM-1 control panel** (27 piano keys, 240×240 display), 13 patches with real patch cables, an arpeggiator, and a sequencer. Long-term goal: firmware for the M-VAVE FM-1.

- **Getting started:** Open `dist/m55-pocket.html` (or serve `web/` over HTTPS as a PWA), then tap to start audio. Rotate the phone: portrait orientation is rotated automatically.
- **Quick controls:** HOME = patch diagram + 4 macros · EDIT + SELECT = choose a module · ENV/LFO/FX/GLO = pages · ARP: button 4 on page 1 = on/off · SEQ: SELECT chooses a step, button 1 = note · PLAY/STOP = sequencer · REC = step recording from the keys · SEL = list of all cables · ALGORITHM = select a cable · PRESETS = patch · SAVE = save in this browser. Full table: `docs/FM1_VS_M55_MAPPING.md`.
- **Connect a physical FM-1:** Use the *FM-1 / MIDI* button (a browser runtime with Web MIDI, such as Chrome on Android or desktop; USB-C or paired Bluetooth MIDI). On iPhone/iPad, availability is determined by `navigator.requestMIDIAccess`; do not rely on the browser name or user-agent alone. See `docs/FM1_VS_M55_MAPPING.md` and `docs/FM1_MIDI_TWOWAY_BLE.md`.
- **Sequencers:** PATTERN SEQ (FM-1 style, 16 patterns) and Moog 960 mode (SEQ button; page 3 switches the type).
- **Tests:** `sh tests/run_all.sh` (C regression, JS↔C parity, all 27 MIDI keys, one-VCO/EG/VCF/VCA slice including CV cable insertion/removal, patch library, transport, headless UI).
- **Roadmap and guidelines for all AI contributors:** `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`. **C engine v2 (firmware direction):** `engine-c/` (fixes, filter calibration, band-limited VCO, parity with JS); `dsp-c/` remains the unchanged v0.3.1 reference.
- **Handover:** `HANDOVER.md` and `feedback/`.

Status: **Host tests and headless Chromium run through CI. For manual FM-1 tests, the owner uses stock V16 or RemoteFM1 custom firmware, depending on the selected profile. FM1 Open V14 is not a test target. CI results do not prove physical USB/BLE or iOS browser compatibility.**
