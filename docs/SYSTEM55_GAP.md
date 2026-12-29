# System 55 Modeling: What Is Done and What Is Missing

Source for the module list: another AI's audit (`feedback/inbox/2026-12-15_system55-audit_andere-ai.md`, supplied by the owner). **I have not independently verified the module facts in that report (902/911 counts, 911 contour, 960 specification, 914 bands):** its sources are the 1974 Moog Foundation brochure and a module description (links in the report); those URLs were in an attachment and were not retrieved by me. Items I personally checked are marked 🟢.

## Completed in v0.6
| Audit item | Action |
|---|---|
| Current sequencer is not the 960 | 🟢 Renamed to **PATTERN SEQ (FM1\*)**. Added a separate **Moog 960 mode** (module `S960`, type number 960): 3 rows × 8 stages, range 2/4/8 V per row, stage NORMAL/SKIP/STOP, row 1 = pitch (1 V/oct, quantized to semitones), rows 2 and 3 = external CV (cables `S960.CV2`/`S960.CV3`), row 3 optionally controls step time, 962-like chain up to 24 stages, trigger per stage, internal clock 0.1–20 Hz. Tests: `tests/transport.test.js` (SKIP/STOP/chain/timing). Karn Evil 9 and Tangerine/Schulze patches use 960 mode. |
| LFO is not a dedicated System 55 module | 🟢 Labelled `921LF`; noted in `FM1_VS_M55_MAPPING.md`. |
| 911 is not an ordinary ADSR | 🟢 Labelled `911*` (= modeled as ADSR). The real 911 contour is not built. |
| ARP, swing, drive/delay/reverb, 8 voices are digital extras | 🟢 Identified as such in docs (asterisk `*` on ARP/FX). 8 voices = software voice pool. |
| Sequencer feedback: 16 patterns | Retained as an FM-1 extension (`FM1 PAT`), at the owner's request. |
| Their test run: C++17 header fails, filter saturation | 🟢 Confirmed; same failures listed in `review/FINDINGS.md` (H1, H2). Patch ready, not yet applied. |
| Their note that the C voice-steal fix is "already in the version" | 🟢 **Incorrect**: `dsp-c/` is unchanged; `tests/c_voice_steal.c` still shows held note 50 being stolen (voice 0 = note 90, voice 7 = releasing note 57). The fix exists only in the JS engine (D2) and in `review/m55_dsp_fixes.patch`. |
| `run_all.sh` executability | 🟢 Set executable bit (`chmod +x`; ZIP preserves permissions). |

## New in v0.7
`engine-c/` and the JS engine contain the D5 filter and D6 band-limiting iterations. This is a digital reconstruction; it does not confirm an exact historical circuit or behavior on FM-1 hardware.

## Vertical Slice: Host Test
- 🟢 JS and C tests exercise one active VCO, one ADSR model, one filter and one VCA.
- 🟢 FM-1 key decoder and both engines test Note On/Off for MIDI 53–79 (F3–G5).
- 🟢 `EG.OUT → VCF.CV` demonstrably changes the sound; removing the cable also removes the engine and LCD connection and restores the output of the cable-free patch.
- 🟢 `tests/parity_v3.js` compares this concrete C/JS route (scenario 6, 12,000 samples, maximum absolute difference `3.96e-4`); this is host parity, not a hardware test.
- 🟢 Decoder unit test covers the project protocol for MIDI 53–79; physical FM-1 input has not been tested.
- 🔵 The envelope block remains `911*` (ADSR approximation), the filter is a digital 4-pole ladder approximation and the oscillator is a single 921B-like voice. This does not prove historical module fidelity.

## Not Yet Done (Audit Order)
- **P1 remainder:** external clock / manual shift / 961 trigger conversion; two parallel CV outputs per row; row-3 timing with real CV clock; per-stage trigger input.
- **P2 module layer:** 921/921A/921B complement (7 oscillators, sync, linear/exponential FM, PWM), multiple 911s and 902s, 904B, 914, 911A, 992/993/994/995, 904A 1 V/oct cutoff scaling, real 911 contour (initial rise/decay/sustain/final decay).
- **P3 embedded:** replace `libm` dependencies, port ARP/pattern/960 transport to C, generate C patches from the same JSON source, and only then measure on the actual FM-1 SoC. JS extensions have already been ported into `engine-c/` (B3); see `ROADMAP.md`.

## Limitations of the Implemented 960 Mode
Row 1 drives all three VCOs together through noteOn (the engine has one pitch per voice); rows 2/3 arrive as `EXT1/EXT2` (usable only through patch cables, currently to VCF/VCO/VCA/LFO rate); CHAIN mode switches only the pitch row, while CV2/CV3 remain on their own rows; no swing (the 960 does not have it).
