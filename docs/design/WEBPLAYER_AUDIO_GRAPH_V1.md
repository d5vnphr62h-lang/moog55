# WebPlayer explicit audio graph — design gate

Status: proposed implementation contract for PR #199. This document does not claim that free audio patching is implemented.

## 1. Confirmed current limitation

The current M55MODEL.connections() synthesizes display-only normalled paths such as VCO → MIX → VCF → VCA → OUT from parameter values. Those paths are not stored as editable patch cables. M55MODEL.toEngine() serializes only the current control/modulation cable list, and M55.Engine.render() always computes the fixed oscillator sum, ladder filter, VCA and output sequence. The AudioWorklet therefore has an audible signal path even when the visible patch cable list is empty.

The existing SIG.AUDIO cable type is not a general audio graph. The current compatibility table allows audio-rate sources to modulate FM/filter/VCA control destinations; it does not represent MIX.IN, VCF.IN, VCA.IN, FX.IN or OUT.IN. Tests that mute drawn non-normalled CV cables do not prove that the fixed audio chain is removable.

## 2. Required invariant

**The audio output must be derived exclusively from explicit audio edges in the patch. No implicit, hidden or parameter-derived audio connection may carry signal.**

Consequences:
- No enabled path from a source to OUT means digital silence at OUT, regardless of oscillator levels, VCA settings, note state or FX settings.
- Removing an edge removes that signal path after the next patch update.
- CV, gate and trigger cables remain a separate control graph and must not silently create audio routes.
- Factory patches preserve their intended audible structure by carrying explicit audio edges in their records.
- INIT must also have explicit audio edges if it is intended to sound. INIT remains RAM-only and is not added to the persistent factory bank.

## 3. Proposed patch data

Keep the existing cables array for control/modulation connections. Add a separate audioCables array so the audio signal graph is unambiguous and can be validated independently.

Proposed edge record:
~~~json
{ "from": "VCO1.OUT", "to": "MIX.IN", "amount": 1.0 }
~~~

Initial endpoint vocabulary:
- Sources: VCO1.OUT, VCO2.OUT, VCO3.OUT, NOISE.OUT, MIX.OUT, VCF.OUT, VCA.OUT, FX.OUT.
- Destinations: MIX.IN, VCF.IN, VCA.IN, FX.IN, OUT.IN.

This vocabulary is intentionally small. Do not expose a port in the editor until the production renderer implements it and tests prove its semantics. The FX stage remains a Web Audio post-worklet stage initially; the renderer must gate its input/output using explicit VCA.OUT → FX.IN and FX.OUT → OUT.IN edges rather than leaving a hidden dry route.

## 4. Execution semantics

- A destination sums all incoming audio edges using a deterministic summation order.
- Each edge applies its finite, bounded gain (amount, initial range 0..2; negative phase inversion can be considered separately after stability tests).
- Evaluate the acyclic graph in a documented topological order. Reject self-loops and cycles during patch validation; do not silently break or delay a cycle.
- A source with no incoming edge to a downstream module does not reach that module.
- MIX sums only explicit incoming edges.
- VCF processes only its explicit input sum.
- VCA processes only its explicit input sum and its separate envelope/CV modulation.
- OUT sums only explicit incoming edges.
- FX must be bypassed by absence of an FX path, not by an implicit dry connection.
- No cable to OUT (directly or through FX) means zero output.

The first implementation should support a small deterministic DAG, not arbitrary feedback. Feedback requires an explicit delay/state model and is out of scope for v1.

## 5. Migration and compatibility

- Add audioCables to the patch schema and patch validator.
- Convert each existing audible factory patch's current intended normalled route into explicit audio edges, preserving the existing source mix and stage order.
- Preserve current CV/gate/trigger cables unchanged.
- Do not infer audio cables at runtime from params.mix, noiseMix, FX settings or module presence.
- A migration utility should be deterministic and idempotent. It must report any patch for which the intended old route cannot be inferred safely.
- Keep the existing schema version unchanged only if the shared contract explicitly permits an optional additive field; otherwise introduce a versioned migration with tests. Do not silently reinterpret old records.
- Verify every factory patch and INIT by before/after rendered signal fixtures and by structural graph assertions.

## 6. Shared-schema compatibility gate (confirmed 2026-12-31)

The current shared contract at `shared/contracts/patch.schema.json` declares root-level `additionalProperties: false` and does not define `audioCables`. Therefore adding `audioCables` directly to the shared patch records would currently violate the shared schema. The field cannot be treated as an already-permitted optional additive extension.

Before migrating factory records, choose and document one of these contract-safe routes:

1. Extend the shared schema in PR #200 with an explicitly scoped WebPlayer audio-graph extension, while keeping the field optional for other runtimes; or
2. Keep the shared patch records unchanged and define a versioned WebPlayer-local patch extension/overlay with an explicit, deterministic mapping to shared patch IDs.

Do not silently relax `additionalProperties`, alter the shared schema from PR #199, or place WebPlayer-only graph assumptions into firmware contracts. PR #199 may continue developing the isolated graph validator/compiler while this boundary is reviewed.

## 7. Required tests before implementation can be called complete

1. Empty audio graph → exact zero output while notes are held.
2. One VCO → MIX → VCF → VCA → OUT produces nonzero output.
3. Two and three VCOs routed into MIX produce deterministic summed output.
4. NOISE → MIX route works; removing it removes the noise contribution.
5. Direct VCO → VCA → OUT works without a VCF path.
6. VCO → MIX → VCF → OUT works without a VCA path only if that explicit route is supported by the selected graph semantics.
7. Removing each edge cuts the corresponding route; no hidden fallback restores it.
8. FX path absent is dry only if an explicit dry route is present; FX path present processes only its incoming signal.
9. Invalid endpoints, duplicate edges, non-finite/out-of-range gains, self-loops and cycles are rejected without mutating the source patch.
10. All factory patches and INIT round-trip through validation and serialization with explicit audio edges.
11. Source and standalone bundle tests execute the same graph semantics.
12. Browser audio smoke proves both audible routed output and silence after all output paths are removed.

## 8. Implementation order

1. Freeze this endpoint/graph contract after checking it against current patch intent.
2. Implement pure graph validation, deterministic topological ordering and a reference graph evaluator with unit tests.
3. Add explicit audio edges to patch data and migration tooling; verify all 32 factory patches plus RAM-only INIT.
4. Integrate the evaluator into the production AudioWorklet renderer without allocating in the per-sample loop.
5. Gate the FX Web Audio chain with explicit graph connectivity and ensure no implicit dry route.
6. Update editor endpoint registry and cable UI only after renderer support exists.
7. Add source, bundle, browser and performance tests; compare old/new audio fixtures.
8. Rebuild the standalone artifact and record exact commit plus SHA-256 only after all required validation passes.

## 9. Non-goals and release boundaries

- No changes to physical FM-1 firmware.
- No assumption that firmware implements these WebPlayer-only ports.
- No increase or reduction of the existing 12-cable WebPlayer limit without a separate product decision.
- No merge, deployment or release as part of this work.


## 10. Renderer-level compatibility findings (31 Dec 2026)

A second source inspection narrows the implementation contract:

- `M55.Engine.render()` currently computes the oscillator and noise sources separately for each active voice, applies `p.mix[0..2]` and `p.noiseMix`, divides the four-input sum by 3, then runs the per-voice ladder filter and VCA. Voice normalization (`1 / sqrt(activeVoices)`), stereo pan, master gain and output clamping happen after the voice loop.
- The existing per-oscillator mixer controls are gains, not editable connection records. The migration must preserve their values and the current mixer headroom convention. In particular, do not silently replace the existing `sum / 3` behavior with an unscaled sum. A reference migration must state exactly where that normalization lives (edge gain or MIX node gain) and prove equivalence with deterministic fixtures.
- The current patch display derives VCO/NOISE → MIX → VCF → VCA routes from `params.mix` and `params.noiseMix`. Those display edges are not serialized by `toEngine()`; the engine receives the parameters and renders its hard-coded chain. The migration must move this behavior into explicit patch data rather than continuing to infer it from those parameters.
- The current FX chain is outside the AudioWorklet in `web/audio.js`, and its dry/wet subpaths are always physically connected. A graph-aware implementation must gate the complete worklet-to-FX and FX-to-output route. Merely changing the FX wet mix is not equivalent to adding/removing an FX audio edge; the graph must define whether the FX node is present and must not leak a hidden dry signal when the FX route is absent.
- Audio evaluation must preserve per-voice filter and envelope state. A single post-voice graph evaluation would change the current sound and polyphonic behavior. The graph execution point must therefore be specified relative to the per-voice oscillator, filter, VCA and voice-summing stages before implementation.
- The shared schema remains closed to unknown root properties. This PR must not add `audioCables` to shared patch JSON or relax the shared schema. The safe first implementation boundary remains a WebPlayer-local, versioned overlay keyed to stable shared patch IDs, pending a separate shared-contract decision.

### Additional required equivalence fixtures

Before replacing the fixed renderer, capture deterministic old-renderer reference outputs for at least:

1. Each factory patch and RAM-only INIT, using a fixed sample rate, note sequence, velocity, event timing and seeded noise state.
2. Each individual oscillator muted/unmuted and each mixer level at 0, nominal and maximum.
3. Noise contribution at 0 and nonzero levels for both noise colors.
4. Monophonic and polyphonic notes, including voice normalization and stereo fold-down.
5. Filter resonance/cutoff, VCA envelope modes, LFO modulation and patch CV cables.
6. FX fully dry, each individual effect active, and combined effects.

The new graph renderer must match these fixtures within a declared numeric tolerance before any intentional sound-design changes are considered. Structural tests alone are insufficient.
