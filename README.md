# M55 Pocket — Moog System 55 for the M-VAVE FM-1

A historically informed, patchable Moog System 55 reconstruction with **two first-class targets**: (1) standalone native firmware for the physical M-VAVE FM-1 and (2) a companion browser-based **WebPlayer**. The WebPlayer is not firmware and is not the final product by itself. Both targets share documented patch/module semantics and are developed with explicit parity and evidence boundaries.

- **Project proposal and architecture:** [docs/PROJECT_PROPOSAL.md](docs/PROJECT_PROPOSAL.md)
- **FM-1 firmware module reference (with source and patch JSON links):** [docs/FM1_FIRMWARE_MODULE_REFERENCE.md](docs/FM1_FIRMWARE_MODULE_REFERENCE.md)
- **Source-checked 1974 System 55 catalogue:** [docs/SYSTEM55_1974_CATALOG.md](docs/SYSTEM55_1974_CATALOG.md)
- **Firmware build and current capability notes:** [firmware/README.md](firmware/README.md)

- **Getting started:** Open `dist/m55-pocket.html` (or serve `web/` over HTTPS as a PWA), then tap to start audio. Rotate the phone: portrait orientation is rotated automatically.
- **Quick controls:** HOME = patch diagram + 4 macros · EDIT + SELECT = choose a module · ENV/LFO/FX/GLO = pages · ARP: button 4 on page 1 = on/off · SEQ: SELECT chooses a step, button 1 = note · PLAY/STOP = sequencer · REC = step recording from the keys · SEL = list of all cables · ALGORITHM = select a cable · PRESETS = patch · SAVE = save in this browser. Full table: `docs/FM1_VS_M55_MAPPING.md`.
- **Connect a physical FM-1:** Use the *FM-1 / MIDI* button (a browser runtime with Web MIDI, such as Chrome on Android or desktop; USB-C or paired Bluetooth MIDI). On iPhone/iPad, availability is determined by `navigator.requestMIDIAccess`; do not rely on the browser name or user-agent alone. See `docs/FM1_VS_M55_MAPPING.md` and `docs/FM1_MIDI_TWOWAY_BLE.md`.
- **Sequencers:** PATTERN SEQ (FM-1 style, 16 patterns) and Moog 960 mode (SEQ button; page 3 switches the type).
- **Tests:** `sh tests/run_all.sh` (C regression, JS↔C parity, all 27 MIDI keys, one-VCO/EG/VCF/VCA slice including CV cable insertion/removal, patch library, transport, headless UI).
- **Roadmap and guidelines for all AI contributors:** `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`. **C engine v2 (firmware direction):** `engine-c/` (fixes, filter calibration, band-limited VCO, parity with JS); `dsp-c/` remains the unchanged v0.3.1 reference.
- **Handover:** `HANDOVER.md` and `feedback/`.

Status: **The native FM-1 firmware and WebPlayer are both active project targets. The current first-flash firmware integration is Draft / HOLD: exact-head host, persistence, target-package and static package-audit results are recorded in PR #178, but no physical installation or runtime validation is claimed. WebPlayer host/CI evidence is separate. Read the project proposal and module reference before contributing.**
