# PatchGraph production runtime implementation

**Date:** 2026-12-24  
**Status:** implementation branch initialized; code work not yet started  
**Base:** PR #129 integration head `b3e14778434032dc74e7657f7f670bc6166ebb93`  
**Branch:** `feature/patchgraph-runtime-implementation-2026-12-24`

## 1. Purpose

Implement the owner-approved Option 2 PatchGraph in the actual Moog55 production audio paths. This branch is separate from the design/validator branch (PR #134) and starts from the PR #129 integration candidate so the C/JS PWM parity and DSP readiness work are present as the implementation baseline.

The graph validator/planner from PR #134 is not assumed to be present in this base. Its contract, implementation and shared fixtures must be brought across deliberately and reviewed against this branch's C engine before production integration.

## 2. Baseline identity

- Repository: `d5vnphr62h-lang/moog55`
- Base PR: #129 — Draft, open, unmerged
- Base branch: `audit/m55-pr125-pr128-integration`
- Base SHA: `b3e14778434032dc74e7657f7f670bc6166ebb93`
- Parent PRs: #125 and #128 remain Draft/open/unmerged.
- Design/validator reference: PR #134, currently separate and unmerged.
- No changes are made to `main`.

## 3. Frozen boundaries

- Do not merge any PR.
- Do not flash, deploy or claim physical FM-1 validation.
- Do not change licences.
- Do not modify the 13 protected factory preset JSON files or their reference hashes.
- Do not modify the I Feel Love / Chariots of Fire candidate preset work in this branch.
- Do not change the legacy DSP reference under `dsp-c/`.
- Preserve all current C/JS modulation behavior, including the PWM cable parity from the PR #129 baseline.
- FX remains outside the first executable graph.
- Audio callback remains allocation-free, bounded and free of graph compilation/validation.
- New published module/port IDs must be append-only and reviewed before they are frozen.

## 4. Implementation sequence

### Gate A — import and reconcile the graph contract
- Bring in the PatchGraph v1.1 contract, C validator/planner, JS validator/planner and shared JSON fixtures from PR #134 as a controlled change.
- Compare all graph API assumptions against the PR #129 engine types and compile flags.
- Preserve the exact legacy source/destination enum values and PWM destinations.
- Verify the typed legacy adapter maps the complete tuple (source enum, destination enum, signal type), never raw enum IDs as graph port IDs.
- Resolve and document endpoint registry semantics before assigning numeric module/port IDs.

### Gate B — control-thread activation and ownership
- Validate the original patch cable array before legacy sanitization can truncate or remove graph data.
- Reject invalid capacity, endpoint, signal, scope, fan-in or cycle conditions with structured errors.
- Compile immutable graph plans off the audio thread.
- Publish complete patch + plan through bounded SPSC ownership.
- Measure queue/workspace memory and prove no allocation or partial publication.

### Gate C — C production renderer
- Execute only explicit main-audio graph edges.
- Implement exact silence for an empty graph and disconnected intermediate stages.
- Implement VCO1 → VCA → OUT bypass.
- Implement NOISE broadcast and MIX → VCF → VCA → OUT.
- Preserve the existing 984 sum/3 behavior and per-voice VCF/VCA state.
- Keep existing CV/GATE/TRIGGER and FM/PWM control routing unchanged and ensure no route is applied twice.

### Gate D — JavaScript production renderer
- Implement the same graph semantics in the AudioWorklet.
- Update the patch model/connection view to display saved explicit graph edges, not synthesize hidden audio edges from mixer values.
- Keep C and JS endpoint IDs, adapters and aggregation semantics generated from or verified against one canonical registry.

### Gate E — production-entry-point acceptance
- Empty graph: exact zero output.
- Disconnected VCF/VCA intermediate: exact zero output.
- VCO1 → VCA → OUT bypass: non-zero output with expected envelope/gain behavior.
- MIX → VCF → VCA → OUT: expected output and parity.
- NOISE broadcast: expected behavior across voices.
- Invalid fan-in, cycle, scope, endpoint and over-capacity inputs: fail closed.
- Patch replacement while audio is running: no torn plan, stale pointer or unbounded work.
- C/JS trace parity, including existing PWM scenarios.
- Full `tests/run_all.sh`, sanitizers, strict C11 and C++17 public API checks.

### Gate F — factory compatibility (later, separate approval)
- Only after Gates A–E pass, prepare migration fixtures for the 13 protected factory patches.
- Compare hashes and audio references before and after migration.
- Do not edit the protected factory files in the runtime implementation phase.

## 5. Immediate next engineering task

Start with Gate A. Inspect the exact PR #129 source tree and PR #134 graph implementation, then produce a minimal, reviewable import/reconciliation commit. Do not start rewriting `m55_engine_render_f32()` until the endpoint registry and legacy adapter are agreed and tested.

## 6. Validation reporting

Every reported result must identify:
- exact commit SHA;
- workflow run and conclusion;
- exact test command / scenario;
- host versus target distinction;
- any skipped or non-gating checks.

Host validation is not FM-1 target validation. A target package build is not physical hardware validation.
