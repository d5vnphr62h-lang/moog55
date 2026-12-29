# Design: Fully Freely Patchable Audio Path

**Status:** The owner selected fully free patching; the design decision is recorded; an isolated JS graph validator/prototype has been added; actual DSP audio integration has not started.  
**Date:** 2026-12-23  
**Base:** `main` at `1d26a9d`  
**Decision:** No normalized/hidden default connections. Every audio path exists exclusively through explicit patch cables.

## 1. Decision and Consequences

The owner selected option 2: the audio path is fully patchable. The software must not silently connect VCOs to the mixer, the mixer to the filter, or the filter to the VCA.

- An audio input without a cable receives no signal.
- An audio output without a further connection sends no signal to another module.
- There is no fallback path, automatic normalization or invisible default cable.
- The active patch defines the complete signal path.
- A patch intended to produce sound must contain all required audio cables explicitly in its patch data.
- The user may create a different order and branching topology, subject to the available module ports and signal rules.

This is a deliberate design choice for a modular synthesizer. It prevents the cabinet from appearing to offer a freely patchable environment while the engine continues to use a fixed internal audio path.

**Consequence for existing patches:** the 13 protected factory patches require a controlled migration. Their existing parameter values and musical intent must be preserved; the required audio cables must be added explicitly. No silent automatic migration may occur in the render loop.

## 2. Current Technical Baseline

Source inspection of `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c`, `web/m55-worklet.js` and `web/model.js` shows:

- The engine supports up to 8 voices and currently up to 12 cables per patch.
- The C and JS engines already support AUDIO, CV, GATE and TRIGGER cable types, but current AUDIO cable destinations are largely modulation inputs (such as oscillator FM, VCF cutoff and VCA gain).
- Audio generation is currently fixed internally: oscillator/noise sources are mixed, then passed through the filter and VCA.
- The 984 mixer, 904A filter and 902 VCA are visible in the model, but do not yet have fully freely patchable audio inputs and outputs.
- UI model registration and engine validation use shared source/destination identities; these must be extended together.
- C and JS do not have identical destination tables in every respect: the web version already contains PWM destinations that are being added to the C engine through PR #125.

The current fixed audio path is therefore an engine property, not a result of the patch cables shown to the user.

## 3. Target Architecture: Explicit Audio Ports

### 3.1 Module Ports

New audio endpoints must be added without renumbering existing numeric source/destination IDs. Existing stored patch IDs must remain stable.

| Module | Audio outputs | Audio inputs |
|---|---|---|
| 921B VCO 1, 2, 3 | Separate oscillator output per VCO | None in this phase |
| 903A Noise | Noise output | None in this phase |
| 984 Mixer | MIX.OUT | MIX.IN1–IN4 (or another explicitly defined fixed channel count) |
| 904A VCF | VCF.OUT | VCF.IN |
| 902 VCA | VCA.OUT | VCA.IN |
| Output | — | OUT.IN |

Exact endpoint IDs and the number of mixer channels must be defined during implementation as append-only enums and one shared port registry. The table above is a functional contract, not existing code.

### 3.2 No Hidden Normalization

The following are examples of explicit patch cables that a user or preset must store:

`VCO1.OUT -> MIX.IN1`  
`VCO2.OUT -> MIX.IN2`  
`VCO3.OUT -> MIX.IN3`  
`NOISE.OUT -> MIX.IN4`  
`MIX.OUT -> VCF.IN`  
`VCF.OUT -> VCA.IN`  
`VCA.OUT -> OUT.IN`

These connections are examples, not automatic defaults. A patch could, for example, connect VCO1 directly to VCA.IN and thereby bypass the mixer and filter, or connect multiple sources to different mixer channels.

A module without an incoming audio cable receives no implicit signal. The UI must not draw a fictitious cable, and the engine must not execute a hidden connection.

### 3.3 Mixing Behavior and Levels

- Multiple cables to the same audio input are allowed only if the port definition explicitly permits summing.
- Mixer channels are separate inputs with their own level controls; existing oscillator levels must not silently form a second, hidden mixer.
- Every cable retains its signal type and amount/gain.
- Internal sums and module outputs require explicit headroom, finite-value and clipping rules. Limits must follow from tests and gain staging, not an arbitrary constant.
- C and JS must apply the same agreed numerical treatment after every module.

### 3.4 Polyphony and Signal Processing

The current engine is eight-voice and has voice-specific oscillator, filter and VCA state. The first implementation therefore keeps the audio patch graph per voice, so notes are not unintentionally combined into one global audio stream and existing polyphonic voice ownership remains intact.

The architecture must leave room for explicitly global/monophonic modules later, but must not introduce them implicitly. The scope of every port (per voice or global) becomes part of the port definition and the tests.

### 3.5 Topology and Feedback

The first safe implementation phase uses a validated acyclic audio graph:
- The patch validator builds or validates the topological processing order when a patch is activated, not in the sample-render loop.
- Direct cycles are rejected with an understandable error.
- The audio thread does not sort dynamically or allocate memory.
- No hidden one-sample delay is added to make an invalid cycle appear to work.

True feedback is a separate later feature, implemented through an explicit delay/feedback module or explicitly delayed connection, with its own gain limits, stability tests and C/JS parity. This makes feedback an intentional patch choice rather than an accidental consequence of a cycle.

## 4. Patch Data and Factory-Patch Migration

### 4.1 Protected Slots

The 13 existing factory patches remain protected:
- their slot numbers and names are preserved;
- existing parameter values are not silently rewritten;
- users cannot overwrite factory slots;
- conversion takes place as a controlled, reviewable patch-data migration.

### 4.2 Migration Procedure

1. Record the current JSON/patch data, parameters, cables, build identity and reference output for each of the 13 patches.
2. Create a separate migration fixture for each patch; do not modify original files in place during analysis.
3. Add only the explicit AUDIO cables needed to reproduce the intended original signal path.
4. Preserve all existing CV/GATE/TRIGGER cables and parameter values unless a separately justified compatibility correction is required.
5. Render the old and migrated versions with the same sample rate, event sequence, patch parameters and engine commit.
6. Compare sample traces and summary metrics. Differences outside predefined tolerances block migration.
7. Record the old and new fixture, hash, cable delta, test result and reviewer for each patch.
8. Add migrated patch data to the protected factory-patch set only after explicit review. No merge or flash is part of this design phase.

### 4.3 Versioning and Backward Compatibility

Patch data receives an explicit schema/format version. The loader must not interpret an old patch format as if it were already a fully free audio graph.

A migrator converts old factory data once into a new explicit patch format. The result is stored and versioned; the audio thread never performs migration logic. Unknown versions, missing endpoints, duplicate/conflicting cables and invalid signal types are safely rejected or marked as unusable patches, not silently repaired.

## 5. C/JavaScript Parity and Runtime Requirements

C is the firmware/host reference; the JavaScript AudioWorklet must execute the same patch semantics.

- One shared, documented endpoint contract with append-only IDs.
- The same signal-type compatibility, summing, gain, clipping and feedback rules.
- The same per-voice/global scope for every module port.
- The same patch validation and error conditions.
- No heap allocation, sorting or dynamic graph construction in the audio callback.
- Patch validation and topological planning take place on patch change, outside the real-time render loop.
- Rebuild standalone `dist/m55-pocket.html` after every relevant web-source change and check for drift.
- Existing patch/cable model tests remain mandatory.

## 6. Ordered Implementation

| Phase | Work | Acceptance evidence |
|---:|---|---|
| 0 | Establish dependencies; review PR #125 PWM C/JS parity and select the integration base | Exact commit base; C and JS endpoint IDs aligned |
| 1 | Record a baseline for all 13 protected patches | Patch fixtures, hashes, render traces and engine commit per patch |
| 2 | Design patch schema vNext and append-only audio endpoints | Schema contract, port registry and migration tests |
| 3 | C engine: audio inputs/outputs and explicit graph rendering | C contract tests, graph validation, sanitizer tests |
| 4 | JS AudioWorklet: same graph semantics | JS contract tests and C/JS parity on fixed fixtures |
| 5 | Migrate the 13 factory patches | Per-patch trace comparison within predefined tolerances |
| 6 | Cabinet, patch editor and 240×240 controls | Only real engine endpoints are shown; cables can be edited, removed and validated |
| 7 | RAM, CPU and real-time audit | sizeof measurements, worst-case cable/voice benchmark, target budget and audio-thread audit |
| 8 | Separate hardware validation | FM-1 test log; no host test substitutes for hardware evidence |

**PR #125 dependency:** the C engine on the selected integration base must contain the same PWM destinations as JS. Recheck the PR #125/#128/#129 status at exact commit level before implementation. This design does not modify those PRs and does not assume they have been merged.

## 7. Required Test Matrix

### Patch Graph and Ports
1. A patch with no audio connections produces no oscillator/noise audio at OUT.
2. A fully explicit VCO → MIX → VCF → VCA → OUT route produces audio.
3. VCO → VCA → OUT demonstrably bypasses MIX and VCF.
4. NOISE → VCA → OUT demonstrably bypasses VCF.
5. Multiple mixer channels sum according to the specified gain rules.
6. Unknown endpoint IDs, invalid signal types, invalid port scope and capacity overflow are rejected.
7. Direct cycles are rejected; a future explicit delay/feedback module is tested separately.
8. Changing patches while notes are active causes no stale graph, use-after-free, audio-thread allocation or stuck note.

### Numerical and Real-Time
9. C and JS produce the same trace within the predefined tolerance for every fixture.
10. All sums and module outputs remain finite at boundary values and for invalid input.
11. Worst-case CPU is measured at 8 voices and the maximum permitted number of audio cables.
12. RAM is measured using the actual `m55_patch_t`, patch queue, graph-planning buffers and voice state; do not assume without evidence that 24 cables fit the budget.
13. ASan/UBSan and relevant concurrency tests pass; the audio thread remains heap-free.

### Factory Patches
14. All 13 protected patches are migrated explicitly.
15. Old and new traces are compared per patch using fixed test input.
16. Patch names, slots, parameters, preset selection and write protection remain intact.
17. A migration that does not meet acceptance criteria is not included.

## 8. Outside the First Implementation Scope

- New historical modules not yet present in the engine, including 904B, 914, 911A, 961 and 962.
- A second oscillator bank, additional VCAs or additional filters.
- Implicit or automatic feedback.
- A global/monophonic routing mode alongside the current polyphonic voice architecture.
- Firmware flashing, firmware deployment, factory-slot overwriting or license changes.

These modules may be added later as separate extensions, each with its own module contract and parity tests.

## 9. Governance and Stop Criteria

- The PR now contains an isolated JS graph validator/planner and tests; the DSP engine and actual audio render path have not yet been changed.
- No merge, no change to `main`, no firmware flash and no deployment.
- PRs #125, #128 and #129 remain untouched.
- Protected factory patches remain untouched until migration has been explicitly reviewed.
- `dsp-c/` remains frozen as the v0.3.1 reference.
- If RAM/CPU budgets or C/JS parity cannot be demonstrated, implementation stops before hardware work.
- Every acceptance claim must refer to exact commits, test commands and results.

## 10. Decision Log

**2026-12-23 — Owner selects option 2: fully free patching.**  
The previously proposed normalized default connections were rejected. The 13 protected factory patches will be converted in a controlled manner to explicit audio cables. A patch with no cables receives no hidden default audio path.

## 11. External Technical Audit — 2026-12-23

The independent Gemini review is recorded in `docs/audits/GEMINI_OPTION2_TECHNICAL_AUDIT_2026-12-23.md`.

The verdict is GO for the Option 2 architecture and further contract definition, but NO-GO for DSP replacement and hardware claims. Before the real renderer, four contracts must be explicitly frozen:

1. fan-in/summing per input port;
2. gain staging, headroom and clipping;
3. per-voice versus global scope;
4. cable capacity and counting/memory rules.

Additional findings:
- Module-level cycle detection is a possible conservative v1 choice, but the limitation must appear in the error contract.
- Parallel cables between the same modules to different ports are allowed and require an explicit regression test.
- C and JS use the same numeric module-ID tie-breaker.
- C11 planning uses caller-owned workspace and no heap.
- All 13 factory patches require per-slot trace/metric evidence before migration acceptance.
- Physical FM-1 GO requires an official target build and target measurements.

These are audit findings and recommendations. The product rules listed above are not yet owner-approved implementation decisions. The actual DSP render graph remains out of scope until the P0 contracts are established.

## 12. Owner-Approved PatchGraph Contract v1.1 — 2026-12-23

The owner-approved normative validator/planner contract is now maintained in `docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`. It supersedes the earlier "not yet owner-approved" wording in the external-audit summary above for these decisions:

- Per-destination `maxFanIn` / `allowSumming` with `ERR_FANIN_LIMIT`.
- Mandatory `maxCables`, fixed at `M55_MAX_CABLES = 12` per complete patch.
- Topology-only planned edges with original `cableIndex`; disabled edges omitted, zero-amount edges retained.
- Explicit PER_VOICE/GLOBAL scope and registry-declared `VOICE_SUM`.
- Structured invalid-options handling.
- Numeric uint16 `moduleId` tie-breaking in Kahn's algorithm.
- Shared JSON fixtures for JavaScript and C11, with DSP integration tests kept separate.

Implementation is in progress on this Draft PR branch. The JS validator, shared fixture suite and C11 planner are not yet claimed as passing until the corresponding local/CI test results are recorded. The planner remains separate from the actual DSP render path.

## 13. Production PatchGraph Runtime Integration Proposal — 2026-12-23

The next implementation layer is specified in `docs/architecture/PATCHGRAPH_RUNTIME_INTEGRATION_PROPOSAL_2026-12-23.md`.

This is a proposal only. It records current fixed-path source findings, the typed endpoint adapter, per-voice/global scope, control-thread graph compilation, immutable plan ownership, explicit mixer-channel semantics, factory migration strategy and required production-render gates. Its R-01 through R-05 choices remain proposals pending owner approval. No production DSP source or factory preset was changed by this documentation step.
