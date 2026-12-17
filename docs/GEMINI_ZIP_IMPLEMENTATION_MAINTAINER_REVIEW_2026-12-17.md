# Gemini M55 Pocket implementation — maintainer review

Date: 2026-12-17
Reviewed input: user-supplied M55_Pocket_Engine_Implementation.zip
Repository baseline: main at c3022e439960c034402b286f2f839b9f153a6062
Review status: source inspected; supplied host tests executed successfully; no FM-1 target build or hardware test.

## Executive result

The candidate is a substantial modular C11 prototype and its five supplied test programs pass. It is not ready for firmware integration. The most serious verified issue is repeated allocation in the audio processing path: m55_core_process() calls module constructors, frees only each temporary module state pointer, and then redirects the temporary state pointer to the core-owned state. Constructor-allocated frame buffers are therefore leaked on every audio block. The core also does not process a real patch graph, does not correctly implement sample-offset event timing, and has a non-atomic queue despite claiming SPSC concurrency.

## Validation performed

Command:
```sh
bash tests/run_all.sh
```
Result: exit 0; all five test programs passed:
- test_osc_921
- test_filter_vca
- test_env_911
- test_mixer_graph_950
- test_seq_960_962_961

This is host test evidence only. The tests do not establish realtime safety, target performance, analog fidelity, complete polyphony, or FM-1 compatibility.

## Findings

### F-01 — Critical: per-block heap allocations and leaked buffers
File: `src/m55_core.c`, around lines 216–263.
The render function calls `m55_921_create`, `m55_903a_create`, `m55_984_create`, `m55_904a_create`, `m55_911_create`, and `m55_902_create` for every block. Each constructor allocates module state and frame buffers. The code frees only `tmp_*.state`, then overwrites that pointer with a pointer into `core`. The constructor-created port/frame arrays are not released. This causes unbounded heap activity and leaks in the audio callback. Required: initialize stable module views once outside render, allocate all buffers once in init (or statically), and make render allocation-free.

### F-02 — High: event queue is not thread-safe SPSC
Files: `include/m55_core.h`, `src/m55_core.c`.
Producer/consumer indices are ordinary `uint32_t` values. No atomics or documented critical-section ownership protect concurrent access. A comment calling this SPSC is not a synchronization implementation. Required: use lock-free atomics supported by the target/compiler or a platform adapter with a rigorously specified bounded handoff. Document memory ordering and overflow behavior.

### F-03 — High: sample offsets are ignored
Files: `include/m55_core.h`, `src/m55_core.c`.
Events contain `sample_offset`, but the queue drain applies every event before rendering the block. The requested intra-block timing is discarded. Required: validate offsets, preserve event order, and apply events at the correct sample boundary, including deterministic handling of late/out-of-range events.

### F-04 — High: graph API is metadata only; renderer uses hard-coded chain
Files: `src/m55_graph.c`, `src/m55_core.c`.
The graph can register and disconnect cable records, but the renderer never traverses cables or routes port buffers from the graph. The core uses a fixed 950 → 921 → 903A → 984 → 904A → 911 → 902 path. Module registration is not populated into `core->modules` in the shown init path. Required: either implement graph execution with bounded topology and cycle policy, or clearly label the graph as editor metadata and do not claim modular runtime routing.

### F-05 — High: polyphonic voice reduction
File: `src/m55_core.c`, around lines 203–214.
The render loop scans held voices and overwrites one `pitch_v`; the last held voice wins. A single pitch CV is sent to the oscillator path. This is not a polyphonic mix. The implementation report does not disclose this reduction. The current repository contract calls for up to eight voices; the ZIP implementation must be reconciled with that contract before integration.

### F-06 — High: event queue overflow counter also races
File: `src/m55_core.c`.
`dropped_events` is incremented by the producer and may be read elsewhere without synchronization. Include it in the concurrency contract or make it safely observable.

### F-07 — Medium: incomplete pointer and state validation
File: `src/m55_core.c`.
`m55_core_process` validates core and frame count but does not validate output pointers as a pair or explicitly prove every module buffer is initialized for the requested frame count. Partial init failure paths also return without a complete rollback. Required: define null-output semantics, track initialized resources, and clean up transactionally.

### F-08 — Medium: 961 external clock remains unimplemented
The report correctly discloses `m55_961_step_external_clock()` as not implemented. Do not mark the 961 as fully implemented; classify it as partial until external clock/shift semantics and tests exist.

### F-09 — Medium: performance and approximation claims need measurements
Polynomial `sin`/`exp2`, ladder filter saturation, pink-noise filter and VCA curve are documented approximations. The supplied bench file is not a target benchmark. Add error sweeps against reference functions, output spectra/response checks where appropriate, and per-module worst-case cycle or time measurements on the intended target. Do not infer SoC performance from desktop tests.

### F-10 — Medium: compatibility/provenance remains unverified
The ZIP says it was built without direct access to the live repository and did not inspect the 13 patches or frozen `dsp-c/v0.3.1`. Its license note is a declaration, not a full file/dependency provenance audit. Compare against current main and every dependency before copying code into the product core. Preserve the existing MPL policy and upstream notices.

## Integration direction

1. Keep this ZIP as a review candidate; do not overwrite main or frozen dsp-c.
2. Fix F-01 first; rerun tests with ASan/LSan where available.
3. Specify and implement the event queue memory model and sample-offset semantics.
4. Decide whether the graph is a real DSP runtime or editor-only metadata. Do not conflate the two.
5. Restore true per-voice audio paths and validate 8-voice resource limits.
6. Reconcile Gemini's 911/902/984 implementations with PRs #26–#28 and select one stable module contract.
7. Only then add the candidate to a firmware adapter proof-of-build. No flashing until stock backup and recovery are proven.

## Current related work

- PR #26: independent 911 contour module prototype.
- PR #27: independent 984 four-input mixer prototype.
- PR #28: 902 VCA plus 911–902–984 composition harness.
All remain separate draft work. Do not merge automatically. The 911 and 984 sources are repeated in PR #28 to make that branch self-contained; they are not intended as competing copies to merge simultaneously.

## Evidence boundary

Verified: ZIP contents inspected; supplied host test suite passes; source-level findings F-01 through F-08 are visible in the cited files/logic.
Not verified: FM-1 target build, SoC callback timing, hardware I/O, firmware update/recovery, BLE/USB/MIDI, patch compatibility with the 13 repository patches, analog circuit accuracy, licensing clearance for every transitive dependency.


## Follow-up validation of independent module PRs #26–#28

The supplemental standalone tests were executed locally after preparing the Gemini handoff bundle:
- PR #26 911 envelope test: PASS after correcting strict-warning formatting in the handoff copy; source logic unchanged.
- PR #27 984 mixer test: PASS.
- PR #28 902 VCA test: PASS.
- PR #28 911–902–984 chain test: initially FAILED because the first-sample expected value (<0.01) contradicted the test's own setup. With 1 kHz sample rate and 10 ms linear rise, the first 911 output is 0.1; the VCA path contributes 0.08 and the second contour path contributes 0.03, so the expected sum is 0.11. The assertion has been corrected to check 0.11 within tolerance in PR #28 (latest commit c7f391bdcd608cc39881043091ddc7a93753acc0). The four standalone tests now pass.

This test correction is a real defect found in our own integration harness, not in Gemini's ZIP. The PR #26/#27/#28 modules remain unmerged prototypes and do not prove target firmware behavior.
