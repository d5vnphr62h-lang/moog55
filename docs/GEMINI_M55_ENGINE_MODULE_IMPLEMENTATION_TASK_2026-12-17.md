# Gemini implementation task — M55 Pocket firmware engine and System 55 modules

Task: IMPLEMENT CODE, not another architecture review.
Baseline repository: main at c3022e439960c034402b286f2f839b9f153a6062.
Output: Git branch/PR if available. If not, create M55_Pocket_Engine_Implementation.zip with the complete project folder, source, headers, tests, build script and report. Do not return isolated snippets.

## 1. Assignment

Build the next concrete, compilable increment of the M55 Pocket C firmware engine: a modular System 55-inspired synthesizer core in C11, designed to sit behind a small FM-1 platform adapter.

Use the actual repository source files as baseline. Do not invent current APIs or claim to have tested anything you did not run. If you cannot access GitHub, state that immediately and work only from the files provided in this task. Ask for the missing source files only if absolutely necessary; do not replace implementation with another general concept paper.

## 2. Existing baseline — preserve

- engine-c/m55_dsp.c and engine-c/m55_dsp.h: active C-engine v2 candidate.
- dsp-c/: frozen reference v0.3.1. DO NOT EDIT.
- web/m55-worklet.js and web/transport.js: current JS behavior reference.
- patches/*.json: 13 existing patches and their identity/provenance.
- docs/FM1_VS_M55_MAPPING.md, docs/SYSTEM55_FIDELITY.md, docs/SYSTEM55_GAP.md, ROADMAP.md: current requirements and known limitations.
- Existing host, regression and parity tests must remain valid.

Do not delete, rename, rewrite or silently alter the 13 patches. Do not silently change the current C ABI. Any ABI change must be versioned and accompanied by migration tests.

## 3. FM-1 target constraints

- 240×240 logical display; landscape-first FM-1 panel layout.
- Exactly 27 musical keys F3–G5 (MIDI 53–79). Keys remain musical input, never menu navigation.
- Hardware inventory: 7 encoder-detent inputs plus separate MASTER potentiometer; 12 function buttons plus OCT−/OCT+ controls as described in platform documentation. Do not call this eight encoder-detent inputs.
- Internal memory only; no SD-card dependency.
- Synthesis core independent of display, hardware input, storage, USB/BLE and operating system.
- Browser player, iOS/AUv3 and physical firmware are separate adapters. Do not claim compatibility without target-specific builds/tests.
- Do not flash hardware.

## 4. Implement the module layer

Create a clean, typed module API and implement separate C units. Historical module behavior must remain distinct from digital FM-1 extras.

### A. 921A / 921B oscillator bank
- Model 921A control/master oscillator and 921B audio oscillator as distinct roles.
- Three independently configurable 921B voices as the current baseline, with a design extensible to a larger bank.
- Sine, triangle, sawtooth and pulse; pulse width.
- Calibrated 1 V/octave CV.
- Linear FM and exponential FM as distinct input types/behaviors.
- Hard sync/reset with deterministic edge handling.
- Frequency range, clipping and aliasing behavior documented and tested.
- Label this as a documented digital model, not circuit-level historical accuracy.

### B. 903A noise and 984 mixer
- White and pink noise.
- Per-input level, polarity where supported, sum headroom and deterministic seed for tests.
- Three VCO inputs plus noise minimum; fixed-size input capacity, no heap allocation.

### C. 904A filter and 902 VCA
- 904A: four-pole ladder-style low-pass, resonance/self-oscillation, cutoff CV and keyboard tracking as separately controlled inputs.
- 902: linear and exponential response modes, explicit control input and output limits.
- Numeric tests for frequency response, stability, resonance, DC behavior and clipping.

### D. 911 envelope generator
- Do not reduce the 911 to a generic ADSR and call it historically faithful.
- Implement separately configurable initial delay/rise, attack/initial rise, decay, sustain and final decay/release stages according to available System 55 documentation. If exact nomenclature or timings cannot be sourced, label behavior an approximation and expose the model choice in code/docs.
- Gate and trigger are separate inputs. Retrigger behavior explicit and tested.
- Support at least two independent EG lanes per voice so filter and VCA are not forced to share one contour.

### E. 950 keyboard and signal interface
- MIDI note 53–79 mapping, note-on/off, velocity, pitch bend and glide.
- CV, Gate and Trigger are distinct signal types.
- Cable validation rejects incompatible source/destination types.
- Voice allocation must not steal a held voice while a releasing voice is available; regression test it.

### F. 960 / 962 / 961 sequencer boundary
Do not collapse the Moog 960 into the FM-1 16-step Pattern Sequencer.
- Define separate 960 three-row sequencer model (8 stages per row), row modes NORMAL/SKIP/STOP, independent pitch/CV and trigger outputs.
- Define 962 sequential-switch behavior as a separate unit that can chain rows/stages.
- Define 961 trigger conversion as a separate module/adapter boundary; do not pretend external clock/shift is implemented if only specified.
- Implement deterministic host-side stepping and tests for row progression, skip, stop, chain, reset and trigger timing.
- Keep FM-1 Pattern SEQ / ARP separate. If full transport port is too large, define stable interfaces and clearly mark unimplemented methods.

## 5. Real-time / embedded rules

- C11, fixed-size memory, no malloc/calloc/realloc/free in render or event paths.
- No blocking I/O, filesystem, logging, locks or unbounded loops in audio callback.
- Explicit producer/consumer ownership for queues; document SPSC assumptions and overflow.
- Separate control/event thread from audio render; bounded queues and explicit sample-accurate or block-accurate event policy.
- Avoid unbounded libm dependencies in embedded path. If approximations/LUTs are introduced, measure maximum and RMS error against host libm and document trade-offs.
- Current repository documentation contains conflicting historical notes about block size. Do not hard-code an assumed 128-frame block. Make render accept arbitrary bounded frame counts and isolate platform block size in adapter. Verify upstream SDK value from source if accessible.
- Configurable sample rate; tests at 44.1 kHz and 48 kHz.
- Report structure sizes, static RAM estimates, worst-case operation counts and unverified SoC assumptions.

## 6. Public API and suggested source layout

Provide coherent API equivalents to:
- m55_core_init()
- m55_core_process()
- m55_core_push_event()
- m55_core_set_patch()
- m55_module_reset()
- m55_module_process()
- typed module-port and cable descriptors.

Avoid one giant monolithic source file. Suggested layout:
include/m55_core.h
include/m55_module.h
include/m55_signal.h
include/modules/m55_921.h, m55_903a.h, m55_984.h, m55_904a.h, m55_902.h, m55_911.h, m55_950.h, m55_960.h, m55_962.h, m55_961.h
src/m55_core.c
src/m55_graph.c
src/modules/*.c
tests/test_*.c
tests/run_all.sh
README.md
IMPLEMENTATION_REPORT.md
MODULE_FIDELITY_MATRIX.md
LICENSE_PROVENANCE.md

Adapt names if needed, but retain module separation and one documented public API.

## 7. Acceptance tests

A deliverable is incomplete unless:
1. Compiles with a documented C11 host compiler command.
2. All tests run from one script and return nonzero on failure.
3. No test relies on manual listening alone.
4. Oscillator tests cover waveform, tuning, PWM, FM, sync, Nyquist edge cases and finite output.
5. Filter tests cover measured cutoff, resonance, stability, DC and finite output.
6. 911 tests cover every stage, gate/trigger distinction, retrigger, multiple EG lanes and release.
7. Mixer/noise tests cover deterministic output and level/headroom.
8. CV/Gate/Trigger compatibility and cable connect/disconnect are tested.
9. Voice-steal regression covers held vs releasing voices.
10. 960/962/961 tests cover implemented behavior and explicitly mark unavailable external-clock behavior.
11. Existing 13 patch files remain unchanged; provide patch-load compatibility test or migration tool.
12. Run sanitizers if available; report exact results.
13. Include benchmark: sample rate, frame count, voice count, CPU/time method and host CPU. Never extrapolate host results to FM-1 SoC.

Report each item PASS / FAIL / NOT RUN, with command, output summary and source/test path.

## 8. Provenance and licensing

- Do not copy GPL-3.0-only RemoteFM1 code into MPL-2.0 core.
- Do not enable Ableton Link.
- Do not copy proprietary SDK binaries or undocumented firmware code.
- Preserve upstream copyright/license notices.
- For every new dependency or copied fragment, identify origin, exact version/commit, license and modified status.
- If provenance is unclear, write original code rather than copying.
- Do not add/change root LICENSE or relicense existing files.
- Distinguish published-manual behavior from model assumptions.

## 9. Required deliverables

Complete compilable source tree; README with build/test/API/limitations; IMPLEMENTATION_REPORT with modules, assumptions, tests and benchmark; MODULE_FIDELITY_MATRIX with ports/controls/behavior/evidence/approximations/gaps; LICENSE_PROVENANCE with exact origin/license of dependencies and reused fragments.

If repository write access is unavailable, create M55_Pocket_Engine_Implementation.zip containing the complete project folder. No external links as substitutes.

## 10. Honesty rule and priority

Mark anything not inspected, built, tested or hardware-verified as NOT VERIFIED / NOT RUN. Separate VERIFIED, INFERRED, APPROXIMATION and NOT VERIFIED.

Priority is a small genuinely compilable module engine with tests, not an impressive unbuildable code dump. If the entire list is too large, complete A–E first and make F a separately compilable transport slice or a clearly specified next increment.