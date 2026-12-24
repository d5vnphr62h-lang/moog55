# PatchGraph production runtime implementation

**Date:** 2026-12-24  
**Status:** implementation branch initialized; Gate R is the active phase  
**Base:** PR #129 integration head `b3e14778434032dc74e7657f7f670bc6166ebb93`  
**Branch:** `feature/patchgraph-runtime-implementation-2026-12-24`

## 1. Purpose

Establish and verify the owner-approved PatchGraph runtime contract before any production audio renderer work. This branch is separate from the design/validator branch (PR #134) and starts from the PR #129 integration candidate.

**Scope restriction:** Gate R is contract and architecture work only. Do not implement or modify the C production renderer, JavaScript AudioWorklet renderer, or rendering behavior during Gate R. Renderer work is a later phase and requires an explicit owner decision to proceed.

The graph validator/planner from PR #134 is not assumed to be present in this base. Its contract and decisions must be reviewed against this branch's C engine before any later port or integration.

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
- No C production renderer or JavaScript AudioWorklet renderer implementation in Gate R.

## 4. Implementation sequence

### Gate R — runtime contract and architecture sign-off (active)

Gate R must be completed before implementation work is considered.

1. Reconcile owner-approved decisions R-01 through R-04 with the current PR #129 integration code and the PR #134 design contract. Record exact semantics and any deviations; do not assume the design branch is already integrated.
2. Complete R-05: review the typed endpoint registry, module IDs, port IDs, signal types, direction, scope, fan-in, aggregation and compatibility rules before freezing any numeric IDs.
3. Define the boundary between the new PatchGraph main-audio graph and existing legacy modulation/control routes. Preserve the existing CV/GATE/TRIGGER and FM/PWM behavior; do not reinterpret legacy modulation routes as main-audio edges.
4. Specify legacy adapter mapping using the complete tuple (legacy source enum, legacy destination enum, signal type). Raw source and destination enum values must never be treated as globally unique graph port IDs.
5. Specify validation-before-sanitization, immutable compiled-plan ownership, control-thread activation, bounded SPSC publication and failure semantics as contracts. No implementation of the renderer is part of this gate.
6. Review endpoint and runtime documents against actual PR #129 code and record unresolved questions explicitly.
7. Produce a concise Gate R decision record and request owner sign-off before moving to implementation.

**Gate R exit criteria:** R-01–R-05 are documented with code-backed evidence; endpoint and adapter semantics are unambiguous; legacy routing boundaries are explicit; ownership/activation contracts are internally consistent; unresolved decisions are listed; owner sign-off is recorded.

### Later phase — validator/planner integration (not started)

Only after Gate R sign-off, prepare a separate reviewable change to reconcile the PatchGraph v1.1 contract, C validator/planner, JS validator/planner and shared fixtures from PR #134 against this branch. This phase does not authorize renderer work.

### Later phase — production renderer work (not authorized)

C production renderer and JavaScript AudioWorklet renderer work are explicitly out of scope until the owner separately authorizes that phase. No renderer implementation, rendering behavior change, or UI connection-view rewrite is to be started under Gate R.

### Later phase — production acceptance and factory compatibility (not started)

Production-entry-point acceptance, C/JS audio trace parity, renderer performance tests and factory preset migration are later work. Factory migration requires separate approval. Do not edit the 13 protected factory files in this branch.

## 5. Immediate next engineering task

Start with Gate R only. Inspect the exact PR #129 source tree and the relevant PR #134 contract/design documents; reconcile R-01 through R-05 and the endpoint/adapter/ownership semantics. Commit a reviewable Gate R decision record and update this plan. Do not import renderer code, edit `m55_engine_render_f32()`, or modify `web/m55-worklet.js`.

## 6. Validation reporting

Every reported result must identify:
- exact commit SHA;
- workflow run and conclusion;
- exact test command / scenario;
- host versus target distinction;
- any skipped or non-gating checks.

Host validation is not FM-1 target validation. A target package build is not physical hardware validation.
