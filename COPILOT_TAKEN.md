# Tasks for GitHub Copilot (and Other Coding AIs) — M55 Pocket
Date: 2026-12-16. Written by Claude while its usage limit was active. Owner: `d5vnphr62h-lang`. Documentation and commit-message language: **English**.

Claude cannot direct Copilot directly. This file and `.github/copilot-instructions.md` are the communication channel: the owner points Copilot here (chat, issue or PR). Claude reads the result only after it is in the repository and the owner reopens the conversation.

## 1. What This Project Is (30 Seconds)
A Moog System 55-inspired synthesizer. One web player that looks like an **M-VAVE FM-1** (landscape, 27 piano keys F3–G5 = MIDI 53–79, 240×240 display, 8 rotary controls), 13 patches, arpeggiator, pattern sequencer (16 patterns × 16 steps), Moog 960 mode. Goal: the same sound as firmware for the physical FM-1. Nothing has been tested on physical hardware or iPhone.

Repository map:
| Directory | Contents | Status |
|---|---|---|
| `web/` | web player (JS): `m55-worklet.js` = JS engine, `model.js`, `lcd.js`, `ui.js`, `transport.js`, `fm1link.js` | 🟢 headless-tested |
| `patches/*.json` | 13 patches = **single data source** for both engine and display | 🟢 validated |
| `dsp-c/` | C reference v0.3.1, **do not modify** | reference |
| `engine-c/` | C engine v2 (fixes + D5 + D6 + JS extensions), parity with JS | 🟢 |
| `tests/` | `sh tests/run_all.sh` runs everything | 🟢 |
| `docs/`, `feedback/`, `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`, `HANDOVER.md` | background and agreements | read first |

## 2. Rules of Engagement (Short Version; Full Rules in `FEEDBACK_AAN_ALLE_AIS.md`)
1. One data source: `patches/*.json` → `web/model.js`. No second settings set for the drawing; no decorative cables.
2. The 27 keys remain piano keys, never menus. Keep the horizontal FM-1 layout.
3. Label evidence: 🟢 = you ran it (paste output into the PR), 🔵 = inspected only, ⬜ = not done. Never write "PASS" for a test you did not run.
4. Do not invent sources or APIs. Make no assumptions about the FM-1 SDK without file + line number.
5. Do not touch `dsp-c/`. Every JS/C deviation gets a name, flag and parity scenario.
6. **Never** flash firmware or present flash instructions as proven. No hardware claim without testing on a physical FM-1.
7. Do not remove tests, patches or UI features to make a build green.

## 3. Workflow
- One branch per task: `copilot/<task-id>`; one PR per task; description = what changed, which commands you ran (with output), and what was not tested.
- Commands: `sh tests/run_all.sh` (requires `gcc`, `g++`, `node`; `python3` + `playwright` are optional, step 10 skips itself if unavailable). C only: `sh engine-c/build_and_test.sh`, `sh engine-c/run_sanitizers.sh`. Parity: see steps 11–12 in `tests/run_all.sh`.
- A task is complete only when its **acceptance criteria** below are met and `sh tests/run_all.sh` exits 0.

## 4. Tasks (Safe Without Hardware; Priority Order)

### T1 — Replace libm in `engine-c/` (ROADMAP B4)
**Why:** the FM-1 SDK provides its own approximations (`third_party/synth/dsp_math.h`: `dsp_exp2`, `dsp_exp`, `dsp_sin`); libm is not guaranteed on the SoC.
**Do:** create `engine-c/m55_math.h` with `m55_tanhf`, `m55_exp2f`, `m55_expf`, `m55_sinf` (and `m55_tanf` only for the old `calibrated=false` path, or leave that path on libm). Replace `powf(x,4)` in `blep4` with multiplication, and `fmodf` in `wrap_phase` with a floor-based variant. No `malloc`; no global tables populated at runtime (tables must be `static const`).
**Acceptance:**
- New `tests/c_math_error.c`: maximum absolute error of each function versus libm over the used domain, reported in the PR (target ≤ 1e-4 for `tanhf` on [-4,4], `exp2f` on [-8,8], `sinf` on [0,2π]).
- `tests/run_all.sh` steps 11–12 remain green (do not loosen JS↔C tolerance of 5e-3).
- ASan/UBSan/TSan clean; `calibrated=false` produces binary-identical sound to before the change within parity tolerance.
- `tests/c_perf.c`: report CPU % before and after.

### T2 — Port Transport to C (ROADMAP B5)
**Do:** port `web/transport.js` to `engine-c/m55_transport.{h,c}`: ARP (UP DOWN INCL EXCL RAND ORDER REPEAT, octaves, latch, gate, swing), pattern sequencer (16 patterns × 16 steps, accent, swing pairs), Moog 960 mode (3×8 stages, 2/4/8 V ranges, NORMAL/SKIP/STOP, chain up to 24, row 3 = step time, rows 2/3 → `M55_EVT_EXT`). API: `m55_transport_process(t, frames, out_events, max_events)` returning events with **frame offsets**; no `malloc`; deterministic RNG.
**Acceptance:** a C test runs the same scenarios as `tests/transport.test.js` (9 tests) and produces the same values — including 125 ms grid accuracy at 120 BPM 1/16 (= 6000 frames @48 kHz, exact), swing, gate, stop/restart, SKIP/STOP in 960, 24-chain and row-3 timing. Add the new test to `run_all.sh`.

### T3 — Patch Data as C Tables (ROADMAP B6)
**Do:** `tools/gen_c_patches.js` reads `patches/*.json` through `web/model.js` (`toEngine`) and writes `engine-c/m55_patches.{h,c}` (`static const`, no manual editing). Output must be deterministic (two runs = identical files).
**Acceptance:** a C test renders one note for **all 13 patches** and compares against the JS engine (same `cal=true`, tolerance as in `tests/parity_v3.js`); add a step to `run_all.sh`; `docs/PATCH_LIBRARY.md` refers to it.

### T4 — Reviews (Read and Report Only; write to `feedback/results/YYYY-MM-DD_copilot_<topic>.md`, using `feedback/TEMPLATE.md`)
- **T4a** `engine-c/` real-time audit: malloc/locks/unbounded loops in the audio path, UB, floating-point pitfalls (denormals, NaN), SPSC atomics on a non-x86 target. Each finding must include line number and proposed diff.
- **T4b** `web/audio.js`, `web/ui.js`: iOS Safari risks (AudioContext after user gesture, `touchend` vs `click`, multitouch, screen rotation, PWA manifest). Read-only; mark 🔵.
- **T4c** Consistency: does anything in `docs/` or README contradict the code or tests? List line references.

### T5 — SDK Notes from Official Sources (🔵, No Build)
Read `https://github.com/m-vave/fm1_open` and `https://github.com/joakimeriksson/fm1-emu` and write `docs/SDK_NOTES.md`: for each topic (audio callback, key/encoder/button input, 240×240 display, storage, MIDI USB/BLE/DIN, SysEx limits, build chain, license), provide **file path + line number + 1–2 line quotation**; explicitly write "not found" for anything not located. Make no hardware conclusions.

### T6 — Moog Facts with Sources
Write `docs/MOOG_FACTS.md`: for each claim (number of 911/902/904 modules in a System 55, 960/961/962 specifications, 921 functions, 914 bands), provide **URL + quotation + date accessed**. Cite only material you actually opened. Mark unconfirmed claims as "not confirmed".

## 5. Do Not Do
No changes to `dsp-c/`; no patch-data changes without `status` (HISTORICAL/RECONSTRUCTION/INSPIRED) and source; no keys as menus; do not copy firmware binaries from other projects; no `.fwsc`/flash scripts; no hardware claims; do not add or change a license file (owner decision; FM-1 SDK is GPLv3 with exception, see `docs/FIRMWARE_FEASIBILITY.md`).

## 6. Questions for the Owner (Do Not Block Any Task Above)
1) Which license for this repository? 2) May the repository remain public? 3) Is an Android device/Chrome available for the FM-1 MIDI test (A4)? 4) Is a Windows PC available for the SDK build (Phase C)?
