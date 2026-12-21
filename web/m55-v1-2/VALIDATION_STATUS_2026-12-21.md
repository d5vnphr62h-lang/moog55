# M55 v1.2 validator validation status — 2026-12-21

Scope: isolated validator branch and host-only tests. No firmware or hardware validation.

## Isolated CI run 1

- Workflow run: 50817169555
- Commit: `a9f9d0aaeb771a53f5ef500248c21b6ebd1a4c04`
- Result: failed, 64 passed / 1 failed / 1 TODO.
- The only failure was the deliberately failing Node.js `test.todo` for unresolved `switchId` registry resolution. Node's test runner reports this as a failed test and exits non-zero; it is not an implementation regression in the accepted scope.

## Isolated CI run 2

- Workflow run: 50817266900
- Commit: `b567d628cc5e6c6a3f04ab0e3ff87cb1c609a5d1`
- Result: failed, 65 passed / 1 failed / 0 TODO.
- A2-1 supplied an explicit `undefined` property for a module type and expected the later module-schema diagnostic. Strict JSON-only correctly rejects that non-JSON value before module-schema validation. The test expectation was split into missing, wrong JSON type, and explicit-undefined cases.

## Isolated CI run 3

- Workflow run: 50817520004
- Tested commit: `041a07d98325747f4f0a1490e119ddcb8d16a8a8`
- Result: **PASS — 68 tests, 68 passed, 0 failed, 0 TODO.**
- The passing set includes base v1.2 fixtures, combined negative tests, A2-1 through A2-5, Strict JSON prototype/accessor/array checks, and engineTarget symbol/direction checks.

## Interpretation and limitations

This establishes the listed Node.js validator tests on the isolated branch. It does not establish route-to-engine compatibility, graph compilation into `m55_patch_t`, firmware integration, or hardware behavior. Unknown but truthy `switchId` values are still accepted and are characterized as an explicit gap. No firmware or hardware validation is claimed.
