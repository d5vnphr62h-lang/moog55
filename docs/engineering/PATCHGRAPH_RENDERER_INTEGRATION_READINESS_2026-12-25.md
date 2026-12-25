# PatchGraph renderer integration readiness — source inspection

**Date:** 2026-12-25  
**Status:** analysis only; no renderer implementation authorized or performed  
**Inspected branch HEAD:** `c448c6d654a160ec07415f0b314722bcaf2d33f3`  
**Scope:** identify concrete integration seams and acceptance gates for a future, separately authorized renderer phase.

## 1. Executive finding

The existing C and JavaScript renderers remain fixed-path engines. The new `m55_legacy_adapter` C/JS sidecar is metadata plus scalar accumulation; it is not called by either production render loop and does not resolve source taps. The first-slice PatchGraph topology is not currently an executable graph. Do not describe the current implementation as renderer-integrated.

## 2. C renderer seams

Inspected files: `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c`.

- Public render entry point: `m55_engine_render_f32()`.
- Per-frame global work computes the LFO sample and one shared noise sample before entering the voice loop.
- Per-voice work advances the envelope, oscillator state and prior oscillator taps; current modulation routes are scanned and accumulated within the render loop.
- The 984 mixer is currently called with all three oscillator taps multiplied by `p->mix[]` and the global noise sample multiplied by `p->noise_mix`; its result is divided by 3.
- The VCF then processes that fixed mixer result; the VCA follows; voice samples are accumulated into the final output.
- `sanitize_patch()` compacts enabled/compatible legacy cables in-place and discards disabled/incompatible records. Therefore any future graph validation requiring the original records must occur before this sanitizer loses original indices or unsupported records.

Implication: the future graph path needs an explicit immutable compiled plan and an explicit activation boundary before render-time use. It cannot safely infer main-audio topology from the sanitized legacy cable array.

## 3. JavaScript renderer seams

Inspected file: `web/m55-worklet.js`.

- The worklet sanitizes the incoming cable array, truncating to `MAX_CABLES` and filtering disabled/incompatible routes.
- Its render method uses a fixed per-frame/per-voice sequence analogous to the C engine.
- Mixer inputs are currently assembled from oscillator taps and noise using the patch mix parameters; the legacy cable list is used for modulation destinations.
- The legacy adapter module is not imported or called by the worklet render path.

Implication: C and JS need the same graph activation and plan ownership semantics, not two independent interpretations of legacy cable data. The worklet callback must remain bounded and allocation-free.

## 4. Existing sidecar boundary

Inspected:
- `engine-c/m55_legacy_adapter.h/.c`
- `web/m55-legacy-adapter.js`

The sidecar:
- builds bounded route metadata and retains original cable indices/order;
- classifies route source tap, source/evaluation scope and destination transform;
- applies per-route scalar destination scaling to a caller-supplied source sample.

It explicitly does not:
- fetch live source samples from the engine;
- update the actual render loop's modulation accumulators;
- apply final destination clamps;
- execute main-audio graph edges;
- publish/own a compiled graph plan on the audio thread.

The current host tests validate metadata and scalar accumulation, not end-to-end rendering.

## 5. Required future architecture (proposal, not implementation)

1. **Pre-sanitize validation:** validate the original patch records and count before legacy compaction. Preserve current legacy behavior for the compatibility path.
2. **Compile off the audio thread:** produce a bounded immutable plan with validated endpoint references, edge order and the exact eight-module/fourteen-endpoint semantic contract.
3. **Ownership transfer:** publish the complete plan with the patch through a bounded ownership mechanism. Define lifetime, replacement, drop behavior and rollback before code.
4. **C and JS parity:** implement identical activation, graph routing, source tap timing, disconnected-input zeroing, NOISE broadcast, OUT.IN voice aggregation and legacy modulation isolation.
5. **Render execution:** only after plan validation and ownership transfer, route explicit main-audio endpoints through MIX → VCF → VCA → OUT. Do not reinterpret legacy AUDIO-rate modulation tuples as main-bus audio.
6. **Fallback and compatibility:** define what happens when a graph plan is absent or invalid; never silently promote an invalid graph to the fixed-path renderer while reporting it as accepted.
7. **Performance:** measure plan memory, patch queue memory, worst-case per-frame work and callback deadlines at supported sample rates and voice counts.

No step above is authorized by this analysis document.

## 6. Required render-level acceptance fixtures

At minimum, both C and JS must demonstrate:
- no cable / disconnected MIX input yields exact zero at that input regardless of nonzero `mix[]` or `noiseMix`;
- each of the four MIX channels independently changes the output when connected and is silent when disconnected;
- one GLOBAL NOISE edge broadcasts one shared frame sample to all active voice MIX.IN4 inputs;
- MIX retains the 984 sum/3 law;
- VCF.IN and VCA.IN enforce one-edge fan-in and exact-zero disconnected semantics;
- one OUT.IN edge performs the defined power-normalized aggregation, including release-tail voices;
- legacy CV/GATE/TRIGGER/FM/PWM/cutoff/gain routes preserve existing timing, scaling and accumulation order and are not double-executed as graph edges;
- invalid, duplicate, over-capacity, wrong-scope and disabled records fail/skip according to the agreed activation contract;
- C/JS sample traces match within an explicitly approved tolerance for every fixture;
- the 13 protected factory presets retain their existing identity and reference audio fingerprints unless a separate migration is approved.

A host pass must report the exact source SHA and fixture results. Browser smoke tests are not a substitute for C/JS render-trace parity; neither is physical FM-1 validation.

## 7. Open decisions before implementation

- Numeric ID proposal `PATCHGRAPH_NUMERIC_ID_PROPOSAL_2026-12-25.md` is not approved/frozen.
- The validator integration branch and generic v1.1 fixture remain separate; the AUDIO-specific NOISE.OUT → MIX.IN4 broadcast case still needs explicit fixture coverage when validator integration is authorized.
- The ownership/publication design for graph plans is not yet specified at implementation level.
- The exact graph activation/fallback contract and compatibility migration path need owner review.
- Renderer implementation requires explicit owner authorization. No code change is included here.

## 8. Disposition

Source inspection confirms the next technical phase is materially larger than wiring the sidecar into a loop: it requires graph-plan validation/ownership, separate main-audio edge execution, preserved legacy modulation semantics and render-level C/JS evidence. This document is a readiness analysis only. R-05 remains open for numeric ID approval; live renderer integration remains unimplemented.
