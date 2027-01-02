# M55 Patch Matrix Phase 2 — route coverage audit

Date: 2027-01-02  
Status: source-level audit; no firmware behavior changed  
Base: `feature/m55-patch-matrix-phase1-2027-01-02` at `d486be09f8c4175ca8187901fc26bea29941cacf`  
Related: PR #216 (control-map proposal), PR #218 (Phase 1 read-only Matrix)

## Executive result

Phase 2 ADD/REMOVE is **not ready for implementation or hardware packaging**.

The existing editor API validates tuple compatibility, amount bounds, duplicates and cable capacity. That is necessary but not sufficient: `m55_cable_compatible()` accepts route tuples that do not have the signal semantics their labels imply, and the existing renderer tests cover representative routes rather than every candidate tuple.

This branch records the route-safety gate only. It does not change `m55_dsp.c`, `m55_patch_editor.c`, `app.c`, patch data, persistence or firmware versioning.

## Compatibility families found

The canonical compatibility function in `engine-c/m55_dsp.c` defines:

| Signal | Sources / destinations accepted | Phase 2 disposition |
|---|---|---|
| AUDIO | VCO1/2/3, NOISE, VCF OUT → VCO1/2/3 LIN FM, VCF CUTOFF, VCA GAIN | Candidate family; each exact tuple needs an effect-level regression |
| CV | LFO, EG1/EG2, VCO1/2/3, VCF OUT, EXT1/2 → VCO 1V/OCT, PWM, VCF CUTOFF, VCA GAIN; special source set → LFO RATE | Candidate family; each exact tuple needs an effect-level regression |
| GATE | LFO, EG1, TRIG1 → VCF CUTOFF, VCA GAIN, LFO RATE | Exclude: current renderer treats these as scalar modulation, not explicit gate-hold semantics |
| TRIGGER | VCO1 → VCO2 SYNC; VCO1/2 → VCO3 SYNC; also LFO, EG1, TRIG1 → VCF CUTOFF, VCA GAIN, LFO RATE | Keep only the three dedicated VCO SYNC tuples as candidates; exclude non-SYNC routes until semantics are specified and tested |

The compatibility predicate must not be used as the UI allowlist without the additional renderer coverage gate.

## Renderer and test evidence

Source inspection confirms these production paths:

- VCO 1V/OCT, linear FM and PWM destinations are handled in the per-voice modulation path.
- VCF CUTOFF and VCA GAIN are handled in the per-voice destination path.
- LFO RATE has a separate global modulation path.
- VCO2/VCO3 SYNC have dedicated oscillator synchronization handling.

Existing regression evidence includes:
- EG1 CV → VCF CUTOFF and EG2 CV → VCA GAIN in the dual-911 engine test.
- EG1 CV → LFO RATE in the LFO feedback/patch queue test.
- VCO1 AUDIO → VCO3 linear FM and VCO1 TRIGGER → VCO2 SYNC in the vertical-slice route tests.
- Compatibility checks for selected VCO sync tuples and selected CV/PWM tuples.
- Editor tests for invalid tuples, duplicates, amount bounds, update/remove, capacity and byte-for-byte failure atomicity.

This is representative coverage, not exhaustive coverage of every accepted AUDIO/CV tuple. Do not mark the entire AUDIO or CV family as production-proven based on these tests.

## Required next test work

Before enabling an exact tuple in the Matrix:

1. Generate a deterministic inventory of every tuple accepted by `m55_cable_compatible()`.
2. Assign each tuple a renderer path: per-voice pitch, FM, PWM, filter cutoff, VCA gain, global LFO rate, or dedicated oscillator sync.
3. Add a paired baseline/route render test that proves the intended destination changes and unrelated destinations remain unaffected.
4. Add negative tests for rejected tuples and verify the patch remains byte-identical after rejection.
5. Keep GATE and non-SYNC TRIGGER tuples out of the Phase 2 UI until signal semantics are explicitly defined and covered by tests.
6. Re-run the exact-head host, target, persistence, release-gate and FM1Kit checks after implementation.

## Transaction rules retained

Phase 2 implementation, once the owner-approved control mapping is available, must:

- Start every operation from `m55_patch_t candidate = ui_patch`.
- Build the cable tuple only from the vetted allowlist.
- Use `m55_patch_editor_add_cable()` / `m55_patch_editor_remove_cable()` on the candidate.
- Commit only on success through `commit_ui_patch()`.
- Leave `ui_patch`, queued audio state and persistence untouched on any failure.
- Invalidate the pending confirmation if row, operation or candidate tuple changes.
- Preserve the Phase 1 branch and its read-only acceptance baseline.

## Control-map dependency

PR #216 explicitly labels the proposed K1 source / K2 destination / K3 amount / K4 signal and two-press SEL confirmation mapping as **owner approval required**. The PR states that implementation must not start until the exact physical-control mapping is approved. This audit therefore does not implement Phase 2 UI actions or infer approval from the existence of PR #218.

## Decision

- Phase 1 remains the read-only Patch Matrix candidate.
- Phase 2 route-safety work is limited to the exact tuple inventory and effect-level regression coverage.
- No merge, firmware flash, release or change to the product version is performed by this branch.
