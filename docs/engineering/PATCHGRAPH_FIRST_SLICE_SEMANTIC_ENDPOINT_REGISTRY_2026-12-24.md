# Moog55 PatchGraph first-slice semantic endpoint registry — v0.1 review candidate

**Date:** 2026-12-24  
**Status:** semantic registry approved by repository owner on 2026-12-25; numeric ID proposal remains separate and unfrozen  
**Branch:** `feature/patchgraph-runtime-implementation-2026-12-24`  
**Scope:** first main-audio graph slice, contract only

## 1. Normative graph topology

```text
VCO1.AUDIO.OUT ─┐
VCO2.AUDIO.OUT ─┼─> MIX.IN1..IN3 -> MIX.OUT -> VCF.IN -> VCF.OUT -> VCA.IN -> VCA.OUT -> OUT.IN
VCO3.AUDIO.OUT ─┘
NOISE.AUDIO.OUT ─────────────────> MIX.IN4 (broadcast to each voice)
```

This is a typed main-audio graph, separate from the legacy modulation/control cable namespace. The graph must not be constructed by relabeling `patch.cables` or the UI's synthesized `connections()` list.

## 2. Canonical endpoint inventory — semantic IDs only

The table is the full first-slice endpoint inventory. Numeric module and port IDs are deliberately blank and must not be inferred from row order.

| Module | Endpoint | Direction | Type | Scope | maxFanIn | allowSumming | Aggregation | Normative behavior |
|---|---|---|---|---|---:|---|---|---|
| VCO1 | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | NONE | Per-voice oscillator audio bus |
| VCO2 | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | NONE | Per-voice oscillator audio bus |
| VCO3 | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | NONE | Per-voice oscillator audio bus |
| NOISE | AUDIO.OUT | OUT | AUDIO | GLOBAL | — | — | NONE | One sample per frame, broadcast read-only to each voice's MIX.IN4 |
| MIX | IN1 | IN | AUDIO | PER_VOICE | 1 | false | NONE | One VCO1 cable; apply mix[0] only when connected |
| MIX | IN2 | IN | AUDIO | PER_VOICE | 1 | false | NONE | One VCO2 cable; apply mix[1] only when connected |
| MIX | IN3 | IN | AUDIO | PER_VOICE | 1 | false | NONE | One VCO3 cable; apply mix[2] only when connected |
| MIX | IN4 | IN | AUDIO | PER_VOICE | 1 | false | NONE | One noise broadcast cable; apply noiseMix only when connected |
| MIX | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | NONE | Sum distinct 984 channels, retain sum/3 |
| VCF | AUDIO.IN | IN | AUDIO | PER_VOICE | 1 | false | NONE | One MIX.OUT cable; unconnected input is exact zero in target graph runtime |
| VCF | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | NONE | Per-voice filtered output |
| VCA | AUDIO.IN | IN | AUDIO | PER_VOICE | 1 | false | NONE | One VCF.OUT cable; unconnected input is exact zero in target graph runtime |
| VCA | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | NONE | Per-voice amplified output |
| OUT | AUDIO.IN | IN | AUDIO | GLOBAL | 1 | false | VOICE_SUM | One VCA.OUT cable; power-normalized aggregation across voice instances |

Total: **8 modules, 14 endpoints**.

## 3. Connection and runtime rules

### 3.1 MIX inputs

- Each MIX input accepts at most one graph cable.
- Distinct input channels may all be connected simultaneously.
- The 984 sums the four channel values, preserving the existing divide-by-three normalization.
- Per-input attenuation is applied only to a connected input. Parameter values do not create edges.
- Unconnected MIX inputs contribute exact zero in the target graph runtime. This is a target contract; the current legacy renderer still feeds the four 984 inputs from patch parameters and does not implement explicit graph connectivity.

### 3.2 NOISE broadcast

- NOISE.OUT is GLOBAL; MIX.IN4 is PER_VOICE.
- One GLOBAL → PER_VOICE edge broadcasts the same per-frame noise sample to the per-voice mixer input.
- The existing C and JS renderers both generate one noise sample before the voice loop and reuse it for each voice's mixer call.
- PR #134 v1.1 contract and C/JS validators allow GLOBAL → PER_VOICE as read-only broadcast. The shared generic fixture exercises this with CV, not AUDIO; an AUDIO-specific fixture case remains necessary during validator integration.
- This is not a request for eight edges or eight independent noise generators.

### 3.3 VCF and VCA

- MIX.OUT → VCF.IN is one PER_VOICE AUDIO edge.
- VCF.OUT → VCA.IN is one PER_VOICE AUDIO edge.
- Each destination has `maxFanIn=1`, `allowSumming=false`.
- No graph-level multi-source summing is allowed at VCF.IN or VCA.IN.
- In the target graph runtime an unconnected input is exact zero. This is not a statement that the current fixed-path legacy renderer has already acquired graph-disconnection behavior.

### 3.4 OUT.IN

- OUT.IN is GLOBAL/AUDIO with `maxFanIn=1`, `allowSumming=false`, `aggregation=VOICE_SUM`.
- Exactly one VCA.OUT → OUT.IN graph edge represents the per-voice stream.
- Existing C and JS behavior includes each voice unless it is IDLE and ungated, sums post-VCA voice samples, divides by `sqrt(active_voice_count)`, returns zero when none are active, then applies master gain and clamp.
- Release-tail voices are included.
- This is power-normalized voice aggregation, not graph-level cable summing.

## 4. Module inventory boundary

First executable main-audio graph modules:
- VCO1, VCO2, VCO3
- NOISE
- MIX
- VCF
- VCA
- OUT

Outside this first graph slice:
- KBD, SEQ, S960, ARP
- LFO and EG control/modulation sources (remain in legacy control namespace for this gate)
- FX (explicitly excluded)

The wider product/UI model may still expose those modules. Their absence from this first graph is intentional and is not an accidental loss of legacy aliases.

## 5. Legacy adapter boundary

The 111 legal legacy tuples remain `LEGACY_MOD_CONTROL_ROUTE`; none become first-slice main-audio edges. Preserve source, destination, signal type, amount, enabled flag, original cable-array index, sampling/scope behavior and existing scaling. The main-audio graph must have its own explicit cable representation.

The exhaustive fixture validates classification parity. A separate bounded C/JS legacy sidecar now preserves tuple identity and cable order, resolves source-tap/scope/transform metadata, and applies destination accumulation scaling to caller-supplied source samples. Live source-tap retrieval, final destination clamps and renderer integration remain a separate, not-yet-authorized phase.

## 6. Review checklist before numeric ID freeze

| Check | Current disposition |
|---|---|
| OUT.IN fan-in vs voice aggregation | Semantics resolved and source-validated |
| MIX per-input fan-in vs 984 channel sum | Semantics resolved and source-validated |
| NOISE GLOBAL → PER_VOICE behavior | Engine behavior source-validated; generic validator policy confirmed; AUDIO-specific fixture still needed at later integration |
| VCF/VCA chain and single-input semantics | Contract specified; renderer not changed |
| First-slice module inventory | Specified: 8 modules |
| Legacy control aliases separate from main audio | 111-tuple classification/parity host test passed |
| Bounded C/JS sidecar metadata and destination accumulation | Implemented and host-tested; live source-tap retrieval and renderer integration not implemented |
| Production graph renderer | Not authorized; not implemented |
| Numeric module/port ID uniqueness and append-only proposal | Not started; must remain unfrozen |
| Owner approval | Approved by repository owner on 2026-12-25 as the semantic basis for a separate numeric ID proposal; numeric IDs not approved or frozen |

## 7. Disposition

This document consolidates the semantic endpoint inventory and closes the identified design ambiguities without assigning numeric IDs. It is the **owner-approved semantic basis** for a separate numeric ID proposal. This approval does not authorize numeric ID freeze, validator integration, production renderer work, merge, firmware flash or deployment.

R-05 semantic-registry approval is complete. R-05 numeric identity remains BLOCKED pending a separately reviewed numeric ID proposal and explicit approval of that proposal. The AUDIO broadcast fixture remains a later validator-integration item; no validator or renderer integration is authorized by this semantic approval.


## 8. Implementation status clarification (2026-12-24)

The bounded legacy sidecar implementation is present in `engine-c/m55_legacy_adapter.h/.c` and `web/m55-legacy-adapter.js`, with C/JS host tests on PR #139. It is an adapter metadata and accumulation helper, not a production graph renderer and not a live source-tap executor. Its status must not be conflated with approval of this endpoint registry. The semantic registry is owner-approved. Numeric IDs are proposed separately in `PATCHGRAPH_NUMERIC_ID_PROPOSAL_2026-12-25.md` and remain unfrozen pending separate owner approval.
