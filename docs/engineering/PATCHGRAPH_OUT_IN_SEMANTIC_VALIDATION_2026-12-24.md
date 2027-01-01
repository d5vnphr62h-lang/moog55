# PatchGraph OUT.IN — semantic validation record

**Date:** 2026-12-24  
**Branch:** `feature/patchgraph-runtime-implementation-2026-12-24`  
**Status:** source semantics validated; generic v1.1 fixture mismatch confirmed; production graph registry not implemented  
**Scope:** contract/source validation only. No renderer, AudioWorklet, firmware, preset or production behavior changes.

## 1. Finding

The production C engine and browser worklet agree on the current polyphonic output reduction, but the operation is more specific than an unqualified arithmetic sum.

For each rendered sample they:
1. visit the configured voice range (8 voices in poly mode, 1 in mono mode);
2. count a voice as active unless its envelope stage is IDLE and its gate is false (therefore release-tail voices remain included);
3. sum each included voice's post-VCF/post-VCA sample;
4. divide the sum by the square root of the active voice count, or output zero when the count is zero;
5. apply master gain and clamp the mono output to [-1, 1].

In notation:

`N = count(v where stage(v) != IDLE or gate(v) = true)`

`OUT = clamp(masterGain * (sum(voiceSample(v)) / sqrt(N)), -1, 1)` when `N > 0`, otherwise zero.

C evidence: `engine-c/m55_dsp.c`, render loop around the voice activity test and final `normalized` calculation.  
JS evidence: `web/m55-worklet.js`, corresponding activity test and `norm` calculation.

This is **power-normalized voice summation**, not an unscaled sum. It is also not graph cable fan-in.

## 2. Correct OUT.IN graph contract

The first-slice OUT input should be defined as:

| Property | Contract |
|---|---|
| Direction | IN |
| Signal type | AUDIO |
| Scope | GLOBAL |
| Graph cable fan-in | 1 |
| allowSumming | false |
| Aggregation | VOICE_SUM |
| Aggregation definition | Sum all included per-voice VCA samples, then divide by sqrt(active voice count) |
| Zero active voices | Exact zero before master gain |
| Post-aggregation | Apply master gain once, then clamp to the current mono output range |

One graph edge from `VCA.OUT (PER_VOICE)` to `OUT.IN (GLOBAL)` represents the voice stream. The runtime aggregation operates over voice instances behind that one edge. Eight active voices do **not** require eight graph cables.

The aggregation name `VOICE_SUM` may remain as the stable enum/token, but its normative definition must include the inverse-square-root normalization above. Do not interpret it as plain `sum()`.

## 3. Generic v1.1 fixture mismatch

The generic design fixture currently declares its global voice-sum input with:
- `allowSumming: true`
- `maxFanIn: 8`

That fixture entry models multiple graph cables being summed into a port. It is therefore not a valid production OUT.IN definition. It must not be copied into the Moog55 endpoint registry or used to infer that OUT.IN accepts eight independent graph edges.

The generic fixture and its generic `fanin_allow_explicit_summing` case can remain as a general planner example. This record does not modify PR #134 or its design fixture.

## 4. Validation performed

Added `tests/patchgraph_out_semantics_contract.test.js` to validate:
- a production-shaped OUT.IN registry entry with GLOBAL/AUDIO/VOICE_SUM, `maxFanIn=1`, and `allowSumming=false` is accepted by the graph validator;
- one PER_VOICE → GLOBAL edge is accepted when VOICE_SUM is explicit;
- a second distinct edge into OUT.IN is rejected with FANIN_LIMIT;
- the generic v1.1 fixture's 8-cable fan-in declaration is identified as different from production OUT.IN;
- C and JS production renderers retain matching active-voice inclusion and inverse-square-root normalization expressions.

This is a contract/source regression test, not a graph renderer test. It does not prove that a future PatchGraph renderer implements the aggregation.

## 5. Boundaries and remaining work

- No production OUT.IN graph registry exists yet; numeric IDs remain unfrozen.
- The graph validator checks graph-edge fan-in and scope, but does not execute voice aggregation.
- A future renderer must implement the stated reduction once per sample and preserve C/JS parity.
- Keep the generic fixture unchanged unless its owner separately chooses to revise its generic test case.
- R-05 remains blocked pending the complete canonical semantic registry and owner approval.

**Disposition:** OUT.IN semantics are now source-backed and unambiguous: one graph edge, power-normalized aggregation across active voice instances, no graph-level summing of multiple cables.
