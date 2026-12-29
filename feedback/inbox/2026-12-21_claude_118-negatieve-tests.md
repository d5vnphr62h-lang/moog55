# 2026-12-21 Claude: Negative Test Set for #118 Reviewed

Context: a pasted negative test set (from another AI) for A2. It runs against its own mock validator (`validateCandidatePatch`), not against `validatePatchV1_2`.

## Findings

- 🟢 Pasted set against its own mock: 3 of 4 pass; test 4 (SWITCH_ROUTE) fails. Cause: the test route uses an `in` port as a source, so the mock stops earlier with `invalid_port_dir`.
- 🟢 Against the real validator, #118 already rejects AUDIO→CV (`signal mismatch`) and two CV sources on one input (`input aggregation limit exceeded`). These are therefore not gaps; they are now pinned by tests.
- 🟢 Actual gaps (6, marked `todo` in `web/m55-v1-2/m55_v1_2_negative_tests.mjs`): prototype keys as types (`constructor` is only incidentally rejected with "invalid UI tier"), `maxPatchBytes` not checked, NaN in params, coupling on a port without coupling, `switchId` only checked for truthiness (registry has no switches), VCO output cannot be modelled as a modulation source.
- The "missing LFO" point in the plan is too broad: on the System 55 a 921B can be used at low frequency as an LFO (❓ sources not rechecked). The actual model gap is that 921B outputs are AUDIO-only, making this use impossible. A separate `LFO` module would be a software extension and must be labelled as such.

## Executed

`node --test web/m55-v1-2/m55_v1_2_tests.mjs web/m55-v1-2/m55_v1_2_negative_tests.mjs` → exit 0 (7 base + 6 pass + 6 todo). Nothing tested on hardware. `main` unchanged.
