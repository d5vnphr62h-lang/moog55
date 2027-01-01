# PatchGraph R-05 — endpoint registry and legacy adapter validation

**Date:** 2026-12-24  
**Status:** review findings recorded; R-05 remains BLOCKED / not approved for numeric freeze  
**Implementation branch:** `feature/patchgraph-runtime-implementation-2026-12-24`  
**Baseline:** PR #129 integration head `b3e14778434032dc74e7657f7f670bc6166ebb93`  
**Design reference:** PR #134 branch `claude/design-patchable-audio-path-2026-12-23`

## 1. Executive result

The proposed endpoint inventory is a useful semantic starting point, but it is **not yet a complete or internally consistent R-05 registry**. The design branch contains no complete legacy adapter matrix. The current v1.1 fixtures are generic planner fixtures, not a production Moog endpoint registry and not evidence that the legacy adapter is covered.

**Disposition:**
- Main-audio endpoint families: conditionally accepted as a semantic inventory, subject to the corrections in section 4.
- Legacy modulation/control routing: keep in the legacy path; do not map it to the main-audio graph.
- Legacy adapter matrix: absent; this document supplies the complete source-backed tuple classification required for the next review.
- Numeric module and port IDs: remain unassigned and unfrozen.
- R-05: not signed off.

No renderer, AudioWorklet, production adapter, firmware or preset was changed.

## 2. Source baseline and method

Compared the PR #134 endpoint review and v1.1 contract/fixtures with the PR #129 integration source:
- `engine-c/m55_dsp.h`: legacy enum values and cable structure;
- `engine-c/m55_dsp.c:m55_cable_compatible()`: exact legal source/destination/signal combinations;
- `engine-c/m55_dsp.c:m55_engine_render_f32()`: current modulation application and legacy audio chain;
- `web/model.js`: `SRC_MAP`, `DST_MAP`, `TYPE_MAP`, `toEngine()` and `connections()`;
- `web/m55-worklet.js`: matching legacy JS source/destination/signal constants and compatibility rules;
- PR #134 `PATCHGRAPH_CONTRACT_V1_1.md`, `PATCHGRAPH_ENDPOINT_REGISTRY_REVIEW_2026-12-24.md`, `tests/fixtures/patchgraph_v1_1.json`, `engine-c/m55_graph.c`, and `web/m55-graph.js`.

This is a source/contract audit. It is not a claim that the graph validator has been ported to the implementation branch or that a production adapter exists.

## 3. Complete legacy adapter classification

### 3.1 Legacy enum values — preserve unchanged

**Sources**

| Value | Legacy source | Scope / semantics |
|---:|---|---|
| 0 | VCO1.OUT | Per-voice oscillator tap |
| 1 | VCO2.OUT | Per-voice oscillator tap |
| 2 | VCO3.OUT | Per-voice oscillator tap |
| 3 | LFO.OUT | Global LFO |
| 4 | EG1.OUT | Per-voice envelope |
| 5 | NOISE.OUT | Global noise generator |
| 6 | VCF.OUT | Per-voice filter output |
| 7 | TRIG1 | Voice trigger source |
| 8 | EXT1 | Global external CV |
| 9 | EXT2 | Global external CV |

**Destinations**

| Value | Legacy destination | Semantics |
|---:|---|---|
| 0 | VCO1.1V/OCT | Pitch CV |
| 1 | VCO1.LIN.FM | Audio-rate frequency modulation |
| 2 | VCO2.1V/OCT | Pitch CV |
| 3 | VCO2.LIN.FM | Audio-rate frequency modulation |
| 4 | VCO3.1V/OCT | Pitch CV |
| 5 | VCF.CUTOFF | Cutoff modulation |
| 6 | VCA.GAIN | Gain modulation |
| 7 | LFO.RATE | Global rate control; voice-derived sources use voice 0 |
| 8 | VCO1.PWM | PWM modulation |
| 9 | VCO2.PWM | PWM modulation |
| 10 | VCO3.PWM | PWM modulation |

The source and destination values are separate enum namespaces. Neither value may be reused as a globally unique PatchGraph port ID.

### 3.2 Complete legal tuple matrix

The complete legal matrix below is derived from the exact PR #129 `m55_cable_compatible(src,dst,type)` implementation. A tuple is always the full `(legacy source, legacy destination, signal type)`; it is not just a source/destination pair.

| Signal type | Legacy source set | Legacy destination set | Legal tuple count | Adapter disposition |
|---|---|---|---:|---|
| AUDIO | VCO1.OUT, VCO2.OUT, VCO3.OUT, NOISE.OUT, VCF.OUT | VCO1.LIN.FM, VCO2.LIN.FM, VCF.CUTOFF, VCA.GAIN | 20 | Legacy modulation path only |
| CV → LFO.RATE | LFO.OUT, EG1.OUT, VCO1.OUT, VCO2.OUT, VCO3.OUT, VCF.OUT, TRIG1, EXT1, EXT2 | LFO.RATE | 9 | Legacy global-control path only |
| CV → other destinations | LFO.OUT, EG1.OUT, VCO1.OUT, VCO2.OUT, VCO3.OUT, VCF.OUT, EXT1, EXT2 | VCO1.1V/OCT, VCO2.1V/OCT, VCO3.1V/OCT, VCO1.PWM, VCO2.PWM, VCO3.PWM, VCF.CUTOFF, VCA.GAIN | 64 | Legacy modulation path only |
| GATE | LFO.OUT, EG1.OUT, TRIG1 | VCF.CUTOFF, VCA.GAIN, LFO.RATE | 9 | Legacy control path only |
| TRIGGER | LFO.OUT, EG1.OUT, TRIG1 | VCF.CUTOFF, VCA.GAIN, LFO.RATE | 9 | Legacy control path only |
| **Total** | | | **111** | **All remain outside main-audio graph** |

The 111 count includes the separate signal-type identity. In particular, AUDIO, CV, GATE and TRIGGER tuples sharing a source/destination pair remain distinct legacy cable meanings.

### 3.3 Adapter mapping rule

For every legal tuple above, the adapter disposition is deliberately:

`(src, dst, signal_type) → LEGACY_MOD_CONTROL_ROUTE`

It must preserve:
- original source enum, destination enum and signal type;
- cable amount and enabled state;
- original cable-array index;
- existing source sampling/scope behavior;
- existing destination scaling and accumulation behavior.

It must **not** map any of those 111 tuples to MIX.IN1–IN4, VCF.IN, VCA.IN or OUT.IN. The legacy AUDIO signal enum includes audio-rate modulation and is not a main-audio-bus type.

The first PatchGraph main-audio path is a separate typed topology with its own explicit endpoints and cable representation. Do not silently reinterpret the old patch-cable schema as the new graph schema. A future migration/import path must explicitly classify records and reject ambiguous or unsupported mappings rather than guess.

### 3.4 JS model cross-check

The PR #129 `web/model.js` maps legacy cable endpoints through `SRC_MAP`, `DST_MAP` and `TYPE_MAP`, then serializes these as the old engine cable fields. Its `connections()` function also synthesizes VCO/Noise → MIX → VCF → VCA → OUT links from parameters and fixed rules.

Those synthesized UI links are not an explicit saved main-audio cable array. This confirms that the new main-audio graph cannot be obtained by merely relabeling the current legacy `patch.cables` array. The serialization and migration boundary must be specified before any implementation.

## 4. Endpoint registry validation findings

### Finding R05-01 — OUT.IN fan-in semantics are inconsistent

The endpoint proposal lists OUT.IN as `GLOBAL / VOICE_SUM` with `maxFanIn = 1` and `allowSumming = false` by implication. The v1.1 fixture instead declares the VOICE_SUM input with `allowSumming = true` and `maxFanIn = 8`.

These values describe different semantics. Under v1.1, fan-in counts cable records into the port; voice aggregation is the runtime operation applied to a PER_VOICE → GLOBAL edge. It does not automatically mean eight graph cable records are needed.

**Required correction:** define whether OUT.IN accepts one graph edge whose runtime operation sums all active voice instances, or multiple independent graph edges. The recommended contract is one cable edge with runtime VOICE_SUM over voice instances: `maxFanIn = 1`, `allowSumming = false`, `aggregation = VOICE_SUM`. Update the generic fixture only if its case is intended to model this production endpoint; otherwise rename/document it as a different generic fan-in example. Do not use maxFanIn=8 to mean eight voices.

### Finding R05-02 — MIX input semantics are underspecified at cable level

The proposal says each MIX.IN channel has fan-in 1 and that distinct channels sum in the 984. That is consistent with the v1.1 validator. However, the document must state that each input has exactly one cable edge, and that multiple source modules are not combined on a single input. Summing occurs only across the four physical 984 channels.

### Finding R05-03 — source/output aliases are not fully enumerated

The endpoint inventory only lists the first main-audio aliases. It does not yet provide a complete typed endpoint catalogue for any source that is also exposed to the legacy modulation/control path.

The separation rule in section 3 resolves this without requiring all legacy aliases to be placed into the new graph registry: legacy-only endpoints remain in the legacy namespace and are not graph ports. The registry must state this explicitly, so no implementer assumes an omitted legacy alias is an accidental omission.

### Finding R05-04 — module inventory is larger than the first graph slice

The candidate module list includes KBD, SEQ, S960, ARP, LFO, EG and FX, but the first executable main-audio topology only needs VCO1–3, NOISE, MIX, VCF, VCA and OUT. Control sources remain legacy-routed; FX is excluded.

**Required correction:** distinguish (a) first executable audio-graph module IDs from (b) modules represented in the wider product/UI model. Do not reserve or publish IDs for modules that have no first-slice graph endpoint contract unless the persistence/versioning plan explicitly requires that reservation.

### Finding R05-05 — adapter coverage is absent from shared fixtures

The shared v1.1 fixtures validate generic graph topology only. They do not cover legacy modulation/control compatibility.

**Correction artifacts added:** `tests/fixtures/legacy_adapter_v1.json` records all 111 legal tuples and exhaustively enumerates the 329 rejected combinations in the valid legacy enum Cartesian product (10 sources × 11 destinations × 4 signal types), plus three invalid-enum boundary cases. The fixture is separate from generic PatchGraph v1.1 topology fixtures. `tests/legacy_adapter_parity.test.js` runs every tuple through the PR #129 C compatibility function and the JS worklet compatibility function; `tests/legacy_adapter_c_probe.c` provides the C probe. GitHub Actions run #51477471406 passed all 443 C expected-result checks, all 443 JS expected-result checks and all 443 C/JS parity checks.

### Finding R05-06 — graph validator is not an adapter

The v1.1 planner validates port existence, direction, signal type, scope, fan-in, cycles and capacity. It does not implement legacy tuple translation, legacy scaling, source tap selection, or destination modulation semantics. Passing a graph cable through the planner does not prove that the legacy adapter is correct.

## 5. Corrected semantic registry proposal — no numeric IDs

This is the recommended first-slice semantic inventory. Numeric module and port IDs remain intentionally blank.

| Module | Endpoint | Direction | Type | Scope | Fan-in | Aggregation | Runtime contract |
|---|---|---|---|---|---:|---|---|
| VCO1 | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | Oscillator audio bus; distinct from legacy modulation tap |
| VCO2 | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | Same |
| VCO3 | AUDIO.OUT | OUT | AUDIO | PER_VOICE | — | — | Same |
| NOISE | AUDIO.OUT | OUT | AUDIO | GLOBAL | — | — | Read-only broadcast to each voice's connected MIX input |
| MIX | IN1 | IN | AUDIO | PER_VOICE | 1 | NONE | Attenuated by mix[0] only when connected |
| MIX | IN2 | IN | AUDIO | PER_VOICE | 1 | NONE | Attenuated by mix[1] only when connected |
| MIX | IN3 | IN | AUDIO | PER_VOICE | 1 | NONE | Attenuated by mix[2] only when connected |
| MIX | IN4 | IN | AUDIO | PER_VOICE | 1 | NONE | Attenuated by noiseMix only when connected |
| MIX | OUT | OUT | AUDIO | PER_VOICE | — | — | 984 sum/3 |
| VCF | IN | IN | AUDIO | PER_VOICE | 1 | NONE | Unconnected input is exact zero |
| VCF | OUT | OUT | AUDIO | PER_VOICE | — | — | Per-voice filter output |
| VCA | IN | IN | AUDIO | PER_VOICE | 1 | NONE | Unconnected input is exact zero |
| VCA | OUT | OUT | AUDIO | PER_VOICE | — | — | Per-voice VCA output |
| OUT | IN | IN | AUDIO | GLOBAL | 1 | VOICE_SUM | One edge aggregates all voice instances |

This inventory describes 14 endpoints. It deliberately omits all legacy control/modulation aliases and FX. Those remain outside the first graph.

## 6. Required adapter fixture coverage

The follow-up fixture should be generated from the source-backed tuple matrix, not hand-maintained independently.

Required positive coverage:
- all 20 AUDIO tuples;
- all 9 CV → LFO.RATE tuples;
- all 64 other CV tuples;
- all 9 GATE tuples;
- all 9 TRIGGER tuples.

Required negative coverage:
- every source/destination/type combination not accepted by `m55_cable_compatible()`;
- especially AUDIO → VCO1.1V/OCT, AUDIO → PWM, NOISE → LFO.RATE as CV if not permitted, and invalid enum values;
- disabled and zero-amount records retain their existing legacy semantics;
- no legal legacy tuple is emitted as a PatchGraph main-audio edge.

C and JS must produce identical classification and preserve tuple identity and cable index. The test should compare exact behavior against the PR #129 baseline compatibility function, not only compare two newly written tables against each other.

## 7. R-05 exit criteria

R-05 can be proposed for owner approval only after:
1. OUT.IN aggregation/fan-in semantics are corrected and consistent across registry, contract and fixtures.
2. First-slice graph module inventory is separated from the broader product module inventory.
3. The 111-tuple legacy matrix is represented in a shared, reviewable fixture.
4. C and JS adapter classification parity is tested against the PR #129 compatibility behavior.
5. The main-audio graph schema is explicitly distinct from legacy modulation/control cables.
6. All semantic endpoint definitions are complete, including direction, signal type, scope, fan-in, aggregation and runtime behavior.
7. Only then are numeric module/port IDs proposed, checked for uniqueness and append-only compatibility, and submitted for explicit owner approval.

## 8. Final audit disposition

**R-05: BLOCKED — not approved for numeric ID freeze.**

The current endpoint proposal is not ready to freeze. The most concrete internal inconsistency is OUT.IN fan-in/VOICE_SUM. More fundamentally, the legacy adapter matrix was not present in the proposal or generic planner fixtures. The 111 legal legacy tuples can be classified safely as legacy modulation/control routes, but the actual C/JS adapter fixture and parity test do not yet exist.

No source code or production behavior was changed in this audit. No PR was opened, merged or retargeted. No factory preset, firmware, licence or hardware state was touched.


## 7. Shared adapter fixture artifact

The first shared fixture artifact is committed at `tests/fixtures/legacy_adapter_v1.json` on the implementation branch. It contains exactly 111 legal legacy tuples and 8 negative tuples. Every legal tuple expects `LEGACY_MOD_CONTROL_ROUTE`; every negative tuple expects `REJECT`. The fixture explicitly asserts that none of the legal legacy routes is a main-audio graph edge. This records the source-derived matrix without assigning PatchGraph numeric module/port IDs and without changing PR #129's integration baseline.

The fixture has not yet been consumed by executable C and JavaScript parity tests. Until those tests are wired and run, fixture creation is complete but adapter parity acceptance remains open.


## 9. Executed adapter parity gate

The shared fixture now contains 111 legal tuples and 332 negative tuples: all 329 rejected combinations inside the valid enum Cartesian product, plus invalid source, destination and signal-type boundary values. The test runner compiles `m55_cable_compatible()` from the PR #129 baseline with strict C11 warnings-as-errors and invokes the JavaScript `M.cableCompatible()` implementation against the same fixture.

GitHub Actions host validation on PR #139, commit `0267f3be0d164acf240da6a77f5dc490507ce4f7`, run #51477471406, completed successfully. Results from the run log: 443/443 C expected-result checks passed; 443/443 JS expected-result checks passed; 443/443 C/JS parity checks passed. All 111 legal routes remain classified as legacy modulation/control routes; zero are promoted to main-audio graph edges.

This closes the adapter classification/parity test gap. It does not by itself resolve the OUT.IN VOICE_SUM/fan-in inconsistency or complete the canonical endpoint registry. R-05 therefore remains blocked from numeric ID freeze and requires the remaining semantic corrections and explicit owner approval.


## 10. OUT.IN semantic validation addendum (2026-12-24)

The follow-up source check resolves the key ambiguity in R05-01. Production C and JS do not perform an unscaled voice sum: they include each voice unless it is both IDLE and ungated, sum the included post-VCA voice samples, divide by `sqrt(active_voice_count)` (or return zero when no voices are active), then apply master gain and clamp. Release-tail voices remain included. The exact contract is recorded in [PATCHGRAPH_OUT_IN_SEMANTIC_VALIDATION_2026-12-24.md](PATCHGRAPH_OUT_IN_SEMANTIC_VALIDATION_2026-12-24.md).

The production graph endpoint must therefore be GLOBAL/AUDIO/VOICE_SUM with **one graph cable maximum**: `maxFanIn=1`, `allowSumming=false`. The `VOICE_SUM` operation is power-normalized across active voice instances; it is not graph-level multi-cable summing. The generic PR #134 v1.1 fixture's `allowSumming=true`, `maxFanIn=8` entry is a generic fan-in example and must not be copied as the Moog55 OUT.IN production contract.

A new contract test validates one-edge acceptance, second-edge FANIN_LIMIT rejection, distinction from the generic fixture, and matching C/JS source expressions. This does not implement or test a future graph renderer. R-05 remains blocked pending the full canonical endpoint registry and owner approval.


## 11. MIX / NOISE / first-slice semantic validation (2026-12-24)

The follow-up source audit now resolves the target contract for R05-02 and R05-04. Each of MIX.IN1–IN4 has one cable maximum (`maxFanIn=1`, `allowSumming=false`); multiple distinct 984 channels may be connected and are summed by the 984, retaining the existing `sum / 3` normalization. Attenuation belongs to its own input and does not create a connection. An unconnected input is target-contract zero, but this is not claimed as current legacy renderer behavior because the legacy engine still feeds all four 984 arguments from patch parameters.

C and JS source both generate one noise sample per output frame before the per-voice loop and reuse it for each voice's MIX.IN4 processing. Therefore NOISE.OUT is GLOBAL and the intended GLOBAL → PER_VOICE connection is a broadcast, not eight graph edges or eight independent noise generators. The future graph validator must explicitly support/test that scope direction; existing source evidence does not establish that the generic v1.1 validator currently does.

The first executable main-audio graph inventory is VCO1, VCO2, VCO3, NOISE, MIX, VCF, VCA and OUT. KBD, SEQ, S960, ARP, LFO, EG and FX remain outside this first graph slice; legacy modulation/control aliases stay in their own namespace. FX remains excluded.

See [MIX, NOISE scope and first-slice validation](PATCHGRAPH_MIX_NOISE_SCOPE_AND_FIRST_SLICE_VALIDATION_2026-12-24.md). A source/contract regression test was added to host CI. R-05 remains blocked pending canonical registry consolidation, validator broadcast-rule validation and owner approval.


## 12. Validator scope-policy cross-check (2026-12-24)

The separate PR #134 v1.1 contract explicitly allows GLOBAL → PER_VOICE as read-only broadcast. Its C and JS validators enforce the reverse-direction restriction (PER_VOICE → GLOBAL requires destination VOICE_SUM), and the shared fixture contains a GLOBAL → PER_VOICE example. That fixture case is CV, not AUDIO. The generic scope policy is therefore present and exercised in the design branch, while an AUDIO-specific NOISE.OUT → MIX.IN4 fixture case remains a follow-up item for validator integration.

The Gate R implementation branch does not contain the generic graph validator, so no validator code was copied or integrated. The MIX/NOISE source audit and contract remain separate from future validator integration.


## 13. Consolidated semantic registry candidate

The full first-slice semantic endpoint table is consolidated in [PATCHGRAPH_FIRST_SLICE_SEMANTIC_ENDPOINT_REGISTRY_2026-12-24.md](PATCHGRAPH_FIRST_SLICE_SEMANTIC_ENDPOINT_REGISTRY_2026-12-24.md): 8 modules and 14 endpoints, with direction, signal type, scope, fan-in, aggregation and runtime behavior. Numeric IDs remain deliberately unassigned. This is a review candidate only, not owner approval.


## 14. Runtime sidecar implementation and current-head validation (2026-12-24)

Sections 1–13 above record the earlier audit and classification-only state at the time those findings were written. They are retained as audit history. The implementation status has since advanced:

- `engine-c/m55_legacy_adapter.h/.c` and `web/m55-legacy-adapter.js` now implement a bounded sidecar route-plan mapper and destination accumulator.
- The mapper preserves original cable indices, source/destination/signal enums, enabled state, Float32-sanitized amount and stable accepted-route order; it classifies disabled, incompatible and active records and assigns symbolic source-tap, source/evaluation-scope and destination-transform metadata.
- The accumulator applies the source-derived scaling for CV octaves, linear FM Hz, PWM delta, VCF cutoff octaves, VCA gain addition and LFO-rate Hz. It accepts a caller-supplied source sample; it does not fetch live engine taps, apply final destination clamps, render audio or run in the audio callback.
- The 12-record input bound is retained. The 111 legal legacy tuples remain in the legacy modulation/control namespace; none is promoted to a main-audio graph edge.

Exact current PR #139 head `efb5a3a8a96dc940a6fd2ad3075b0a0c9215cb40` passed host validation in run [#51530821707](https://github.com/d5vnphr62h-lang/moog55/actions/runs/51530821707). Step 16 passed 443/443 exhaustive C/JS route classification and metadata checks, 8/8 source-tap/transform metadata cases, 8/8 source-derived numeric references, 8/8 C/JS scaling cases, additive multi-route accumulation, stable order, original-index preservation and the 12-cable bound. Pages build/artifact run [#51530821741](https://github.com/d5vnphr62h-lang/moog55/actions/runs/51530821741) succeeded; deployment was skipped.

**Current disposition:** bounded sidecar metadata and accumulation are implemented and host-tested. Live source-tap retrieval, end-to-end runtime trace parity, final destination clamps, validator integration and production renderer integration are not implemented. R-05 remains blocked pending explicit owner approval of the semantic endpoint registry. Numeric module/port IDs remain unassigned. This addendum supersedes any earlier status in this document that says the adapter implementation or runtime scaling tests do not yet exist.
