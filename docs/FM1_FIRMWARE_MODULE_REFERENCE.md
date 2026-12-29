# M55 Pocket — FM-1 Firmware Module Reference

**Baseline:** 2026-12-29  
**Implementation snapshot:** [Draft first-flash integration PR #178](https://github.com/d5vnphr62h-lang/moog55/pull/178), reported HEAD `6f1b66b9ec935f8f11c334d622f3125467153767`.  
**Purpose:** onboarding and module-level engineering reference. This document distinguishes historical System 55 behaviour from the behaviour actually present in the M55 FM-1 firmware candidate.

> **Important JSON rule:** There is no separate canonical JSON definition file for every hardware module. The canonical files in [`patches/`](../patches/) are complete **patches**. Each patch JSON contains a `modules` list, `params`, `cables`, provenance, macros and sequencer/arpeggiator state. Use these JSON files as working examples and preserve their schema; use the C module source and headers for executable module contracts. Do not invent paths such as `modules/911.json` or treat a patch JSON as a reusable module-definition schema.

## 1. How to use this reference

For every module task:

1. Read the historical description below and the linked primary source.
2. Inspect the linked C implementation/header and its caller in `engine-c/m55_dsp.c` or `firmware/app/app.c`.
3. Inspect the [canonical patch JSON bank](../patches/) for real parameter and cable examples. The two newer explicit examples are [PULSE VAR](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/14-m55-disco-pulse-var.json) and [SOLAR BRASS VAR](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/15-m55-solar-brass-var.json), both in the integration candidate.
4. Inspect the WebPlayer counterpart in [`web/model.js`](../web/model.js), [`web/m55-worklet.js`](../web/m55-worklet.js) and [`web/transport.js`](../web/transport.js).
5. Read the relevant tests before changing behaviour. Add module-specific tests, patch/cable integration tests and cross-runtime parity tests as applicable.
6. Update this document with exact evidence and remaining gaps.

**Never copy a patch JSON wholesale to create a module definition.** A patch is an instrument state. A module definition consists of its stable ID, parameters, ports, units, scope, state and processing semantics, which must be defined in source/schema documentation.

## 2. Evidence vocabulary

- **Firmware code present:** source code is present in the native firmware's canonical C path.
- **Host-tested / CI-proven:** named host test or CI run executed on an exact commit.
- **Target-build proven:** target toolchain compiled and packaged the firmware; this does not prove runtime behaviour on the physical FM-1.
- **Owner-confirmed hardware:** the owner observed the exact behaviour on the physical unit.
- **Partial / reconstructed:** a useful implementation exists but is not a circuit-exact model or complete historical module.
- **Not implemented / pending:** do not expose as a functional port or claim as supported.

The firmware build synchronizes canonical `engine-c/` source into generated `firmware/app/dsp/` before compilation. **Edit `engine-c/`, not generated copies.**

## 3. Current firmware module inventory

| Family / module | Historical role | FM-1 firmware status at this baseline |
|---|---|---|
| 921 / 921A / 921B | Oscillator system | Three oscillator paths and a 921-inspired waveform kernel exist; full 921A driver-bus and six-independent-921B bank architecture is not complete. |
| 903A | White/pink noise | White and pink noise generation exists in the engine; full historical panel/port specification is not complete. |
| 984 (M55 summing stage) | Four-input summing helper in current M55 engine | Four-input summing kernel exists; do not confuse this M55 implementation ID with the 1974 brochure's listed modules. |
| 904A | Voltage-controlled low-pass filter | Four-pole 904A-inspired kernel exists with oversampling, nonlinear stages and calibrated/legacy coefficient paths; not circuit-exact. |
| 904B | Voltage-controlled high-pass filter | Not implemented as a separate production firmware module. |
| 914 | Fixed filter bank | Not implemented as a separate production firmware module. |
| 911 | Envelope generator | Dedicated stateful contour helper exists; production integration and historical control semantics must be checked against the exact branch/tests. |
| 911A | Dual trigger delay | Not implemented as a complete independent firmware module. |
| 902 | Voltage-controlled amplifier | Gain-law helper exists and is used by the renderer; not a full independently patchable 902 instance. |
| 995 | Attenuator | No complete independent patchable module implementation verified. |
| 994 | Dual multiples | No complete independent patchable module implementation verified. |
| 960 | Three-row sequential controller | Native 3×8-stage sequencer mode exists in firmware app integration. |
| 961 | Trigger/interface conversion | Not implemented as a complete independent module. |
| 962 | Sequential switch | No complete independent historical 962 module verified; 960 chain/stage behaviour must not be described as a complete 962. |
| 992 / 993 | Control-voltage / trigger routing panels | No complete independently patchable panel model verified. |
| LFO | Modern modulation source | LFO waveform/rate and pitch/amplitude modulation exist in engine/app paths; verify each port against current tests. |
| Keyboard / note control | FM-1 and MIDI note sources | Native 27-key input and source-aware event ownership are integrated in the firmware candidate. |
| Pattern sequencer | Modern FM-1 convenience | Native 16-pattern × 16-step sequencer is present in the firmware candidate. |
| Arpeggiator | Modern convenience | Native arp modes and note ownership are present; external MIDI clock sync remains outstanding. |
| FX | Modern convenience | Native drive, delay and reverb approximations exist; they are not bit-identical to WebPlayer effects. |
| VCA / output | Output gain path | Gain and output/master path exist; not a complete free-patchable bank of independent 902 modules. |

This table is a capability summary, not permission to advertise every historical module as implemented.

## 4. Oscillator system — 921 / 921A / 921B

**Historical behaviour**

- The standalone 921 is a voltage-controlled oscillator with simultaneous sine, sawtooth, triangle and rectangular outputs, plus selectable auxiliary waveforms.
- A 921A is a driver for associated 921B oscillators. It provides shared tuning/frequency and pulse-width control. Its pitch and width distribution uses rear connector/harness buses, not ordinary front-panel patch-cord outputs.
- The 921A has three summed frequency-CV inputs and two summed pulse-width-CV inputs. Its range switch selects a ±6-octave or ±12-semitone frequency span.
- A 921B has AC- and DC-coupled linear frequency-control inputs and a phase-lock synchronization input. The brochure describes linear/exponential FM, pulse-width modulation and phase-lock synchronisation.
- The 1974 complement shows six 921Bs, two 921As and one standalone 921.

**FM-1 firmware behaviour**

- The current renderer has three per-voice oscillator paths, with sine, triangle, saw and pulse waveforms.
- The extracted [921 waveform kernel](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_921.c) and [header](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_921.h) provide the waveform generator and band-limiting path. Caller-owned phase permits independent oscillator state.
- Per-oscillator pulse width can be modulated through `VCO1.PW`, `VCO2.PW` and `VCO3.PW` destinations; the firmware README records host regression coverage for LFO-to-PW.
- The three current VCO paths are not proof of the full historical 921A + six 921B bank, rear-bus distribution, all AC/DC input behaviours or phase-lock sync.

**JSON / code starting points**

- Patch examples: [PULSE VAR JSON](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/14-m55-disco-pulse-var.json), [SOLAR BRASS VAR JSON](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/15-m55-solar-brass-var.json), [all patch JSON](../patches/).
- DSP: [`m55_921.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_921.c), [`m55_921.h`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_921.h), [engine integration](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/m55_dsp.c).

**Open work:** explicit 921A driver model, full 921B instance count and bus topology, independent oscillator state and routing, sync/FM semantics, and tests for each historical input path.

## 5. Noise source — 903A

**Historical behaviour:** the 903A provides white and pink noise outputs.

**FM-1 firmware behaviour:** the canonical renderer contains white-noise generation and a Paul-Kellet-style pink-noise filter state. This is an engine source, not yet a complete independently patchable 903A panel with historically verified ports and levels.

**JSON / code starting points:** [patch JSON bank](../patches/), including the noise parameters and module membership in the patch files; [engine noise implementation](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/m55_dsp.c); [module model](../web/model.js).

**Open work:** exact output levels, independent source instances, complete port contract and graph routing tests.

## 6. Mixer — M55 984 four-input summing stage

**Historical/project distinction:** the current engine has an M55 module helper named 984. Do not assume that the 1974 System 55 brochure's module complement contains a 984 panel; it does not appear in the source-checked 1974 complement list. Keep the M55 implementation ID and historical attribution separate.

**FM-1 firmware behaviour:** `m55_984_process_sample()` sums four finite input samples and returns a finite result. The helper is deliberately small; it does not by itself establish a fully free-patchable mixer bank, channel gain controls, pan, headroom policy or arbitrary graph execution.

**JSON / code starting points:** [patch JSON bank](../patches/); [`m55_984.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_984.c), [`m55_984.h`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_984.h).

**Open work:** explicit channel ports and levels, graph integration, fan-in limits and tests. The owner's chosen graph direction is fully free patching with no hidden/normalled audio paths; see [Draft PR #134](https://github.com/d5vnphr62h-lang/moog55/pull/134).

## 7. Low-pass filter — 904A

**Historical behaviour:** the 904A is a voltage-controlled low-pass filter with variable regeneration from zero to oscillation. The 1974 brochure gives a 60–20,000 Hz range and three exponential control inputs.

**FM-1 firmware behaviour:** a dedicated four-pole 904A-inspired filter step exists. It retains the renderer's 2× oversampling, nonlinear stage saturation and calibrated (D5) and legacy coefficient paths. The implementation is an engineering reconstruction, not a component-exact circuit simulation. Its coefficient and cutoff limits are implementation details, not a claim that every historical electrical specification is reproduced.

**JSON / code starting points:** [patch JSON bank](../patches/), especially patches that include `VCF` and `EG.OUT → VCF.CV` cables; [`m55_904a.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_904a.c), [`m55_904a.h`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_904a.h), [DSP integration](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/m55_dsp.c).

**Open work:** separate module instance state, explicit typed cutoff CV inputs, full graph integration, audible patch tests and parity fixtures.

## 8. High-pass filter — 904B

**Historical behaviour:** the 904B is a voltage-controlled high-pass filter. The brochure gives 60–20,000 Hz and three exponential control inputs.

**FM-1 firmware behaviour:** no separate production 904B high-pass module is verified in the current firmware candidate. Do not alias the 904A low-pass kernel and call it a 904B.

**JSON / code starting points:** [patch JSON bank](../patches/) for current module/cable schema examples; [module model and validation](../web/model.js). There is no dedicated 904B firmware module JSON or production C kernel verified at this baseline.

**Open work:** source-checked topology, dedicated DSP, port/parameter contract, tests and explicit firmware integration.

## 9. Fixed filter bank — 914

**Historical behaviour:** the 914 is a fixed filter bank with 14 independently controlled bandwidth bands. The brochure describes half-octave divisions over its stated critical range.

**FM-1 firmware behaviour:** no separate production 914 filter-bank implementation is verified.

**JSON / code starting points:** [patch JSON bank](../patches/) for the canonical patch structure. No 914-specific firmware JSON or C module kernel is verified at this baseline.

**Open work:** source-level band frequencies and bandwidths, gain controls, summing behaviour, independent state, graph ports and tests.

## 10. Envelope generator — 911

**Historical behaviour**

The original 911 must not be reduced to a generic ADSR label. The original specification names:
- T1 — rise;
- T2 — initial decay;
- Esus — sustain level;
- T3 — final decay.

The contour rises to Emax when the external trigger switch closes, decays to Esus, remains there while the switch stays closed, then decays to zero when the switch opens. The separate 911 sheet states 10 ms–10 s for T1/T2/T3 and Emax = 5.5 V ±10%, with Esus from 0 to Emax. This is a switch-state/gate-style behaviour, not merely a one-sample trigger pulse.

**FM-1 firmware behaviour**

- A dedicated stateful `m55_911` helper exists in canonical C. It tracks IDLE, DELAY, ATTACK, DECAY, SUSTAIN and RELEASE, plus previous gate/trigger state.
- Its current parameter structure is `delay_s`, `attack_s`, `decay_s`, `sustain` and `release_s`, bounded to 0–10 seconds / 0–1 sustain.
- A rising gate starts a contour; a rising trigger retriggers while gate is high; gate-off enters release.
- This is a useful firmware contour implementation, but it is not yet a literal reproduction of the original 911's T1/T2/Esus/T3 panel vocabulary and voltage calibration. The current ADSR-like mapping must be treated as an explicit M55 reconstruction until the original contour mapping is completed and tested.
- The firmware candidate also has legacy EG and separate EG-A/EG-B concepts in the broader project history. Do not assume both independent envelopes are active in every firmware branch. Inspect the exact branch and tests before using them.

**JSON / code starting points**

- Patch examples: [PULSE VAR JSON](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/14-m55-disco-pulse-var.json) contains an `EG` module and an `EG.OUT → VCF.CV` cable; [SOLAR BRASS VAR JSON](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/15-m55-solar-brass-var.json) contains the same envelope-to-filter route plus LFO modulation; [patch JSON bank](../patches/).
- Firmware DSP: [`m55_911.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_911.c), [`m55_911.h`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_911.h).
- Integration: [`m55_dsp.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/m55_dsp.c), [`firmware/app/app.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/app.c).
- Historical source: [911 specification scan](https://modularsynthesis.com/moog/911/911%20Envelope%20Generator%20specifications.pdf).

**Open work:** confirm the exact production call path in the current candidate, document trigger/switch semantics, align parameters to the historic 911, and add C/JS/firmware parity plus gate/retrigger/release regression tests.

## 11. Dual Trigger Delay — 911A

**Historical behaviour:** two independently delayable switch-trigger channels, with concurrent or sequential operation and a stated 2 ms–10 s range.

**FM-1 firmware behaviour:** a complete independent 911A module with two channels and historical concurrent/sequential semantics is not verified. Do not describe a generic event delay or sequencer scheduler as a 911A.

**JSON / code starting points:** [patch JSON bank](../patches/) for trigger-related patch schema examples. No 911A-specific JSON definition or complete C module is verified at this baseline.

**Open work:** two-channel state model, switch-trigger semantics, timing accuracy, retrigger/cancel behaviour, port contract and tests.

## 12. Voltage-controlled amplifier — 902

**Historical behaviour:** the 902 is a voltage-controlled amplifier with selectable linear/exponential response, three control inputs and a stated 80 dB dynamic range.

**FM-1 firmware behaviour:** the canonical C source contains a gain-law helper: base gain × envelope × velocity, with modulation added, finite/range clamping and optional squaring for exponential response. This helper is used as part of the renderer's amplitude path. It is not yet a full independently instantiable, freely patchable set of 902 modules with the original panel's control-input semantics.

**JSON / code starting points:** [patch JSON bank](../patches/), where `VCA`/output parameters and envelope cables are represented; [`m55_902.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_902.c), [`m55_902.h`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_902.h), [DSP integration](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/m55_dsp.c).

**Open work:** independent instances, explicit control-input types, linear/exponential response calibration, 80 dB reference validation and graph tests.

## 13. Attenuator — 995

**Historical behaviour:** the 995 attenuates/scales audio and control signals. It is a real signal-processing utility, not a display-only control.

**FM-1 firmware behaviour:** no complete independent 995 module with its own ports/state is verified. Cable amount fields or parameter scaling must not be silently relabelled as a historical 995.

**JSON / code starting points:** [patch JSON bank](../patches/) for cable amount examples and [`web/model.js`](../web/model.js) for current cable/parameter mapping. No 995-specific firmware JSON or module kernel is verified.

**Open work:** bipolar/unipolar scaling, signal-domain rules, explicit input/output ports and tests.

## 14. Dual multiples — 994

**Historical behaviour:** a dual multiple distributes signals to multiple destinations. It must preserve the signal type and define fan-out behaviour.

**FM-1 firmware behaviour:** no complete independently patchable 994 module is verified. Existing graph fan-out or shared-source routing is not automatically a 994 implementation.

**JSON / code starting points:** [patch JSON bank](../patches/) and [`web/model.js`](../web/model.js) for current cable representation. No 994-specific firmware JSON or C module is verified.

**Open work:** two independent groups, fan-out limits, signal scope, load/connection semantics and tests.

## 15. Sequential Controller — 960

**Historical behaviour:** three independent programmable voltage rows, eight stages per row, an internal voltage-controlled clock, manual/voltage-controlled start and stop, and NORMAL/SKIP/STOP stage modes. The original 960 is a voltage sequencer, not just a note-pattern player.

**FM-1 firmware behaviour**

- Native Moog 960 mode exists in the firmware app integration as three rows × eight stages.
- The current M55 mode supports 2/4/8 V row ranges, NORMAL/SKIP/STOP stage modes and chaining of 8/16/24 stages.
- Row 1/2/3 supply pitch progression in chained operation; rows 2 and 3 also feed internal engine CV sources. Row 3 can optionally control step timing.
- The firmware scheduler is bounded and uses the platform clock. The current implementation is a digital reconstruction; do not claim a physical analog CV output. The FM-1 does not have a confirmed DC-coupled CV output in this project.
- Host simulator/CI coverage is described in the current [firmware README](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/README.md). Physical timing and output validation remain pending.

**JSON / code starting points:** [patch JSON bank](../patches/) — every patch contains `s960` stage/row metadata; [`firmware/app/s960_scheduler.h`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/s960_scheduler.h), [`firmware/app/app.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/app.c), [`web/transport.js`](../web/transport.js).

**Open work:** verify the complete original switch/clock/trigger semantics, source/destination graph integration, precise CV voltage calibration and parity with the WebPlayer.

## 16. Interface — 961

**Historical behaviour:** converts audio-level threshold events to voltage triggers and switch triggers to voltage triggers; also converts voltage triggers to switch triggers with variable switch-on time. Switch trigger and voltage trigger are distinct signal domains.

**FM-1 firmware behaviour:** a complete independent 961 converter with the historical thresholds and timing is not verified. Do not collapse all trigger types into a generic boolean or claim that a note event is a complete 961.

**JSON / code starting points:** [patch JSON bank](../patches/) for event/cable examples; [`web/model.js`](../web/model.js) for current signal type mapping. No 961-specific firmware JSON or C module is verified.

**Open work:** typed trigger/switch interfaces, thresholds, pulse/hold duration, conversion direction and regression tests.

## 17. Sequential Switch — 962

**Historical behaviour:** sequentially selects among up to three input signals and advances on external voltage trigger.

**FM-1 firmware behaviour:** a complete standalone 962 signal switch is not verified. The 960's 8/16/24-stage chain is not a substitute for the 962's signal-selection function.

**JSON / code starting points:** [patch JSON bank](../patches/) for current signal schema examples; [`web/model.js`](../web/model.js) for module and connection mapping. No dedicated 962 firmware JSON or C module is verified.

**Open work:** three input channels, output, trigger advance, reset and hold behaviour, and graph tests.

## 18. Routing panels — 992 and 993

**Historical behaviour**
- 992 switches/routs control voltages to the 904A and is not a general audio mixer.
- 993 routes two trigger signals to selected/all envelope generators and connects envelope outputs to associated amplifier control inputs.

**FM-1 firmware behaviour:** no complete independent 992/993 panel models with original routing/switch behaviour are verified. Hard-coded engine connections are not a substitute for user-editable panel routing.

**JSON / code starting points:** [patch JSON bank](../patches/) and [`web/model.js`](../web/model.js) for current cables and typed-signal mappings. No 992/993-specific firmware JSON or module kernels are verified.

**Open work:** switch state, permitted routes, panel configuration, trigger routing and validation.

## 19. Modern FM-1 / M55 modules and services

These are useful product features but must not be mislabelled as original System 55 modules.

### LFO

- Firmware renderer supports LFO waveform/rate and modulation paths, including pitch/amplitude and oscillator pulse-width modulation paths where enabled.
- WebPlayer model exposes LFO waveform, rate, PMD and AMD controls.
- JSON examples: [SOLAR BRASS VAR](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/15-m55-solar-brass-var.json) includes LFO-to-filter CV; [patch bank](../patches/).
- Code starting point: [`engine-c/m55_dsp.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/m55_dsp.c), [`web/model.js`](../web/model.js).
- Open: fully independent LFO instances and general-purpose port graph semantics.

### Keyboard and note control

- Native firmware handles the 27 physical piano keys and USB/BLE/TRS MIDI input with source-aware note ownership.
- The 952 controller helper is an M55 addition for mono priority/retrigger behaviour; it is not an original 1974 System 55 module.
- Code: [`m55_952_ctrl.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_952_ctrl.c), [`m55_952_ctrl.h`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/modules/m55_952_ctrl.h), [`firmware/app/app.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/app.c).
- The owner-approved default for `M55_952_MONO_RETRIG` is `LOW + ANY_NEW_KEY`; factory patches remain `M55_952_OFF`. Do not add `m55_952_ctrl` to a factory patch without the specified Gate 1 regression tests and explicit project approval.

### Pattern sequencer

- Firmware supports 16 patterns × 16 steps per patch, with tempo, rate, gate, swing, rests and accents; REC can record physical key and external MIDI note events.
- This is a modern FM-1 convenience, not the original 960.
- Code: [`firmware/app/app.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/app.c), [`firmware/README.md`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/README.md), [WebPlayer transport](../web/transport.js).
- JSON examples: [patch JSON bank](../patches/) (each patch carries pattern state).

### Arpeggiator

- Firmware supports UP, DOWN, INCL, EXCL, RAND, ORDER and REPEAT, 1–4 octaves, latch and timing settings, with source-aware note ownership.
- External MIDI clock synchronization remains outstanding.
- Code: [`firmware/app/app.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/app.c), [WebPlayer transport](../web/transport.js).
- JSON examples: [patch JSON bank](../patches/) (each patch carries arp state).

### FX

- Firmware has native drive, delay and reverb approximations, using bounded DSP state and an audio-thread queue.
- These are not bit-identical to the WebPlayer's WaveShaper/convolver path; document the audible/parameter differences and parity status before claiming equivalence.
- Code: [`engine-c/m55_dsp.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/engine-c/m55_dsp.c), [`firmware/app/app.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/app.c).
- JSON examples: [PULSE VAR](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/14-m55-disco-pulse-var.json), [SOLAR BRASS VAR](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/15-m55-solar-brass-var.json), [patch bank](../patches/).

## 20. Canonical patch JSON structure

The patch files currently use schema 1 and contain the following high-level fields:

- `schema`: patch format version;
- `id`, `name`: stable patch identity and display name;
- `origin`: `HISTORICAL`, `RECONSTRUCTION` or `INSPIRED`, plus sources and stated/reconstructed facts;
- `play`: intended play/use notes;
- `modules`: module IDs used by the patch;
- `params`: current patch parameter values;
- `cables`: source, destination, signal type and amount;
- `fx`: effects state;
- `macros`: four parameter bindings;
- `seq`: pattern-sequencer settings and pattern data;
- `s960`: Moog 960 row/stage data;
- `arp`: arpeggiator settings.

The exact schema and legal ports must be taken from the current validator and model implementation, not inferred from a single patch. Start with [`web/model.js`](../web/model.js) and [the patch bank](../patches/).

Known concrete examples:
- [PULSE VAR](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/14-m55-disco-pulse-var.json) — VCO1/VCO2, MIX, VCF, EG, VCA, FX, OUT and an EG-to-filter CV cable.
- [SOLAR BRASS VAR](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/patches/15-m55-solar-brass-var.json) — two VCOs, MIX, VCF, EG, LFO, VCA, FX, OUT; EG and LFO CV routes to the filter.
- Other existing patch filenames can be found directly in the [`patches/` directory](../patches/). Preserve original patch identity and provenance when creating variants.

## 21. Contributor checklist for a new module

Before coding:
- [ ] Confirm the historical source and whether the target is original System 55 or a modern M55 addition.
- [ ] Assign a stable module type ID and instance model.
- [ ] Define every parameter with unit, range, scaling, default and persistence behaviour.
- [ ] Define input/output ports, signal types, scope, fan-in/fan-out and trigger semantics.
- [ ] Link the canonical patch JSON examples that instantiate the module.
- [ ] Identify WebPlayer implementation and firmware implementation separately.
- [ ] Identify exact tests and current evidence level.

During implementation:
- [ ] Add/extend canonical C code in `engine-c/`.
- [ ] Add or align WebPlayer behaviour where in scope.
- [ ] Integrate through the existing canonical patch/graph contract; do not add decorative cables.
- [ ] Keep audio callback bounded and allocation-free.
- [ ] Add unit tests, cable insertion/removal tests, edge/retrigger tests and parity tests.
- [ ] Preserve old patches through explicit, versioned migration only.

Before PR:
- [ ] Update this document and the capability table.
- [ ] State exact branch/base/head SHA.
- [ ] List files changed and commands actually run.
- [ ] Include raw test results and distinguish host, target-build and hardware evidence.
- [ ] Record all unsupported behaviour and known deviations.
- [ ] Keep PR Draft until reviewed; do not merge or flash.

## 22. Primary historical sources

- Bob Moog Foundation, [Moog Synthesizer 55 brochure (1974)](https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf), pp. 2–5.
- Bob Moog Foundation, [921A Driver / 921B VCO sheet (1974)](https://moogfoundation.org/wp-content/uploads/1974-921A-1.pdf).
- R. A. Moog Co., [Model 911 Envelope Control Voltage Generator specifications](https://modularsynthesis.com/moog/911/911%20Envelope%20Generator%20specifications.pdf).
- Repository source catalogue: [`docs/SYSTEM55_1974_CATALOG.md`](SYSTEM55_1974_CATALOG.md).

This document is an engineering onboarding reference. It is not a claim that every module in the original System 55 is already implemented in the M55 firmware.
