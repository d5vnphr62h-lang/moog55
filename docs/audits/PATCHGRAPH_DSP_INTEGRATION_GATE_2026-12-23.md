# PatchGraph DSP integration gate — 2026-12-23

**PR:** #134 (Draft; not merged)  
**Inspected head:** `a698fe32c1844bcf5b2903295a012cf5d1e9a9f3`  
**Scope:** PatchGraph Contract v1.1 DSP integration tests 9 and 10  
**Result:** test 9 fails by source-level execution trace; test 10 is blocked because no production graph renderer exists.

## Executive result

The C11 PatchGraph validator/planner is implemented and its host CI is green. It validates and orders topology, but it is not connected to `m55_engine_render_f32()`. The current C renderer still executes a fixed oscillator → 984 mixer → 904A filter → 902 VCA path.

These findings are not target-hardware results and are not a compiled runtime execution of the two DSP gates. They are a source-level audit of the exact PR head and production render path. No DSP source was changed during this audit.

## Test 9 — empty graph must produce exact silence

**Contract:** a patch with zero active audio connections must produce exactly `0.0f` at OUT.

**Result: FAIL / production behavior violates contract.**

Evidence in `engine-c/m55_dsp.c`, function `m55_engine_render_f32()`:

1. The render loop calculates all three oscillator samples for each active voice, independent of any AUDIO graph.
2. It calls `m55_984_process_sample(vco1 * mix[0], vco2 * mix[1], vco3 * mix[2], noise * noise_mix)` without checking for explicit AUDIO connections.
3. It passes that sum to `ladder_filter()`.
4. It applies `m55_902_gain()` and adds the result to the output mix.
5. The cable loop only applies the existing CV/modulation destinations; it does not construct the audio path.

Therefore setting `patch.cable_count = 0` does not disconnect the oscillator → mixer → filter → VCA route. A note-active patch can still produce nonzero output. Exact silence is not guaranteed.

This is a functional blocker, not a tolerance adjustment.

## Test 10 — explicit VCO1 → VCA → OUT bypass

**Contract:** the explicit route `VCO1.OUT → VCA.IN → OUT.IN` must produce the same output whether MIX and VCF modules are present in the registry or absent.

**Result: BLOCKED / cannot be truthfully executed against production DSP.**

Evidence:

- `engine-c/m55_graph.c` validates and plans port-level edges only.
- `engine-c/m55_graph.h` describes the planner as control-thread validation/planning; it exposes no audio execution API.
- `engine-c/m55_dsp.h` has no audio port registry, VCA audio input buffer, OUT audio input, or graph-plan ownership in `m55_engine_t`.
- `m55_engine_render_f32()` uses the fixed mixer/filter/VCA route and does not consume `m55_graph_plan_t`.

A test-only evaluator could simulate the desired bypass, but that would test the evaluator rather than the production renderer. Such a result must not be reported as a pass for this contract.

## Required implementation before these gates can pass

1. Add explicit AUDIO source/destination endpoints to the production C and JS engine contracts without renumbering existing modulation IDs.
2. Build/validate a graph plan on the patch/control thread and publish a bounded, immutable plan to the audio thread.
3. Add per-voice audio buffers and explicit processing for VCO, MIX, VCF, VCA and OUT. An unconnected input must be initialized to exact zero.
4. Execute modules strictly in the validated plan order; no heap allocation, graph sorting, or unbounded work in the audio callback.
5. Keep the existing fixed path out of the new renderer. No fallback or implicit normalization.
6. Add the two tests against the production render entry point:
   - zero active AUDIO cables → every output sample exactly `0.0f`;
   - explicit VCO1 → VCA → OUT → same sample trace with MIX/VCF registry entries included or omitted.
7. Then run C/JS parity, sanitizer and performance tests; separately validate all 13 factory-patch migrations.

## Governance

- No changes to `main`, factory preset files, `dsp-c/`, PR #125, #128 or #129.
- No merge, firmware flash or hardware deployment.
- No DSP implementation was changed as part of this gate audit.
