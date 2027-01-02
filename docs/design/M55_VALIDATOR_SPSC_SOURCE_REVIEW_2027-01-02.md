# Validator/SPSC source review — 2027-01-02

**Branch:** `proposal/m55-validator-spsc-2027-01-02`  
**Main baseline (unchanged):** `d9aaad41b8e04cef414bef512988ea83ebb64688`  
**Scope:** source implementation and review only; no release-gate or checklist change.

## Source commits

- `engine-c/m55_val_report.h` — added in commit `3291424600667b0f4acba4c9e83fdf8bdf81e058`.
- `engine-c/m55_val_patch_validate.c` — added in commit `98e64e9660d8254a853018aa264031d2eecc2693`.
- `engine-c/test_m55_val_tsan.c` — updated in commit `99815068a68fa9037b3fc5976c4beaf71c13f28f`.

The earlier Gemini test candidate remains preserved in its prior history. The current branch test is a subsequent joint-review revision and should not be attributed as an unmodified Gemini source.

## Implemented review corrections

1. Bounded evidence storage is `char evidence_id[M55_VAL_EVIDENCE_ID_CAP]`, with capacity 64 and bounded NUL-termination validation for renderer-verified routes.
2. Structural validation precedes registry calls. It checks counts, budget, base-prefix equality, enabled state, finite/ranged amounts, enum bounds and the canonical `m55_cable_compatible()` function.
3. Registry lookups are collected before policy decisions. Invalid state and unknown flags fail closed.
4. Policy decisions are applied in the owner-approved global order: invalid registry data, BLOCKED, strict FEEDBACK, strict GATE/TRIGGER, experimental opt-in, then evidence.
5. The route mask contains only the three approved policy bits. EXT DSP/C divergence is reported separately.
6. Report consistency checks known errors/mask bits, count/budget relationships, cleanup semantics and failing-index bounds. The formatter does not rewrite report values.
7. TSan diagnostic atomics are all explicitly initialized. Post-join checks use producer/consumer completion, accepted/consumed totals and queue head/tail equality.
8. The TSan UI-patch comparison is field-wise across the defined patch members; it does not compare struct padding.

## Source-review limitations / follow-up

- The TSan fixture uses an empty base and zero-cable candidate. This intentionally isolates the production SPSC queue and commit path; it does **not** exercise registry lookup, evidence validation or route-policy branches. Those require separate functional validator tests.
- The status-line formatter reports the compile-time maximum budget (4), not the per-policy effective budget. This is diagnostic display semantics only; report calculations use the policy budget. If the owner wants the effective budget shown, that requires a separately approved report/API adjustment.
- A process-level timeout remains a harness responsibility. Use a bounded timeout around the executable in a real test environment.
- Source presence is not compile evidence. All warnings, sanitizer output and exit statuses must be captured verbatim.

## Execution status

A local clone attempt failed because the execution container could not resolve/reach `github.com` (`Could not resolve host: github.com`). Consequently, the exact branch sources could not be staged in the local compiler environment during this pass.

- C11 compile: **NOT RUN**.
- TSan execution: **NOT RUN**.
- Raw compiler/TSan logs: **NOT AVAILABLE**.
- H3: **NOT VERIFIED**.

## Protected state

No changes were made to main. The three release checklists remain untouched:

- `im_07cc0fa519881dba`
- `im_60f61a26e958ae43`
- `im_7598ba05f5484275`

No gate is marked passed. No firmware operation, persistent-bank write, merge or PR creation was performed.
