# Proposed ADR — M55 Validator Framework as a release-critical core capability

- Date: 2027-01-02
- Status: **PROPOSED — Control Room accepts the architectural priority in principle; normative contract and enforcement are not yet accepted.**
- Origin: M55 Patch Workshop
- Repository: `d5vnphr62h-lang/moog55`
- Technical integration basis: PR #237, `74abe4b73c58dd622b6430955b4c67f13d79c2ba`
- Tier P base: PR #230, `a70bbce13783e426b12ab8bcef665de91ff50eda`

## 1. Decision requested

Treat the M55 Validator Framework as a release-critical architecture priority in development. It is not yet mandatory on `main` and this proposal does not authorize a merge, firmware/bank change, flash, release, or licence change.

The proposed five-layer ownership model is retained as a direction:

1. Schema and record shape — Patch Library / Tooling.
2. Patch semantics and legal module/cable routing — DSP / Firmware Architecture.
3. Musical structure and sequencer intent — Sound Design / Patch Library.
4. Runtime parity — Firmware + WebPlayer.
5. Release integrity and CI enforcement — Release / CI.

Adopt ERROR / WARN / INFO as the target severity contract, subject to the refinements below.

## 2. Current repository contract — verified against PR #237 HEAD

The ADR's example field names and rules must not be copied literally. Current canonical M55 patch records use:

`schema`, `id`, `name`, `index`, `origin`, `play`, `modules`, `params`, `cables`, `fx`, `macros`, `seq`, `arp`, `s960`.

Verified facts:

- The schema field is currently `schema: 1`, not `schemaVersion: 1`.
- `name` has a 15-character LCD limit in `web/model.js`.
- `macros` contains exactly four parameter-ID strings; it is not an array of four normalized macro values.
- The sequencer data is under `seq.patterns`; the current WebPlayer model expects 16 patterns with 16 steps each.
- The current model validator constrains pattern MIDI note values to 24..96. Any broader 0..127 rule needs an explicit cross-runtime contract decision.
- Tier P shape validation treats step `g` and `a` as finite numeric values in [0,1]; gate is not currently a binary-only field.
- The Moog 960 is a distinct sequencer representation: three rows × eight values; stage values 0..2; other bounds are in `shared/contracts/moog-960.schema.json` and `web/model.js`.
- There is no current structured `sceneChain` field in this patch record.
- `M55_MAX_CABLES` is 12 in `engine-c/m55_dsp.h`.

These facts are scoped to the inspected repository/HEAD. They should be checked against the firmware parser and target implementation before being declared cross-runtime normative.

## 3. PR #237 assessment

PR #237 adds a read-only Tier P validator that:
- checks record shape and calls `M55MODEL.validate()`;
- checks shared candidates and canonical source patches;
- emits semantic INFO/WARNING diagnostics for selected S960/SEQ and CV2/CV3 routing conditions;
- corrects the Moog 960 stage enum from 0..3 to 0..2.

This is a meaningful technical basis, but not yet the complete five-layer framework:

- Current diagnostic values are `WARNING` and `INFO`; the full stable ERROR/WARN/INFO diagnostic contract is not yet implemented.
- Firmware patch-load and runtime parity are not established; the report marks firmware as `NEEDS_REVIEW`.
- The validator does not yet compare C and JavaScript patch decoding or resulting runtime state.
- The workflow added by #237 is push-only on its feature branch. No workflow run was returned for exact HEAD `74abe4b...` in the queried commit-run evidence. Current exact-head reproducibility is **NOT-OBSERVED**, not PASS.
- `tests/run_all.sh` currently invokes `tools/build_patches.js` and legacy patch tests, but does not invoke `tools/m55-patch.js`. The legacy generator uses `M55MODEL.validate()`; that is not equivalent to executing the new framework.

## 4. Batch coverage and branch ancestry

The current PR #237 test asserts 33 shared candidates and 13 canonical source records.

It does not include:
- PR #228 HEAD `2ad3a6afd9e5a4f0212e7455f7df47d254b2b5c3`, which adds 10 candidate JSON records (indices 37–46);
- PR #232 HEAD `c2fbfe697a69a4905efcc8c2d59f1ff380c4605c`, which adds `sweet-dreams-bs.json` and `whip-it-lib.json`.

PR #237 is based on PR #230 at `a70bbce...`; #228 and #232 have divergent ancestry. The #237 validator tests cannot be described as validating these additional batches until their exact candidate files are present in the test tree and the full candidate ID/count inventory is asserted.

## 5. Severity contract to formalize

Target semantics:

- **ERROR** — deterministic contract violation; non-zero process exit; release gate fails.
- **WARN** — technically loadable/executable but suspicious or unusual; never rejects or rewrites an experimental patch by itself.
- **INFO** — provenance, statistics, legacy state or suggestions; no release effect.

Before this is normative, specify:
- stable diagnostic codes and versioning;
- JSON report schema and deterministic ordering;
- exact file/JSON-pointer path semantics;
- exit codes for invalid input, validation failure and internal validator crash;
- whether a warning can become blocking only through a separately versioned release policy;
- how missing/unsupported runtime evidence is represented (never silently PASS).

## 6. Five-layer verification gates

### Layer 1 — Schema
Validate actual fields, types, required members, ranges and compatibility. Do not introduce `engine`, `patchName`, `schemaVersion` or `sceneChain` as required fields without a versioned schema migration.

### Layer 2 — Patch semantics
Validate modules, source/destination maps, cable count and engine legality against the canonical maps and C implementation. Preserve the existing 12-cable limit unless the source contract changes. Semantic warnings must remain non-blocking by default.

### Layer 3 — Musical structure
Validate the actual 16-step pattern and 3×8 Moog 960 structures. Do not impose binary gate or 0..127 note assumptions that conflict with current source. Musical plausibility and source fidelity require separate evidence and must not be reduced to syntactic validation.

### Layer 4 — Runtime parity
Separate three claims:
1. schema/normalization equivalence;
2. patch-load and parameter/mapping equivalence;
3. audio/DSP numerical parity under explicit fixtures and tolerances.

Headless tests are required. WebKit/DOM smoke tests alone are insufficient. A DSP parity pass does not prove that the firmware patch parser maps every field identically.

### Layer 5 — Release integrity
The actual release path must invoke the validator and propagate non-zero exit codes. Test `tests/run_all.sh`, the target firmware release workflow, factory-bank generation and settings migration. Keep candidate validation, factory-bank promotion, persistent slot assignment and physical audition as separate states.

## 7. Experimental C validator

Keep the C validator as an isolated research track until every abort/crash has:
- exact reproducer and commit;
- root-cause analysis;
- regression test;
- confirmation that assertions remain intact.

Do not weaken assertions, change expected values, or suppress crashes merely to obtain a green workflow.

## 8. Promotion criteria

Promotion of the framework to mandatory `main`/release enforcement requires:
1. Reproducible exact-head green results for PR #237's validator and regression tests.
2. All candidate records from #228 and #232 included and accounted for by stable ID.
3. C-validator crash/abort investigation completed without weakened assertions, or a documented decision to keep the C validator out of the release path.
4. Explicit JS/C patch-load parity fixtures and relevant DSP parity evidence.
5. Release workflow and `tests/run_all.sh` call the validator; ERROR exits demonstrably fail the gate.
6. Versioned schema, diagnostic, ownership and severity documentation.
7. No automatic patch repair, factory promotion, bank reordering or slot allocation as a side effect of validation.

## 9. Control Room disposition

**ACCEPT IN PRINCIPLE**: the validator is a release-critical architecture priority in development, and the five-layer ownership model plus ERROR/WARN/INFO target are accepted as the direction.

**NOT YET ACCEPTED**: exact schema rules not yet verified across firmware/WebPlayer, current #237 exact-head CI evidence, full #228/#232 batch coverage, C/JS runtime parity, and mandatory release-gate integration.

PRs #237, #228 and #232 remain independently reviewed. This ADR does not authorize merging any of them or modifying the factory bank or firmware.

Control Room review comment: https://github.com/d5vnphr62h-lang/moog55/pull/237#issuecomment-8300783110
