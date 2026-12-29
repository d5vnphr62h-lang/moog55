# Module-Chain Audit and Expansion Proposal — 2026-12-18

## Status and Evidence Boundaries

This audit was performed on repository branch `main` after PR #45 was merged. Source code was inspected; existing host tests are the current test baseline. This document does not claim a listening test, FM-1 target build or physical hardware test.

## 1. Actual DSP Module Chain

| Module / function | Current implementation | Production path | Status |
|---|---|---|---|
| 921 / 921B VCO | Three oscillator cores in `engine-c/m55_dsp.c`; waveform, PWM, FM and pitch modulation | Yes, oscillator output is sent to the mixer | Integrated into the engine, but not yet a standalone 921 module/driver bank |
| 903A noise | White/pink noise generator in C engine | Yes, as the fourth input to 984 | Integrated as a source |
| 984 mixer | `modules/m55_984.c` | Yes, VCO1–3 plus noise are summed through `m55_984_process_sample` | Integrated |
| 904A LPF | Four-pole ladder-filter function in `engine-c/m55_dsp.c` | Yes, after 984 and before 902 | Integrated as an inline DSP block; no separate module API yet |
| 911 EG | `modules/m55_911.c/.h`, with its own state and unit tests | No; render path still uses `envelope_step()` from the older engine | Isolated primitive only; not integrated |
| 902 VCA | `modules/m55_902.c` | Yes, `m55_902_gain()` is used after the filter | Integrated |
| FX | Web Audio outside C DSP | Web player only | Not firmware-ready |
| 904B / 914 / 911A / 961 / 962 | Not present as working C modules | No | Missing |

### Current Audible Main Path

`3 × 921B-like VCO + 903A noise → 984 summing → 904A-like 4-pole LPF → 902 gain stage → output`

The envelope is calculated per voice and used for filter and VCA modulation. The current implementation uses one ADSR state per voice. The separate 911 module is not called by `m55_dsp.c` and is not part of the production render path.

### Important Nuance

The 984 and 902 are real, separate C helper functions called by the render path. The 904A is active in the render path, but remains inline in the engine. The three 921 oscillators are active, but are not modeled as a complete 921A driver + multiple 921B bank architecture. The 911 primitive has tests, but those tests do not prove that the production engine uses it.

The current 911 primitive is a linear delay/attack/decay/sustain/release approximation. It is not yet a historically exact Moog 911 contour. The next step is not simply to call the function: production voice state, gate/trigger events, envelope-to-filter/VCA routing, patch parameters and JS/C parity must be updated together.

## 2. Recommended Module Order

1. **Integrate 911 into the production C render path.** Start with one backward-compatible contour per voice; preserve existing patches and compare output against the existing ADSR.
2. **911A/dual-EG architecture.** Add independent EG-A and EG-B: at minimum one envelope for VCF CV and one for VCA CV. Only later consider multiple generators per voice if CPU/RAM permits.
3. **904A as an explicit module interface.** Keep the current filter kernel, but isolate parameters/state, CV input and tests so the graph is no longer hidden inside the renderer.
4. **Expand the 921 driver/oscillator bank.** Research sync, PWM daisy chain, exponential and linear FM, oscillator-bank routing. Do not imply that three separate oscillators already represent the full 921A/921B combination.
5. **904B HPF and 914 filter bank.** Needed to better reproduce the discovered System 55 patches with separate LP/HP/filter-bank paths.
6. **Patchable signal graph.** One patch source must continue to feed both DSP and the display diagram. Every drawn connection must have an audible/testable effect.

## 3. Newly Found Patch Sources

The Behringer SYSTEM 55 Quick Start Guide contains a concrete section, “System 55 Patches,” including:

- Expressive Lead #1: three 921Bs, 904A, multiple 911s, 911A delay and two 902s; delayed vibrato.
- Space Rock: two filter/sound paths, including 904A, 904B, noise and two VCAs.
- Mellow Organ: three 921B waveforms into a 914 filter bank, plus separate 904A and 904B percussive components, with three 902/911 paths.
- Expressive Lead #2: detuned VCOs, sub-LFO, 904A and an additional bandpass/filter path.
- Percussive Lead: two PWM oscillators, 904A and 923 filter paths.
- Harmonic Sequence: two harmonically related 8-step 960 rows, separate 904A/904B paths, two 902s and three 911s.

Source: https://mediadl.musictribe.com/media/PLM/data/docs/P0ESS/SYSTEM-55_QSG_EN-2.pdf

The manual describes patch topologies and settings, but the existing M55 engine does not contain all the modules listed. These patches must therefore not be presented as fully reconstructed one-to-one implementations.

### Patch Candidates and Feasibility

| Candidate | What can be reused | Missing blocks | Decision |
|---|---|---|---|
| Expressive Lead #1 | three VCOs, 904A, 902, LFO | 911A delay, multiple independent 911/902 paths | Good candidate for a clearly labelled "adapted" patch after dual-EG |
| Space Rock | VCOs, 903A noise, 904A, 984, FX delay | 904B HPF, second VCA/parallel audio bus | Wait for 904B/parallel bus |
| Mellow Organ | three VCOs, 984, 904A | 914 filter bank, 904B, multiple 902/911 paths, 923 | Do not add as a System 55 reconstruction before module expansion |
| Expressive Lead #2 | detune, LFO, 904A, envelope | 923 filters / second timbre path | Possible simplified variant; label clearly as adapted |
| Percussive Lead | two PWM VCOs, 904A, 902 | 923 filter path, independent EG/VCA | Candidate after dual-EG and filter expansion |
| Harmonic Sequence | existing 960-like transport foundation | two independent pitch banks, 904B, two VCAs and multiple EGs | First requires multi-lane/multi-bus architecture |

**Patch policy:** preserve all existing 13 patches, including Pop Corn and Lucky Man. Add new patches only when the signal graph is actually correct, every drawn cable affects the engine and the test suite proves it. Label provenance per patch as HISTORICAL, RECONSTRUCTION or INSPIRED; explicitly state missing hardware blocks and reconstruction choices.

## 4. Sequencer and Arpeggiator — Custom FM-1 Firmware as the Primary Focus

The current web transport contains:
- FM1 Pattern Seq: 16 patterns × 16 steps.
- Moog 960 mode: 3 rows × 8 stages, stage NORMAL/SKIP/STOP and chain up to 24.
- Arpeggiator with UP/DOWN/INCL/EXCL/ORDER/RAND/REPEAT, octaves, gate, swing, tempo and latch.

C firmware transport is still missing. Browser transport must not be treated as firmware functionality.

### Relevant FM-1 Platform Information

The official M-VAVE `fm1_open` repository documents V14 with eight tracks, step recording, tempo and MIDI-clock functionality. This is a separate open-firmware codebase, not the same as the stock firmware release.

The official M-VAVE forum release notes for stock firmware 016 also describe eight timbral parts, 20 voices total shared across those parts, 16 patterns with up to 64 steps and an 8-track arrangement. These are useful references for device capabilities and controls, but do not prove that our own DSP engine has the same CPU, RAM or polyphony budget.

Sources:
- https://github.com/m-vave/fm1_open
- https://forum.m-vave.com/topic/23

### Proposal for Custom Firmware Sequencer

**Phase T1 — C transport parity**
- First port the existing Pattern Seq, 960 and arpeggiator logic from `web/transport.js` to C.
- Keep the event queue bounded and real-time-safe.
- Preserve exact timing/gate behavior and existing patches.
- Test deterministic transport parity on a fixed clock, including STOP/SKIP/CHAIN and Note On/Off ownership.

**Phase T2 — 64-step pattern format**
- Design a versioned pattern format for 1–64 steps.
- Preserve legacy 16-step patches without migration loss.
- 16 patterns per project may remain; measure RAM/flash footprint first.
- Add per-step velocity/accent, gate, rest and tie; add probability/ratchet only after CPU and UI budget testing.

**Phase T3 — multi-track**
- Research up to 8 internal tracks as a design target, but scale first to 2 and 4 tracks.
- Account for the current C engine's own limit of 8 voices; the 20 voices in stock firmware 016 are not automatically available to our engine.
- Track mute/solo, pattern selection and arrangement/song mode must remain operable with physical controls and the 240×240 display.
- The 27 keys always remain piano keys; never use them as a menu.

**Phase T4 — performance**
- Live step record, overdub, quantize, pattern chaining and song arrangement.
- Internal clock first; external clock/transport only after a correct firmware/MIDI-clock adapter exists.
- These features must not depend on a DAW.

**Arpeggiator extensions**
- Make latch and note-order ownership robust.
- Preserve octave range and pattern direction.
- Later: per-step accent/gate, chord memory, scale quantizer, pattern recording to sequencer and arpeggio-to-sequence capture.
- Ratchets/probability only if hardware timing and the event queue demonstrably permit them.

## 5. Current Firmware Priorities

1. 911 production integration + dual-EG routing.
2. 904A module interface and explicit patch graph.
3. 904B HPF and 914 filter bank design/implementation.
4. C transport: existing ARP, 16×16 Pattern Seq and 960 parity.
5. Extend patch schema with new module paths and controlled new patches.
6. 64-step patterns and multi-track in stages of 2 → 4 → 8 tracks.
7. Replace libm, build WASM/SDK and benchmark real-time CPU/RAM.
8. FM-1 emulator and target build.
9. Physical hardware only after recovery path, backup and explicit authorization.

## 6. Hard Boundaries

- Do not flash firmware without explicit authorization and a recovery plan.
- Do not change project licenses, firmware licenses or copyright notices without authorization.
- Do not reuse code from GPL/SDK sources without a separate license analysis.
- Stock firmware 016, open firmware V14, RemoteFM1 and our custom M55 firmware remain separate target platforms.
- Do not make hardware claims based on repository tests or emulator results.
- Preserve the existing FM-1 layout, 27 piano keys, 240×240 display, internal storage and current patches.
- GarageBand/AUv3 remains a parallel platform track; it does not determine the firmware sequencer roadmap.
