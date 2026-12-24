# PatchGraph R-05 — MIX, NOISE scope and first-slice inventory validation

**Date:** 2026-12-24  
**Branch:** `feature/patchgraph-runtime-implementation-2026-12-24`  
**Status:** source semantics documented; graph validator scope policy and production renderer remain unimplemented/unvalidated  
**Scope:** contract and source audit only. No C renderer, AudioWorklet, preset, firmware or UI changes.

## 1. Executive result

The first-slice main-audio topology can be described without assigning numeric IDs:

`VCO1/2/3.OUT (PER_VOICE)` and `NOISE.OUT (GLOBAL)` → `MIX.IN1/2/3/4 (PER_VOICE)` → `MIX.OUT` → `VCF.IN` → `VCF.OUT` → `VCA.IN` → `VCA.OUT` → `OUT.IN`.

The endpoint semantics are:
- Each MIX input accepts at most one graph cable. No two sources are summed on the same input.
- The four distinct 984 input channels are summed by the mixer, retaining the existing divide-by-three normalization.
- NOISE is a global per-sample source broadcast into each voice's MIX.IN4 processing; the same generated noise sample is reused for each voice during that output sample.
- The first executable graph module inventory is exactly VCO1, VCO2, VCO3, NOISE, MIX, VCF, VCA and OUT.
- KBD, SEQ, S960, ARP, LFO, EG and FX are not first-slice main-audio graph modules. Legacy control/modulation aliases remain in their separate legacy namespace. FX remains excluded.

## 2. Source evidence: 984 summing and attenuation

In `engine-c/m55_dsp.c`, the render loop obtains one noise sample before entering the per-voice loop. For each active voice, it passes:
- VCO1 sample × `mix[0]`;
- VCO2 sample × `mix[1]`;
- VCO3 sample × `mix[2]`;
- the frame's shared noise sample × `noise_mix`;

to `m55_984_process_sample()`, then divides its result by `3.0f`.

The C module `engine-c/modules/m55_984.c` adds its four finite input values. The divide-by-three normalization is performed by the caller, not by the 984 module itself.

The JavaScript worklet mirrors the same construction: one `noise` value per output frame; each voice calls `mixer984(vco1*mix[0], vco2*mix[1], vco3*mix[2], noise*noiseMix) / 3`.

This confirms the 984 channel sum and the shared-noise sampling behavior. It does **not** prove the target graph runtime's unconnected-input behavior, because the current legacy renderer still supplies all four mixer arguments from patch parameters rather than an explicit graph connection list.

## 3. MIX endpoint contract

| Endpoint | Direction | Type | Scope | maxFanIn | allowSumming | Meaning |
|---|---|---|---|---:|---|---|
| MIX.IN1 | IN | AUDIO | PER_VOICE | 1 | false | VCO1 path; apply mix[0] only when connected |
| MIX.IN2 | IN | AUDIO | PER_VOICE | 1 | false | VCO2 path; apply mix[1] only when connected |
| MIX.IN3 | IN | AUDIO | PER_VOICE | 1 | false | VCO3 path; apply mix[2] only when connected |
| MIX.IN4 | IN | AUDIO | PER_VOICE | 1 | false | NOISE path; apply noiseMix only when connected |
| MIX.OUT | OUT | AUDIO | PER_VOICE | — | — | Four-channel 984 result divided by 3 |

Normative rules:
1. One cable maximum per individual MIX input.
2. Multiple different MIX inputs may be connected simultaneously.
3. The 984 sums the four channel values and preserves `sum / 3`.
4. No graph-level multi-cable fan-in is permitted on an individual MIX input.
5. An unconnected input contributes exact zero in the future graph runtime. This is the target contract from R-01, not a claim about current legacy renderer behavior.
6. Attenuation is applied to its own connected input only; a level parameter must not create a connection.

## 4. NOISE scope and broadcast

`NOISE.OUT` is GLOBAL. `MIX.IN4` is PER_VOICE. The intended connection is a global-to-per-voice broadcast: one graph edge fans the same source sample into the corresponding input of each active voice's MIX instance.

 This is not eight graph edges and does not imply eight independent noise generators. The existing C and JS renderers both generate one noise sample per output frame before the voice loop and reuse that sample for each voice's 984 call.

**Validator cross-check against PR #134:** the v1.1 contract explicitly allows GLOBAL → PER_VOICE as read-only broadcast, and both its C and JS validators implement that policy by rejecting only PER_VOICE → GLOBAL when the destination lacks VOICE_SUM. The generic fixture includes a GLOBAL → PER_VOICE case, but that example is CV rather than AUDIO. Thus the general scope rule is present in the design validator; the specific AUDIO NOISE.OUT → MIX.IN4 case still needs an explicit AUDIO fixture case when validator integration is authorized. The validator is not present on this Gate R implementation branch and has not been integrated here.

A later validator integration test should cover:
- GLOBAL NOISE.OUT → PER_VOICE MIX.IN4 with AUDIO accepted;
- PER_VOICE VCO.OUT → PER_VOICE MIX.IN1/2/3 with AUDIO accepted;
- PER_VOICE → GLOBAL accepted at OUT.IN only with VOICE_SUM;
- no implicit broadcast or aggregation for unrelated signal types or destinations.

No validator implementation is added in this Gate R branch.

## 5. First-slice module inventory

| Module | First-slice main-audio graph? | Reason |
|---|---|---|
| VCO1, VCO2, VCO3 | Yes | Per-voice oscillator audio sources |
| NOISE | Yes | Global audio source to MIX.IN4 |
| MIX (984) | Yes | Four-channel audio summing |
| VCF | Yes | Per-voice filter stage |
| VCA | Yes | Per-voice amplifier stage |
| OUT | Yes | Global output and voice aggregation |
| KBD | No | Control/event source, not a first-slice main-audio module |
| SEQ | No | Control/event source |
| S960 | No | Sample instrument scope is outside first-slice topology |
| ARP | No | Control/event source |
| LFO | No | Legacy/global modulation source for this gate |
| EG | No | Per-voice control source for this gate |
| FX | No | Explicitly excluded from first executable graph |

The wider product/UI inventory may continue to expose those modules. Their absence from this first-slice graph is intentional and must not be interpreted as a missing legacy alias. Legacy modulation/control endpoints remain in the legacy namespace and are not silently promoted into graph ports.

## 6. Validation added

`tests/patchgraph_mix_noise_semantics_contract.test.js` checks:
- the proposed one-edge-per-MIX-input policy;
- the separation between per-input fan-in and summing across distinct 984 channels;
- the C source's shared per-frame noise sample, per-voice input scaling and `/3.0f` normalization;
- the matching JavaScript worklet behavior;
- the exact first-slice module inventory and explicit FX exclusion.

This is a source/contract regression test. It does not execute a future PatchGraph renderer or the generic v1.1 graph validator.

## 7. Remaining R-05 blockers

1. Confirm and document the generic validator's GLOBAL → PER_VOICE broadcast rule before validator integration; current source evidence establishes engine behavior, not generic validator support.
2. Complete the canonical endpoint registry with every endpoint's direction, signal type, scope, fan-in, aggregation and runtime semantics, keeping numeric IDs blank.
3. Reconcile all semantic rules (MIX, NOISE broadcast, OUT.IN voice aggregation, VCF/VCA chain) into one reviewable registry table and one normative contract.
4. Obtain explicit owner approval before numeric IDs are proposed or frozen.

**Disposition:** MIX and NOISE semantics are now source-backed and the target contract is explicit. R-05 remains BLOCKED; no numeric IDs or renderer authorization are implied.


## 8. Cross-check against the separate v1.1 validator design

The separate PR #134 C and JS validator sources explicitly allow GLOBAL → PER_VOICE and reject PER_VOICE → GLOBAL unless the destination declares VOICE_SUM. The shared v1.1 fixture contains a GLOBAL → PER_VOICE case, but that example uses CV. The generic scope policy is therefore present and tested in the design branch; an AUDIO-specific NOISE.OUT → MIX.IN4 fixture case remains a follow-up validation item for the later validator-integration phase.

This does not change the Gate R boundary: PR #134 remains separate, no validator code was copied into this implementation branch, and no production renderer was implemented.
