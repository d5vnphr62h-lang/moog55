# System 55 module completion plan — research proposal

**Date:** 2026-12-28  
**Baseline:** main at 1d26a9df839d86fc3f7d576098d504b62ca99c76  
**Status:** DESIGN PROPOSAL — source-backed research plan, not an implementation approval.  
**Related:** docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md, PR #17 historical catalogue/roadmap, PR #134 freely patchable audio-path design.

## 1. Objective

Close the gap between a System 55-inspired module catalogue and the modules that the current M55 engine can actually instantiate, route and render. Every enabled module and cable must have a real, tested effect. A module that is only catalogued or drawn must remain visibly planned/disabled and must reject unsupported connections.

The 1974 Moog catalogue is the historical reference. Later Behringer System 55 bundle additions and modern FM-1/browser conveniences must remain separately labelled. Do not claim circuit-exact emulation where the available sources only support a documented approximation.

## 2. Baseline facts and boundaries

The current mainline module-chain audit identifies:

- Three 921-like oscillator cores are active, but the complete 921A driver and 921B bank association are not represented as the historical architecture.
- 903A-style white/pink noise is an active source.
- 984 summing and 902 gain helpers are used in the active C render path.
- The 904A-style four-pole filter is active but remains inline in the engine rather than a fully independent graph module interface.
- A 911 C primitive exists, but the mainline audit says it is not yet the production render route's envelope state machine. A primitive test does not establish integration.
- 904B, 914, 911A, 961 and 962 are not established as complete production C modules by the mainline audit.
- 992/993 routing semantics, 994 multiples and 995 attenuation need explicit, source-backed port and signal-domain contracts.
- PR #134 proposes a freely patchable graph with explicit audio connections and no hidden/normalled default route. It remains a Draft; do not assume the graph design is merged or production-integrated.

Recheck the current source and PR head before implementing any item. The status table above is a research baseline, not a substitute for exact-head code review.

## 3. Historical module gaps to investigate

| Module family | Research question | Required output |
|---|---|---|
| 921A / 921B | How should the driver's internal pitch/PWM buses, bank membership, AC/DC linear FM, exponential FM and sync be represented? | Instance/bank model, typed internal bus semantics, source references and C/JS golden tests |
| 911 / 911A | How should switch-state S-TRIGGER behavior, T1/T2/Esus/T3 contour and dual delayed trigger channels be represented? | Explicit gate/switch/trigger contract, state diagrams, boundary tests and render integration plan |
| 904A | How should the active inline ladder kernel be exposed as an independent instance without changing existing patch sound unexpectedly? | Parameter/state API, compatibility fixtures and parity tolerances |
| 904B | What HPF model and cutoff-CV behavior are supported by primary source material? | Source-backed port/parameter table, numerical model and stability tests |
| 914 | How should the 14-band fixed filter bank be approximated and what is the PI32v2 cost? | Band layout, gain/normalization model, per-instance state and measured target budget |
| 961 | Which conversions between audio threshold, voltage trigger and switch trigger are required? | Distinct signal-domain conversion contract, threshold/hysteresis/time behavior and tests |
| 962 | How should up to three input signals and trigger-driven sequential switching interact with 960 rows? | State machine, timing semantics, trigger routing and deterministic vectors |
| 992 / 993 | Which control-voltage and trigger/envelope routing operations belong in the graph versus fixed internal wiring? | Source-backed connection matrix and explicit normalled/internal bus rules |
| 994 / 995 | What are the exact fan-out and attenuation semantics, including polarity and signal scope? | Typed fan-out/attenuation contracts and edge-level tests |

The historical catalogue in PR #17 records several details, but it also states that complete module manuals/schematics are not available for every port and electrical range. Do not fill missing electrical facts from later clone documentation without labelling the source generation and uncertainty.

## 4. Proposed staged work

### Stage A — contracts and source evidence

- Reconcile primary 1974 brochure, individual module manuals/specifications and current code.
- For each module, record source, page/figure, signal types, port direction, voltage/unit range, polarity, normalled/internal wiring and unknowns.
- Separate module-instance state from driver/global buses and per-voice state.
- Define compatibility behavior for existing patches and schema versions.
- Record every unresolved assumption explicitly.

### Stage B — complete the existing production path first

- Reconcile the current 911 primitive and the 911/952 work in PR #165 with the actual production render path; do not confuse mono retrigger control with full 911 module integration.
- Preserve the current monophonic M55 v1 baseline.
- Expose the 904A kernel through a stable module interface with exact compatibility fixtures.
- Finish and test the existing 921B sync/PWM/FM changes in their current PR stack before expanding the driver-bank model.

### Stage C — add missing module families in bounded slices

Recommended order for investigation, not an approved coding order:

1. 911A trigger-delay semantics, after the 911 state contract is stable.
2. 904B HPF and 914 filter-bank feasibility, with per-instance state and target-cost estimates.
3. 994 multiple and 995 attenuator, once typed fan-out and CV polarity semantics are fixed.
4. 992/993 routing utilities, after internal buses and trigger domains are specified.
5. 961 and 962 interfaces, after the 960 row/clock contract and trigger types are stable.
6. Full 921A/921B bank representation, once existing oscillator behavior and internal buses can be preserved without breaking current patch data.

This ordering is provisional. It must be changed if primary-source evidence or implementation dependencies require a different order.

## 5. Required graph/runtime properties

- Stable, append-only module and endpoint identifiers.
- Explicit AUDIO, CV, GATE, TRIGGER and S-TRIGGER domains; do not collapse switch-state and pulse-trigger semantics.
- Explicit per-voice, per-instance, global and driver-bus scope.
- Multiple destinations and fan-out only where module semantics permit.
- Explicit no-connection behavior; no hidden default audio path under the free-patching decision.
- Graph validation and compilation outside the audio callback.
- Preallocated immutable execution plan and per-instance DSP state; no per-sample object allocation, graph search or sorting.
- Bounded queues and critical Note Off/STOP/PANIC recovery.
- One canonical patch representation for DSP, LCD and persistence.
- A visible cable must map to a validated edge that changes audio/control behavior.

These requirements align with PR #134's Draft design; they are not permission to bypass its review or implement a second competing graph architecture.

## 6. Acceptance gates for each module

Each module is not considered integrated until all applicable gates pass:

1. Source gate: historical behavior and every assumed electrical detail have a cited source or explicit UNVERIFIED label.
2. API gate: typed ports, units, range, polarity, multiplicity, fan-out and state scope are defined.
3. DSP gate: implementation is in the production engine path, not only in a test helper or graph prototype.
4. Graph gate: connecting and disconnecting each edge changes only the intended route.
5. Parity gate: JS/C behavior is compared on deterministic sample/event fixtures where shared behavior is intended.
6. Numerical gate: finite-value, stability, clipping, reset and boundary tests pass.
7. Realtime gate: no allocation/blocking in the callback; target CPU/RAM/stack evidence is recorded.
8. FM-1 control gate: module editing fits the 240×240 landscape interface and physical controls; 27 keys remain musical input.
9. Compatibility gate: existing patch assets, factory protection and schema migrations remain intact.
10. Evidence gate: exact commit SHA, CI run, command and result are recorded; target build and physical validation are separate evidence classes.

## 7. Explicit non-goals and HOLD items

- No circuit-exact claim from a generic ladder or filter approximation.
- No decorative-only module or cable.
- No silent migration or rewriting of existing/factory patches.
- No change to frozen dsp-c/ v0.3.1.
- No assumption that the stock FM-1 voice/track budget is available to M55.
- No increase from the current monophonic native v1 baseline based only on host benchmarks.
- No merge, firmware flash, release, license change or hardware claim.

Decision requested later: approve individual module contracts and research stages one at a time. This document is a research backlog, not blanket authorization for all listed modules.
