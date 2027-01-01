# PatchGraph Gate R — decision and source audit

**Date:** 2026-12-24  
**Status:** source audit completed; R-01–R-04 confirmed; R-05 endpoint/adapter audit completed with blocking findings; numeric freeze withheld  
**Implementation branch:** `feature/patchgraph-runtime-implementation-2026-12-24`  
**Implementation baseline:** PR #129 integration head `b3e14778434032dc74e7657f7f670bc6166ebb93`  
**Design reference inspected:** PR #134 branch `claude/design-patchable-audio-path-2026-12-23`

## 1. Scope and hard exclusions

Gate R is a contract, compatibility and architecture review only.

It does **not** authorize or include:
- a C production renderer;
- a JavaScript AudioWorklet renderer;
- changes to production rendering behavior;
- a rewrite of `m55_engine_render_f32()` or `web/m55-worklet.js`;
- patch-model/UI connection-view changes;
- factory-preset migration.

Those are later, separately gated activities and require explicit owner authorization. No renderer implementation was performed as part of this review.

## 2. Source set inspected

The review compared the PR #134 runtime proposal and endpoint registry review with the PR #129 integration baseline, including:
- `engine-c/m55_dsp.h`: legacy source/destination enums, signal types, cable representation, patch and queue structures;
- `engine-c/m55_dsp.c`: cable compatibility, sanitization, modulation routing, mixer/filter/VCA processing;
- `web/model.js`: legacy endpoint maps, parameter semantics, `toEngine()` and `connections()`;
- `web/m55-worklet.js`: JavaScript legacy signal vocabulary and cable compatibility.

The PR #129 baseline is not identical to the PR #134 design branch. This record therefore treats the PR #129 source as the implementation baseline and PR #134 as a design reference, not as already-integrated code.

## 3. Decision matrix

| Gate item | Review outcome | Decision |
|---|---|---|
| R-01 — `mix[]` / `noiseMix` | Confirmed as approved target semantics; not current runtime behavior | Retain as attenuators on explicitly connected MIX inputs only. They must not create connections. |
| R-02 — 984 `sum / 3` | Confirmed in current C production path | Retain the existing factor for the first parity baseline. Any later gain/headroom change is a separate decision. |
| R-03 — legacy control/modulation | Confirmed as approved compatibility boundary | Preserve CV, GATE, TRIGGER and audio-rate FM/modulation behavior in the existing control-routing semantics. New main-audio graph edges are a separate semantic class. |
| R-04 — FX | Confirmed as approved first-graph exclusion | FX is not an executable node in the first PatchGraph audio graph. Do not claim or draw a graph route through FX as executable until equivalent C and JS DSP exists and is separately accepted. |
| R-05 — numeric IDs and typed registry | Review completed; freeze rejected at this stage | Keep numeric module/port IDs unassigned. The append-only rule is accepted; the proposed 1–15 module mapping and all port IDs remain unfrozen pending a canonical typed registry and explicit owner approval. |

R-01 through R-04 were previously owner-approved in the runtime proposal dated 2026-12-23. This review confirms their meaning against the PR #129 source. It does not claim that the target semantics have already been implemented.

## 4. Source-backed findings

### 4.1 R-01 — mixer controls are not cable creators

The current C patch contains three `mix[]` values and `noise_mix`. In `m55_dsp.c`, the current renderer always supplies VCO1–3 and noise samples to the four 984 inputs, scaled by those values. In `web/model.js:connections()`, the current UI synthesizes VCO→MIX and NOISE→MIX connections from positive mix values.

That is the legacy behavior, not the approved PatchGraph target behavior.

**Approved target contract:** `mix[0..2]` attenuate MIX.IN1–IN3 only when an explicit cable is connected; `noiseMix` attenuates MIX.IN4 only when an explicit Noise.OUT cable is connected. A nonzero knob value must never create a cable or signal path. An unconnected input is zero.

### 4.2 R-02 — preserve the 984 gain factor

The PR #129 C path calls `m55_984_process_sample(...)/3.0f`. The endpoint registry review also records this as the first parity-release behavior.

**Decision:** retain `sum / 3` for the first graph-compatible parity baseline. Do not change the gain law during contract or registry work. Any headroom redesign requires a separate proposal, C/JS parity evidence and factory-reference comparison.

### 4.3 R-03 — legacy modulation is not the main audio bus

The C and JS cable vocabularies use signal types AUDIO, CV, GATE and TRIGGER. However, the current `M55_SIG_AUDIO` compatibility rules include oscillator/noise/filter sources routed to VCO linear-FM, VCF cutoff and VCA gain. These are modulation destinations, not main-bus audio inputs.

The C renderer applies legacy cable routes to pitch CV, linear FM, PWM, cutoff and gain modulation. The PR #129 C header includes the PWM destinations (IDs 8–10), and the C renderer contains their handling. The PR #134 proposal's older statement that the C main-engine branch lacks those PWM additions is stale for this PR #129 baseline.

**Decision:** preserve all existing CV/GATE/TRIGGER and FM/PWM/cutoff/gain modulation behavior. The new main-audio graph must use typed semantic endpoints and must not execute a legacy modulation cable again as an ordinary audio-bus edge. Signal type alone is insufficient to identify the operation.

The legacy LFO.RATE behavior also remains outside the new main-audio graph: the C compatibility code documents voice 0 as the global modulation tap for voice-derived sources routed to this global destination. Do not add an undocumented exception to the PatchGraph v1.1 scope rules.

### 4.4 R-04 — FX excluded from first executable graph

The design proposal excludes FX because the first graph slice must not contain a node whose production DSP is absent or divergent between C and JS. The current model can synthesize an FX route when FX parameters are active; this visual/model behavior is not proof of an equivalent C/JS graph execution path.

**Decision:** FX remains outside the first executable PatchGraph graph. Existing FX controls or legacy behavior are not silently redefined by this decision. No graph registry ID or route through FX is to be frozen as executable in this phase.

## 5. R-05 — registry review and reasons IDs remain unfrozen

The following design principles are confirmed:
- Preserve existing legacy source and destination enum values exactly.
- Treat legacy source and destination enums as separate namespaces.
- Use globally unique typed graph port IDs, not raw legacy enum values.
- Map each legacy cable by the complete tuple `(source enum, destination enum, signal type)`.
- Keep module and port IDs append-only once published.
- Make direction, signal semantics, scope, fan-in and aggregation explicit for every endpoint.
- Keep one canonical registry as the source of truth for C and JS, with shared fixtures.

The proposed module sequence (VCO1, VCO2, VCO3, NOISE, MIX, VCF, EG, LFO, VCA, FX, KBD, SEQ, S960, ARP, OUT) is not sufficient to freeze numeric identities. In particular:
1. The registry needs distinct typed aliases where one physical source has multiple semantic uses (for example oscillator audio output versus oscillator modulation source).
2. The global NOISE source's broadcast into per-voice inputs and OUT's per-voice aggregation need explicit, validator-compatible scope/aggregation definitions.
3. Legacy modulation destinations must remain distinct from main-audio bus endpoints even where both use the legacy signal type AUDIO.
4. The registry must define stable identities and adapter coverage for every currently legal legacy tuple, not just the first main-audio endpoints.
5. The proposed numeric module list must be reconciled with the actual model/module inventory and the v1.1 canonical module ordering before any persisted IDs are published.

**R-05 disposition:** do not freeze module IDs or port IDs now. The follow-up audit is recorded in [PATCHGRAPH_R05_ENDPOINT_REGISTRY_AND_LEGACY_ADAPTER_AUDIT_2026-12-24.md](PATCHGRAPH_R05_ENDPOINT_REGISTRY_AND_LEGACY_ADAPTER_AUDIT_2026-12-24.md). It identifies the OUT.IN VOICE_SUM/fan-in inconsistency and the absence of a complete adapter matrix. The source-backed legacy tuple set is classified as legacy-only (111 legal tuples). The shared fixture now covers those 111 legal tuples, all 329 rejected combinations in the valid enum Cartesian product, and three invalid-enum boundary cases. PR #139 host validation run #51477471406 passed all 443 C expected-result checks, 443 JS expected-result checks and 443 C/JS parity checks. Numeric identities remain blocked by the unresolved endpoint-registry semantics and require explicit owner approval.

## 6. Activation and ownership contract — confirmed constraints

The runtime proposal and source review identify a critical activation hazard: the legacy sanitizer truncates cable arrays above the maximum and filters disabled or incompatible cables. A graph-aware activation path must inspect and validate the original patch cable count and records before any legacy sanitization can discard information.

The contract for a future activation implementation is:
1. Validate original cable count and all cable records before filtering or truncation.
2. Fail closed on capacity, endpoint, type, scope, fan-in, cycle or workspace errors.
3. Compile the graph plan on the control thread.
4. Keep the published runtime patch/plan immutable while owned by the audio thread.
5. Publish only a complete object through bounded SPSC ownership.
6. Keep graph validation, sorting, allocation and migration out of the audio callback.
7. Measure the actual memory cost of queue slots and compiled-plan storage before selecting an ownership layout.

This section defines constraints only; it does not implement the activation path or renderer.

## 7. Gate R exit status

**Source audit:** complete.  
**R-01–R-04:** confirmed against the PR #129 baseline.  
**R-05:** reviewed; numeric freeze explicitly withheld.  
**Renderer and AudioWorklet:** not started and not authorized by this record.  
**Gate R overall:** not ready for implementation sign-off because R-05 still requires a canonical typed registry proposal and explicit owner approval.

The next permissible Gate R task is to correct the registry semantics and add a dedicated shared adapter fixture plus C/JS parity tests for the 111 legal legacy tuples. Then re-review the complete registry and submit R-05 for explicit owner approval. No renderer or AudioWorklet work is implied by completion of that package.

## 8. Governance

No PR was merged. No main-branch change, firmware flash, deployment, license change, factory preset edit, renderer change or hardware validation was performed for this review.


### R-05 adapter parity evidence update (24 Dec 2026)

The shared fixture `tests/fixtures/legacy_adapter_v1.json` is executed by `tests/legacy_adapter_parity.test.js` against both the PR #129 C compatibility function and the JS worklet compatibility function. It contains 111 legal tuples and 332 rejected cases (329 invalid tuples within the valid enum Cartesian product plus three invalid-enum boundary cases). GitHub Actions run #51477471406 passed 443/443 expected-result checks in C, 443/443 in JS, and 443/443 C/JS parity checks. This confirms classification parity only; it does not implement tuple migration, scaling, tap selection, or destination runtime adaptation. R-05 remains blocked on registry semantics and owner approval.


## 8. OUT.IN follow-up validation (2026-12-24)

The current production C engine and JS worklet both implement power-normalized voice aggregation: include voices unless IDLE and ungated, sum their post-VCA samples, divide by `sqrt(active_voice_count)`, return zero for no active voices, then apply master gain and clamp. Release tails are included. Consequently, `VOICE_SUM` must be normatively defined as this operation, not a plain sum.

The production OUT.IN contract is GLOBAL/AUDIO, `maxFanIn=1`, `allowSumming=false`, `aggregation=VOICE_SUM`. One VCA.OUT → OUT.IN graph edge represents the voice stream; voice count does not equal graph cable count. The generic v1.1 fixture's eight-cable summing example is not the production OUT.IN contract. See [PATCHGRAPH_OUT_IN_SEMANTIC_VALIDATION_2026-12-24.md](PATCHGRAPH_OUT_IN_SEMANTIC_VALIDATION_2026-12-24.md).

A regression test now checks the graph validator's one-edge/two-edge behavior and C/JS source-level aggregation parity. No renderer behavior was changed. R-05 numeric freeze remains withheld.


## MIX / NOISE and module inventory follow-up (2026-12-24)

The source audit confirms four separate 984 input channels with per-input attenuation and sum/3 normalization. Each MIX input has target fan-in 1 and no graph-level summing; summing occurs only across distinct 984 channels. NOISE is generated once per frame and reused across per-voice mixer instances, so GLOBAL → PER_VOICE is a broadcast scope rule that must be explicitly supported by the later validator.

The first executable audio graph contains VCO1–3, NOISE, MIX, VCF, VCA and OUT. KBD, SEQ, S960, ARP, LFO, EG and FX remain outside this first slice. Full details are in [MIX/NOISE semantic validation](PATCHGRAPH_MIX_NOISE_SCOPE_AND_FIRST_SLICE_VALIDATION_2026-12-24.md). Numeric IDs remain unfrozen and R-05 remains blocked.
