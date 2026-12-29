# 2026-12-21 Claude: Four Bounded A2 Corrections (Branch `claude/m55-v1-2-a2-corrections-2026-12-21`)

Base: #118 HEAD `80d80f7`, with my negative-test branch on top (`a18dbc7`). Only `web/m55-v1-2/` and `feedback/` changed. No changes to main, firmware, DSP, factory presets or storage contracts.

| Group | Correction | File | Result (🟢 executed, Node v22) |
|---|---|---|---|
| A2-1 | Module type/port name must be its own registry key; targeted error message | `a2/a2_1_prototype_keys.test.mjs` | 5/5, exit 0 (original: 2 failures) |
| A2-2 | Enforce `maxPatchBytes` using UTF-8 bytes of JSON form; boundary and +1 | `a2/a2_2_patch_bytes.test.mjs` | 6/6, exit 0 (original: 4 failures) |
| A2-3 | Reject NaN/Infinity/-Infinity in params, with parameter name | `a2/a2_3_nonfinite_params.test.mjs` | 6/6, exit 0 (original: 2 failures) |
| A2-4 | Reject coupling on a port without coupling | `a2/a2_4_coupling.test.mjs` | 7/7, exit 0 (original: 2 failures) |
| Base | 7 existing tests (Classic Lead, Popcorn Study, …) | `m55_v1_2_tests.mjs` | 7/7, exit 0 |
| Negative | 6 previous negative tests + 2 `todo` | `m55_v1_2_negative_tests.mjs` | 6 pass, 2 todo, exit 0 |

Intentionally untouched/open: `switchId` against real switches (registry has none), 921B as a modulation source (separate architecture decision; audio → CV remains prohibited), non-numeric params, nested params, per-port aggregation, historical module inventory (984, CP3A-M, 994/995, 992/993).

Not done: no hardware test, no CI, and `tests/run_all.sh` was not changed (the m55-v1-2 tests are not yet included there).
