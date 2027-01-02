# M55 v1.2, free-patching and PatchGraph lineage: PRs #121–#140
Date: 2027-01-02
Repository: d5vnphr62h-lang/moog55
Control Room branch: audit/control-room-baseline-2027-01-02

## Scope
This range covers the v1.2 architecture/validator prototype, interactive cabinet editor, C/JS PWM parity, DSP readiness, free-patching decision, PatchGraph runtime and legacy adapter tests, and key-protection work. PR #123, #127 and #138 returned 404 from the PR endpoint in this pass; treat as unavailable.

## PR inventory

| PR | State / base | Scope and evidence |
|---|---|---|
| #121 | Closed-unmerged; base #120 | Documentation-only general architecture/integration contract for v1.2. Six-layer model: historical evidence, registry, patch graph, validation/compiler, runtime/DSP, UI/device adapters. |
| #122 | Open Draft; base #120 | Larger v1.2 architecture/contract line with provisional module contracts. Still a proposal/prototype; do not treat as production schema or runtime. |
| #124 | Open Draft; main | First interactive System 55 cabinet/cable editor preview. Uses existing source/destination registry and DSP cableCompatible function; validates candidate patch before commit. Cabinet inventory separates mapped modules from informational-only panels. |
| #125 | Open Draft; main | Closes C/JS PWM cable parity gap: C destinations/compatibility and per-voice PWM modulation matching JS scale/clamp; adds parity scenario 7. |
| #126 | Open Draft; base #120 | Claude work log and minor validator corrections. Must inspect actual diff and work log before relying on any claimed implementation. |
| #128 | Open Draft; main | Enforces v2 DSP readiness checks while keeping frozen dsp-c v0.3.1 reference separate from engine-c v2. Documents voice-steal, C++ header ABI and related readiness findings. |
| #129 | Open Draft; main | Audit/integration record combining #125 PWM parity and #128 DSP readiness. Exact head b3e14778434032dc74e7657f7f670bc6166ebb93; host validation PASS reported for C/JS and release gate. |
| #130 | Open Draft; main | Automatic FM-1 profile identification design contract. Stock V16 and RemoteFM1 remain distinct; actual raw V16 panel capture required; all 27 keys remain musical input. |
| #131 | Closed-unmerged; main | Protects all 27 FM-1 musical keys from MIDI Learn. Rejects learning/persisting notes 53–79 and ignores conflicting stale learned mappings. PR body says CI pending. |
| #132 | Open Draft; main | #131 plus rebuilt standalone bundle. Local run_all reported PASS; no hardware. |
| #133 | Open Draft; main | Cabinet display CSS fix and cable layer visibility; local tests and headless Chromium reported. Small 16px connection targets remain a usability issue. |
| #134 | Open Draft; main | Records owner decision for fully free patching: no normalized/hidden/automatic default connections; unconnected audio input receives no signal. Append-only endpoint IDs, typed ports, per-voice graph, acyclic first, no graph sorting/allocation in audio callback. |
| #135 | Open Draft; main | Documentation-only applicability review of Roland audit principles; transfers real-time, MIDI ownership, RESYNC and evidence methods, not Roland-specific platform assumptions. |
| #136 | Closed-unmerged; main | Gemini second-pass audit package preparation. Documentation only; Gemini instructed to audit, not push code. |
| #137 | Open Draft; main | Same Gemini second-pass scope package, source-grounded audit brief. Documentation only. |
| #139 | Open Draft; main | PatchGraph R-05 legacy adapter fixture parity. Documents source-backed semantics for OUT, MIX, NOISE, per-voice/global scope and legacy adapter behavior; tests are validation, not proof every target graph is implemented. |
| #140 | Open Draft; main | Protects RemoteFM1's 27 musical keys from MIDI Learn and validates exact MIDI message shape/status/data before decode. Source-level protocol is RemoteFM1, not stock V16. |

## Major architecture decision: fully free patching
PR #134 records the owner's explicit Option 2 decision. It is not a casual design suggestion: all audio paths are explicit in patch data; no hidden/normalized/default connections; an unconnected audio input is silent. The canonical port contract must be shared across C, JS and cabinet UI, endpoint IDs append-only, graph scope explicit, and feedback deferred until a dedicated delay/feedback module exists.

This decision must be reconciled with earlier factory patches and the current renderer. A factory patch must carry its required cables explicitly. Any runtime behavior that silently inserts normalled routes would violate the contract. PR #186 later notes that normalled routes are absent from its HOME cable list; under the free-patching decision, the audit must distinguish legacy/default behavior from explicit patch data rather than silently treating hidden normalled routes as intended.

## PatchGraph and C/JS parity
#125 adds PWM modulation to C because JS already had it. This is a concrete example of why visual cable compatibility is insufficient: both engines need matching destination IDs, acceptance rules and audible render behavior.
#139 records a more detailed legacy adapter contract, including global/voice scope and source semantics. Its claims must be checked against actual engine source and tests; contract text is not implementation proof.
#225 later inventories 120 legal typed route tuples but only six representative effect-level tuples with positive behavior tests. That is a downstream unresolved gap relative to the fully free-patching decision.

## Key protection and MIDI learn
#131 and #140 reinforce a durable invariant: all 27 musical keys must remain musical Note On/Off input and cannot be captured as panel buttons by MIDI Learn. #140 additionally rejects malformed channel-voice status, message length and 7-bit data. The RemoteFM1 profile is explicit; stock V16 behavior remains separate and requires observed hardware traces.

## v1.2 proposal versus production M55
#118–#122 form an isolated registry/simulator/validator architecture proposal. It provides useful provenance, validation and capability concepts, but the PR descriptions explicitly keep it separate from production entrypoints and DSP. Do not silently substitute v1.2 simulator schema for the production patch format.

## Follow-up verification
1. Reconcile #134 free-patching decision with current canonical factory JSON and all C/JS render paths. Verify no hidden default/normalled connections are inserted.
2. Verify #125 PWM parity is present and tested in current C firmware and WebPlayer; compare exact scale/clamp and source modulation behavior.
3. Inspect #139 source and test fixtures against current OUT/MIX/NOISE/global/per-voice semantics; determine which claims are contract, legacy behavior or intended target behavior.
4. Confirm #131/#132/#140 key-protection changes are in current FM1LINK and that all 27 keys are protected in every profile and stale config migration.
5. Check #124/#133 cabinet editor layering, hit target sizes and compatibility behavior against #218 Patch Matrix Phase 1 and #225 renderer tests.
6. Keep v1.2 registry/validator work isolated until the owner approves a schema migration and the production runtime implements it.
7. Preserve the explicit free-patching decision in every later patch authoring and factory-bank validation workflow.

## Governance
Read-only historical audit. No PR was merged, no product source was changed, no firmware was flashed, and no licence was changed by this Control Room action.