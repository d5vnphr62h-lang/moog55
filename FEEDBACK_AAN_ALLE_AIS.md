# For All AI Contributors Working on M55 Pocket (Claude, ChatGPT, Gemini, …)
Date: 2026-12-16. The owner previously wrote in Dutch and requested Dutch replies. **Current project language: English.** Read `README.md`, `HANDOVER.md` and `ROADMAP.md` first.

For GitHub Copilot, see `COPILOT_TAKEN.md` and `.github/copilot-instructions.md`.

## 1. Rules of Engagement
1. **One data source.** `patches/*.json` → `web/model.js` (`toEngine`, `connections`) feeds both the engine and the display. Never create a second settings set for the drawing, and never draw a cable that is not an engine connection.
2. **Piano keys remain piano keys.** Do not use the 27 keys as menus (F3–G5 = MIDI 53–79).
3. **Label evidence:** 🟢 = you executed it and the result is in your report, 🔵 = you only read/inspected it, ⬜ = not done. Never write "PASS" for a test you did not run.
4. **Do not invent sources.** A URL or quotation you have not opened must not be cited as a source. Ask for the file.
5. **Hardware:** make no claims about the FM-1 (USB-C, BLE-MIDI, flashing, recovery) without testing on the actual device. The owner performs hardware tests; we prepare them.
6. **Do not silently change the C reference.** Give every deviation between JS and C a name (D1–D6 in `HANDOVER.md`), a flag and a parity scenario.
7. **Deliver diffs, not summaries.** Anyone saying "C code fixed" must provide the patch. (An earlier report claimed fixes in `dsp-c/` that were not present in this tree; see `feedback/inbox/`.)
8. Do not remove working features, presets or UI for the sake of a quick demo.

## 2. Current Project State (v0.7, 🟢 owner-measured)
- Web player: FM-1 display with modular diagram, 13 patches, ARP, 16×16 pattern sequencer, Moog 960 mode, FM-1 MIDI connection (Chrome) — headless-tested only.
- The filter in the C reference was one octave too low and could not self-oscillate → calibrated (D5). VCOs are band-limited (D6). Patch cutoffs were recalibrated; **not auditioned**.
- `engine-c/`: C engine v2, step 1: fixes + D5 + D6, parity with JS (3.3e-4), ASan/UBSan/TSan, C++17 header, zero saturating filter combinations.
- FM-1 SDK and emulator inspected: 44.1 kHz, blocks of 128 frames, float is allowed, build supported on Windows only (see `docs/FIRMWARE_FEASIBILITY.md`).

## 3. Open Items and Areas Where Help Is Welcome
| Topic | Requested work | Why |
|---|---|---|
| Moog facts | Verify with sources (URL + passage): number of 911/902/904 modules in a System 55, 960/961/962 specifications, 921 functions, 914 bands | My list was copied from an earlier audit and has not been independently checked by me |
| RemoteFM1 / `.rfm1` / AUv3 | Is `.rfm1` a documented format? Is RemoteFM1 an AUv3 host? Can it send MMC/transport to GarageBand? | Phase E of `docs/FIRMWARE_ROADMAP.md` is not substantiated |
| FM-1 SysEx (LED 0x11, display 0x12) | Format from an official source | Feedback to the device |
| Review `engine-c/` | Look for memory/real-time bugs, undefined behavior and floating-point pitfalls for the SoC | Before firmware build |
| Review `web/` | iOS Safari-specific issues (AudioContext, multitouch, screen rotation, PWA) | Only headless Chromium has been tested |
| Musical assessment | Do patches 01–13 match the timbral descriptions (`docs/PATCH_LIBRARY.md`)? | No one has listened yet |

## 4. How to Submit Feedback
Copy `feedback/TEMPLATE.md` to `feedback/results/YYYY-MM-DD_<yourname>.md`. For each finding, include severity (Blocker/High/Medium/Low), evidence (🟢/🔵) and a proposed diff. Owner device-test results belong in `feedback/TEST_MATRIX.md`.

## 5. Safe Work Order
engine-c B3 (port JS extensions to C, with parity) → B4 (remove libm) → B5 (transport in C) → B6 (generate patch data) → emulator (C2) → SDK skeleton (C3). Do not touch the physical FM-1 before Phase D of `ROADMAP.md`.

## 2026-12-17
- Handover and licensing question: `docs/OVERDRACHT_2026-12-17_LICENTIE.md`. Respond through `feedback/inbox/`.
