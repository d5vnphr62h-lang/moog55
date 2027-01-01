# Independent Technical Audit — M55 Option 2 (Gemini Review)

**Review date:** 2026-12-23  
**Repository:** `d5vnphr62h-lang/moog55`  
**PR:** [Draft #134](https://github.com/d5vnphr62h-lang/moog55/pull/134)  
**Design head audited in the supplied review:** `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`  
**PR head when processed:** `36dfe20c50b5e3abe4fa72f4b9c589149463b54d`  
**Base:** `main` at `1d26a9df839d86fc3f7d576098d504b62ca99c76`  
**Source:** Independent technical audit supplied by the owner.

## 1. Executive Verdict

The external audit gives **GO for the Option 2 design architecture and further validator/C11 contract work**, but **NO-GO for replacing the DSP audio path and for FM-1 hardware claims**.

That verdict is adopted with one important sequencing constraint: a C11 validator may be prepared as an isolated, non-runtime prototype, but implementation of a shared C/JS contract must wait until fan-in/summing, gain/headroom, voice/global scope and cable capacity are formally defined. Otherwise, unresolved product rules would become fixed in code.

The core decision remains unchanged:
- the user creates the audio cables;
- only explicit cables define the audio path;
- an unconnected audio input is silent;
- there is no hidden normalization, fixed route or fallback;
- all 13 factory patches remain protected and will be migrated separately later.

## 2. What the Audit Confirms

1. The design documentation makes clear that the JS graph validator is a control-thread planner, not an audio render graph.
2. The 13 protected factory patches do not contain a complete explicit main audio route through MIX → VCF → VCA → OUT.
3. The two existing AUDIO-type patch cables are oscillator-FM modulation connections, not the main audio path.
4. The FM-1 target benchmark is a plan. Without an official target build and measurements on real AC791N/pi32v2 hardware, hardware capacity remains UNKNOWN / NO-GO.
5. Existing baseline hashes are useful for source identity, but do not by themselves prove sound preservation after migration.

## 3. Four Contracts to Freeze Before the Real Audio Render Graph

### C-01 — Fan-in and Summing per Input

For each input port, explicitly define whether it:
- accepts at most one cable;
- accepts and internally sums multiple cables; or
- permits summing only through separate mixer channels.

Proposed safe v1 rule: no implicit summing on ordinary single-input ports. The 984 Mixer provides explicit separate inputs and is the intended summing module. This is a proposal for a decision, not an already approved implementation rule.

### C-02 — Gain Staging, Headroom and Clipping

Define:
- where cable gain/amount is applied;
- how MIX.IN1–IN4 are summed;
- whether and where the 984 Mixer applies level controls;
- internal headroom and over-range behavior;
- finite-value/NaN/Inf handling;
- any saturation/clipping and exact C/JS numerical semantics.

Do not introduce automatic 1/N normalization or `tanhf` soft clipping without an explicit product decision and measurable sound tests.

### C-03 — Voice and Global Scope

Every module and port receives an explicit scope: per-voice or global. Define behavior for connections across scopes. Possible policies are reject, explicit sum or a separate scope converter; do not implicitly select voice 0 or the active voices.

The first implementation remains focused on the current 8-voice engine. Global modules must not silently introduce a second monophonic render path.

### C-04 — Cable Capacity

The current engine specifies 12 cables per patch. An explicit main audio path with three VCOs, noise, mixer, VCF, VCA and output already uses 7 cables, before additional CV/FM/PWM/LFO connections.

The audit proposes investigating 24 or 32 as design options. Neither is an approved limit. Decide only after:
- defining global versus per-voice cable counting;
- measuring `sizeof` for patch data and graph workspace;
- worst-case RAM/CPU benchmarking on host and later target;
- defining explicit upper bounds for UI, patch schema and C11 arrays.

## 4. Graph Algorithm and Determinism

### G-01 — Module-Level Cycle Detection

The current planner builds a module graph by combining port edges at module level. This is conservative and simple for v1, but may reject cycles that are not real processing cycles at port/sub-block level when a module has multiple independent signal paths.

Decision required:
- **v1 option:** module-level cycle detection, with explicit documentation that this is intentionally conservative; or
- **later option:** port/sub-block graph with explicit internal dependencies per module.

Module-level detection may be acceptable for the first safe implementation if the limitation is visible in the error message and patch editor. The architecture must not imply that every port topology is supported.

### G-02 — Parallel Cables

Inspection of `web/m55-graph.js` shows:
- duplicate detection on exact `src:dst` pairs;
- adjacency deduplication on module pairs.

Therefore, two cables between the same modules but to different destination ports can be accepted without incrementing topological indegree twice. Existing tests do not yet include this positive case. Add a regression test such as `VCO1.OUT → MIX.IN1` and `VCO1.OUT → MIX.IN2`.

### G-03 — C/JS Tie-Breaker

The current JS planner sorts module names lexicographically. A C11 counterpart needs the same ordering explicitly defined. Recommended contract: fixed numeric module IDs, ascending as the tie-breaker, applied identically in JS and C. Do not rely on implicit object-key order or locale-dependent sorting.

## 5. Proposed C11 Validator/Planner Contract

For the future C11 counterpart:
- explicit integer `enum m55_graph_err_t`;
- at least these error classes: null pointer, registry, unknown port, direction, signal type, duplicate, self-loop, cycle, capacity, fan-in and scope mismatch;
- caller-owned `m55_graph_workspace_t` with fixed arrays;
- no `malloc`/heap allocation;
- no sorting or graph planning in the audio callback;
- error semantics and tie-breaking identical to JS;
- shared fixture data for C and JS tests.

Enum values and struct layout become final only after the port/module contract is defined; this document is a checklist, not an API freeze.

## 6. Additional Tests Before Integration

Add to the existing nine JS tests:
1. Parallel cables between the same modules but different ports: accept.
2. Fan-in: reject on single-input ports; allow on explicitly multi-input mixer channels as defined by contract.
3. Empty graph: validator accepts; after DSP integration, prove silence and no crash.
4. Bypass route VCO → VCA → OUT: MIX and VCF are not invoked.
5. Deterministic tie-breaking when input cable order is reversed.
6. Shared C/JS fixtures with identical error codes and module order.
7. Null/invalid options and malformed inputs.
8. Exact cable-capacity limit and limit + 1.
9. Scope mismatch and cross-scope policy.
10. Gain/headroom/clipping and non-finite boundary cases.

Tests 3 and 4 require the actual DSP render graph; the current abstract validator cannot prove them.

## 7. Migration Evidence for the 13 Protected Factory Patches

For each preset (slots 1–13), at minimum:
1. fixed MIDI event sequence (note-on, sustain/hold, note-off; fixed 48 kHz sample rate);
2. old-engine versus migrated-engine render under the same commit/build configuration;
3. RMS, peak, DC offset, maxAbsDiff and rmsDiff;
4. comparison of complete sample traces or a reproducible equivalent;
5. verification that slot number, name, all parameters and existing 16 CV/FM cables are preserved;
6. explicit cable delta adding only the required audio path;
7. reviewable migration fixture alongside the untouched original preset.

A render hash is an identifier, not standalone proof of perceptual equivalence. The dry DSP baseline and any post-FX/output baseline must be identified separately.

### Hash Correction in the Supplied Audit

The supplied review lists a source hash for slot 7 that differs from the repository baseline. A direct GitHub fetch of `main:patches/07-jarre-modular-fx.json` confirms the Git blob SHA:

`2595f26387dfe3890d0a7f06246d065eded4be7a`

This is also the value in `docs/architecture/FACTORY_PRESET_BASELINE.md`. The differing hash in the supplied review is therefore a typo in that review, not in the repository baseline.

## 8. FM-1 Real-Time Go/No-Go

The external audit confirms the existing benchmark approach. Minimum target evidence:
- official AC791N/pi32v2 SDK build with exact toolchain and linker configuration recorded;
- 8 voices and the maximum approved graph;
- 48 kHz and supported block sizes 128/256/480;
- callback budget as a percentage of the actual available deadline;
- average, p95, p99 and maximum;
- zero deadline misses, underruns and queue drops during at least a 30-minute soak;
- linker map, stack/heap high-water marks and proof of zero heap allocations in the audio callback.

The 70% deadline limit remains a target from the existing plan; the actual available target deadline must be measured. x86 and WASM results are not hardware evidence.

## 9. Prioritized Follow-up

| Priority | Action | Gate |
|---|---|---|
| P0 | Formally decide fan-in, gain/headroom, scope and capacity | No renderer implementation before approval |
| P0 | Canonical port/module contract and numeric module-ID ordering | One source for C, JS and UI |
| P1 | Extend JS validator with fan-in, scope, options, capacity and parallel-cable tests | All graph contract tests green |
| P1 | Strict C11 validator/planner with caller-owned workspace | No heap; shared fixtures |
| P2 | C/JS parity for validation outcomes and topological order | Identical results |
| P3 | Actual audio render graph and explicit mixer/filter/VCA/output routing | Empty patch silent; bypass and mix routes proven |
| P4 | Offline migrator and trace comparison for all 13 factory patches | Acceptance evidence per slot |
| P5 | FM-1 SDK build and physical target measurements | Target Go/No-Go |

## 10. Governance

- PR #134 remains Draft and unmerged.
- No change to `main`.
- No merge, firmware flash or deployment.
- PRs #125, #128 and #129 remain untouched.
- `dsp-c/` remains frozen as the v0.3.1 reference.
- The 13 factory patches remain unchanged until explicit migration review.
- This audit is recorded as an external review; recommendations are not automatically owner-approved product decisions.
