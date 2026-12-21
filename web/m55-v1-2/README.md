# M55 Architecture v1.2 — isolated A+C simulator prototype

Status: implementation proposal / simulator-only prototype. This folder is intentionally standalone.

## Files
- `m55_v1_2_schema.mjs`: module registry, route contracts and validator.
- `m55_v1_2_fixtures.mjs`: three original System 55-inspired reference fixtures.
- `m55_v1_2_ui_240.mjs`: isolated 240×240 HOME/PATCH canvas renderer.
- `m55_v1_2_tests.mjs`: existing Node.js built-in prototype test suite.
- `m55_v1_2_921b_baseline.test.mjs`: regression tests that pin the current 921B registry and validator behavior.
- `m55_v1_2_921b_candidate.test.mjs`: target-contract tests for a proposed historical 921B correction.
- `m55_v1_2_921b_patch_harness.mjs`: applies a supplied patch to a temporary schema copy and runs candidate tests without changing repository files.

## Run tests
Requires Node.js with native ES module and `node:test` support:

```sh
node --test web/m55-v1-2/m55_v1_2_tests.mjs web/m55-v1-2/m55_v1_2_921b_baseline.test.mjs
```

To validate a candidate 921B diff without applying it to the working tree, run:

```sh
node web/m55-v1-2/m55_v1_2_921b_patch_harness.mjs /path/to/921b.patch
```

The candidate test expects four AUDIO waveform outputs (sine, triangle, rectangular/pulse, sawtooth) and both documented linear-FM input modes. It intentionally does not decide the sync signal type or remove the exponential-FM port; those require a separate evidence-backed contract decision.

## Important boundaries
- Does not import or modify the existing DSP engine.
- Does not modify `web/fm1link.js`, existing LCD/UI scripts, firmware, factory presets, licenses, or storage.
- The 960 sequencer, 921A driver functions, 921B sync/DC-linear-FM and several historical modules remain marked planned.
- The renderer is a test harness component, not yet wired into the production webplayer entrypoint.
- Simulator limits are not hardware limits.
- A green test suite validates only this isolated JavaScript prototype, not physical FM-1 behavior or DSP parity.

## Known v1.2 prototype limitations
- AUDIO cycle validation is conservative and graph-level; it is not a full domain-aware runtime safety proof.
- CV cycle semantics and bounded feedback are warnings / future work.
- SWITCH_ROUTE is schema-checked but switch-panel behavior is not yet simulated.
- Driver links for 921A/921B need a richer instance-level contract before implementation.
- HOME uses a compact overview; PATCH lists port-to-port route endpoints. Interactive cable editing is the next C-stage increment.
