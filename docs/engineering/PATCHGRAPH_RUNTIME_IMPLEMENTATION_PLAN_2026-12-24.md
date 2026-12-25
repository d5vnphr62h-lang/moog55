# PatchGraph production runtime implementation

**Date:** 2026-12-24  
**Status:** R-05 semantic registry owner-approved on 2026-12-25; bounded C/JS legacy sidecar metadata and destination accumulation implemented and host-tested; numeric ID proposal prepared but not approved/frozen; live source-tap/renderer integration remains unimplemented  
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
- Preserve all current C/JS modulation behavior, including the PWM cable parity present in the PR #129 baseline.
- FX remains outside the first executable graph.
- Audio callback remains allocation-free, bounded and free of graph compilation/validation.
- New published module/port IDs must be append-only and reviewed before they are frozen.
- No C production renderer or JavaScript AudioWorklet renderer implementation in Gate R or before separate owner authorization.

## 4. Gate sequence

### Gate R — runtime contract and architecture review

**Source audit completed:** R-01 through R-04 confirmed against PR #129 source; R-05 reviewed and numeric ID freeze explicitly withheld.

Decision record: [PATCHGRAPH_GATE_R_DECISION_RECORD_2026-12-24.md](PATCHGRAPH_GATE_R_DECISION_RECORD_2026-12-24.md).  
R-05 audit: [PATCHGRAPH_R05_ENDPOINT_REGISTRY_AND_LEGACY_ADAPTER_AUDIT_2026-12-24.md](PATCHGRAPH_R05_ENDPOINT_REGISTRY_AND_LEGACY_ADAPTER_AUDIT_2026-12-24.md).

- R-01: `mix[]` and `noiseMix` are attenuators on explicitly connected mixer inputs only; they do not create cables. This is the approved target contract, not current renderer behavior.
- R-02: retain the existing 984 `sum / 3` factor for the first parity baseline.
- R-03: preserve existing CV/GATE/TRIGGER and FM/PWM/cutoff/gain modulation semantics; keep them distinct from main-audio bus edges. PR #129 C source includes PWM destinations and handling; an older PR #134 note to the contrary is stale for this baseline.
- R-04: exclude FX from the first executable graph.
- R-05: append-only identity policy is confirmed, but numeric module and port IDs are not frozen. A complete canonical typed registry still requires correction and explicit owner approval; the legacy compatibility matrix now has executable shared-fixture coverage.

**Gate R update (2026-12-25):** owner approval of the consolidated 8-module / 14-endpoint semantic registry is recorded. A separate numeric ID proposal is prepared in `PATCHGRAPH_NUMERIC_ID_PROPOSAL_2026-12-25.md`, but numeric values remain unfrozen pending separate owner approval. The shared fixture covers 111 legal tuples plus all 329 rejected combinations in the valid enum Cartesian product and three invalid-enum boundary cases. Current-head GitHub Actions run #51480615820 passed 443/443 C expected-result checks, 443/443 JS expected-result checks and 443/443 C/JS parity checks, plus OUT.IN and MIX/NOISE contract steps. Numeric IDs remain unassigned.

**Gate R exit criteria:** the complete semantic registry and adapter matrix are unambiguous; all R-01–R-05 dispositions are documented with source-backed evidence; owner approval of R-05 is recorded. Semantic registry approval is complete; numeric identity and any subsequent implementation phase remain separately gated.

### Later phase — validator/planner integration (not started)

Only after Gate R sign-off, prepare a separate reviewable change to reconcile the PatchGraph v1.1 contract, C validator/planner, JS validator/planner and shared fixtures from PR #134 against this branch. This phase does not authorize renderer work.

### Later phase — production renderer work (not authorized)

C production renderer and JavaScript AudioWorklet renderer work are explicitly out of scope until the owner separately authorizes that phase. No renderer implementation, rendering behavior change, or UI connection-view rewrite is to be started before that authorization.

### Later phase — production acceptance and factory compatibility (not started)

Production-entry-point acceptance, C/JS audio trace parity, renderer performance tests and factory preset migration are later work. Factory migration requires separate approval. Do not edit the 13 protected factory files in this branch.

## 5. Validation reporting

Every reported result must identify:
- exact commit SHA;
- workflow run and conclusion;
- exact test command / scenario;
- host versus target distinction;
- any skipped or non-gating checks.

Host validation is not FM-1 target validation. A target package build is not physical hardware validation.


## 6.1 Legacy adapter classification test result

The C probe and JS test runner consume the same `tests/fixtures/legacy_adapter_v1.json`. The fixture covers 111 legal routes, 329 invalid combinations within the valid enum Cartesian product and three invalid enum boundary cases. Host CI run #51477471406 passed 443/443 C expected-result checks, 443/443 JS expected-result checks and 443/443 C/JS parity checks. This is classification parity only; runtime adapter translation/scaling and PatchGraph endpoint registry approval remain separate gates.


## OUT.IN semantic validation update (2026-12-24)

OUT.IN semantics are source-validated and now explicit: a single GLOBAL AUDIO graph input, `maxFanIn=1`, `allowSumming=false`, with `VOICE_SUM` defined as the existing C/JS power-normalized reduction across active voice instances (sum post-VCA voice samples divided by square root of active voice count; zero when none; master gain and clamp applied afterward). Release-tail voices count as active.

The generic v1.1 fixture's `allowSumming=true`, `maxFanIn=8` represents graph-level multi-edge summing and is not a valid production OUT.IN definition. The new `tests/patchgraph_out_semantics_contract.test.js` validates the one-edge/two-edge graph fan-in behavior and C/JS source expression parity. This is contract validation only; it does not implement a graph renderer. R-05 remains blocked pending the complete canonical registry and explicit owner approval.


## MIX / NOISE and inventory update (2026-12-24)

MIX semantics are now specified: MIX.IN1–IN4 each accept one graph edge maximum, no graph-level summing on an individual input, and the 984 sums across distinct channels with the existing divide-by-three normalization. C/JS source confirms one noise sample per output frame is reused across voice instances. NOISE.OUT GLOBAL → MIX.IN4 PER_VOICE is therefore a broadcast edge. The separate PR #134 v1.1 contract and C/JS validators allow GLOBAL → PER_VOICE read-only broadcast; its generic fixture currently exercises that rule with CV, not the exact AUDIO route.

The first executable audio slice is VCO1–3, NOISE, MIX, VCF, VCA and OUT. KBD, SEQ, S960, ARP, LFO, EG and FX are outside that first graph slice; FX remains excluded. See [MIX/NOISE semantic validation](PATCHGRAPH_MIX_NOISE_SCOPE_AND_FIRST_SLICE_VALIDATION_2026-12-24.md).

Host test step 15 now checks source-level C/JS mixer and shared-noise semantics plus the first-slice inventory. This remains contract validation, not a renderer test. R-05 remains blocked until the canonical registry is consolidated and the GLOBAL → PER_VOICE validator rule is explicitly checked.


## Validator broadcast cross-check (2026-12-24)

The separate PR #134 v1.1 contract and its C/JS validators allow GLOBAL → PER_VOICE as read-only broadcast; the fixture exercises this with a CV example. The exact AUDIO case NOISE.OUT → MIX.IN4 is not present in that generic fixture and should be added when validator integration is authorized. The validator remains separate from this Gate R branch. This narrows the remaining concern: generic scope support is defined, but AUDIO-specific coverage and later integration are still outstanding.


## Consolidated first-slice registry candidate (2026-12-24)

A single semantic registry candidate now consolidates the 8 first-slice modules and 14 typed endpoints, including MIX per-input fan-in, NOISE broadcast, the VCF/VCA chain and OUT.IN voice aggregation. Numeric IDs remain blank. Review document: [PATCHGRAPH_FIRST_SLICE_SEMANTIC_ENDPOINT_REGISTRY_2026-12-24.md](PATCHGRAPH_FIRST_SLICE_SEMANTIC_ENDPOINT_REGISTRY_2026-12-24.md).

This closes the semantic-definition drafting gap, not the R-05 approval gate. Remaining blockers are the later AUDIO-specific broadcast validator fixture, runtime adapter translation, explicit owner approval, and only then a separately reviewed numeric ID proposal. No renderer work is authorized.


## Legacy runtime translation source audit (2026-12-24)

The detailed source audit is recorded in [PATCHGRAPH_LEGACY_RUNTIME_TRANSLATION_AUDIT_2026-12-24.md](PATCHGRAPH_LEGACY_RUNTIME_TRANSLATION_AUDIT_2026-12-24.md). It documents all 111 legal legacy routes, source sampling taps/scopes, per-destination scaling, additive accumulation, the shared per-frame NOISE sample, and the behavior of GATE/TRIGGER signal types.

A key finding is that the current C and JS sanitizers preserve accepted cable order but compact enabled/compatible records. Neither runtime representation stores the original source-array cable index. The fixture's original-index preservation invariant is therefore a forward adapter requirement, not a property already implemented by the legacy runtime.

The current render loops also use different source sampling for different destinations: voice-0 pre-update taps for LFO.RATE; per-voice previous-sample taps for VCO/VCF; current per-voice envelope values for normal destinations; and one current-frame global NOISE value broadcast to voices. An adapter must preserve these distinctions and the existing destination scale factors. GATE/TRIGGER cable types are not executed as discrete events: after compatibility filtering they follow the same numeric source-times-amount accumulation path as other accepted types.

**Disposition:** source audit complete; no runtime translation or renderer code changed. The 443-case fixture remains classification parity only. Next implementation-safe step is to specify a bounded sidecar legacy-route record and source-derived expected-value fixtures, preserving original cable indices without changing the existing render callback or promoting legacy routes to main-audio graph edges.


## Bounded legacy sidecar and destination accumulation (2026-12-24)

The source audit is now represented by a bounded, metadata-only sidecar:
- C API: `engine-c/m55_legacy_adapter.h/.c`
- JS host parity implementation: `web/m55-legacy-adapter.js`
- Route plan retains original cable index, legacy src/dst/type, enabled state, Float32-sanitized amount, disposition, source tap, source/evaluation scope and destination transform.
- Input capacity matches the source constant `M55_MAX_CABLES = 12`; records retain stable order.
- A separate pure accumulation helper applies the legacy per-route scaling to a caller-supplied source sample. It does not resolve source taps, render audio, apply final destination clamps, modify the engine or run inside the audio callback.

The shared runtime semantics fixture now contains eight source-tap/value cases, including destination accumulator expectations, plus an original-index identity case. Step 16 of `tests/run_all.sh` compiles strict C11 probes and verifies C/JS sidecar parity across the full 443-case compatibility matrix and all eight representative accumulation cases.

Current-head host validation: [run #51530635441](https://github.com/d5vnphr62h-lang/moog55/actions/runs/51530635441), commit `d122b7c4afefacdaf278d8a5c7aa622b790a529f`, **SUCCESS**. Logged results: 443/443 exhaustive C/JS route classification and metadata checks; 8/8 source-tap/transform cases; 8/8 source-derived numeric expected-value cases; 8/8 C/JS destination accumulator scaling cases; additive multi-route accumulation in stable input order; original cable indices and stable order; 12-cable bound parity.

The Pages workflow [run #51529908977](https://github.com/d5vnphr62h-lang/moog55/actions/runs/51529908977) completed successfully for build/artifact preparation; deploy was skipped. No deployment occurred.

**Remaining distinction:** source-tap selection is metadata only; the helper does not fetch live samples from the engine. The legacy sidecar is not integrated into the renderer. It therefore validates route planning and per-route contribution scaling, not end-to-end rendering or audio trace parity. R-05 remains blocked pending owner approval of the semantic registry and later integration gates. No numeric IDs are assigned.
