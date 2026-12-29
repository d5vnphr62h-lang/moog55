# M55 Pocket Roadmap — From Web Player to FM-1 Firmware
Status: 2026-12-18 (v0.7 + engine-c v2; PR #45 merged). 🟢 = demonstrably tested in this repository, 🔵 = read/designed only, ⬜ = not done. Nothing below has been proven on physical hardware.

## Phase A — Web Player
- 🟢 FM-1 layout, 27 piano keys, 13 patches, ARP, Pattern Seq (16×16), Moog 960 mode; headless Chromium tests.
- 🟢 C engine v2: D5 filter calibration, D6 BLEP/BLAMP, glide, mix, noiseMix, LFO shape/PMD/AMD, EXT1/EXT2 and bend with JS/C parity.
- 🟢 PR #45 merged: MIDI route ownership, disconnect/reconnect cleanup, FM-1-only MIDI OUT/CC123 protection and event-routing contract.
- ⬜ Real iPhone/iPad, Android and FM-1 hardware tests; owner listening assessment.

## Phase B — C Engine / Module Integration
| # | Task | Status | Acceptance |
|---|---|---|---|
| B1 | C++17 header, filter stability, voice-steal fixes | 🟢 | regression + C++17 |
| B2 | D5/D6 filter/oscillator parity | 🟢 | parity tests |
| B3 | Port JS extensions to C: glide, mix, noiseMix, EXT, LFO, bend | 🟢 | parity_v3 |
| B4 | Replace libm for the FM-1 target | ⬜ | error measurement against libm + target build |
| B5 | 911 contour in the production render path; then independent EG-A/EG-B | 🔵 primitive tested, not integrated into production | C/JS parity, note/gate/retrigger tests, backward compatibility |
| B6 | Explicit 904A module interface; 904B HPF and 914 filter bank | 🔵 904A inline implementation exists; 904B/914 missing | module tests + audible patch tests |
| B7 | 921A/921B bank functions: sync, PWM chain, linear/exponential FM | ⬜ | separate oscillator/patch tests |
| B8 | C transport: ARP, Pattern Seq and 960 | ⬜ | deterministic parity with web/transport.js |
| B9 | One patch source → C tables + LCD model | ⬜ | generated tables and graph parity |
| B10 | Real-time CPU/RAM audit, 44.1 kHz/128 frames | ⬜ | worst-case target/emulator benchmark |

## Phase C — Sequencer/Arpeggiator for Custom FM-1 Firmware
| # | Task | Status |
|---|---|---|
| C1 | Port the existing 16×16 Pattern Seq, 960 and arpeggiator to C | ⬜ |
| C2 | Versioned 64-step pattern format; backward-compatible with legacy 16-step patterns | 🔵 design proposal |
| C3 | Step attributes: velocity/accent, gate, rest, tie | 🔵 design proposal |
| C4 | Multi-track sequencing, incrementally 2 → 4 → up to 8 tracks | 🔵 design proposal; measure CPU/voice budget first |
| C5 | Live record, overdub, quantize, pattern chaining/song mode | 🔵 design proposal |
| C6 | Arp-to-sequence capture, chord memory, scale quantizer, probability/ratchet | 🔵 design proposal; after timing-budget test |

**Important platform distinction:** the eight tracks in M-VAVE open firmware V14 and the 8-part/64-step arrangement features in stock firmware 016 are references for device capabilities, not proof that our own M55 DSP has the same resources. See `docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md`.

## Phase D — FM-1 SDK / Emulator
- 🔵 Read the SDK `m-vave/fm1_open` and emulator; no custom target build.
- ⬜ WASM build of our C engine; emulator benchmark; FM-1 UI/display in C.
- ⬜ Windows x64 + JieLi PI32v2 toolchain build.

## Phase E — Physical FM-1 (only with explicit authorization)
1. Prove the recovery procedure and a complete stock backup.
2. Prepare the flash package and rollback.
3. Build minimal M55 firmware and test it in the emulator.
4. Test on the physical FM-1 only after authorization.
5. Do not flash firmware until the recovery path and backup are demonstrably ready.

## Phase F — GarageBand/AUv3 (parallel research track)
- Independent research into AUv3 host limitations, GarageBand, iOS MIDI, USB-C/BLE, licensing and distribution.
- Shared DSP core with a separate native AUv3 adapter is the preferred architecture.
- This track must not delay or make the FM-1 firmware sequencer dependent on it.

## Hard Project Rules
The 27 keys remain piano keys (F3–G5); display 240×240 and landscape; no SD card; internal storage; patch data, DSP graph and LCD from one source; every drawn cable must be a real engine connection; no firmware flashing without explicit authorization; no license or copyright changes without authorization; no hardware claims without a real target/hardware test; preserve all existing 13 patches, including Pop Corn and Lucky Man.
