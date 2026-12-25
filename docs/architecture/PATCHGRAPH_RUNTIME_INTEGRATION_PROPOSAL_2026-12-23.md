# PatchGraph runtime integration — implementation contract proposal

**Date:** 2026-12-23  
**Status:** runtime-defaults R-01 through R-04 owner-approved; typed endpoint registry and R-05 review pending; production renderer not implemented  
**Parent:** PR #134, Draft, unmerged  
**Base inspected:** `main` = `1d26a9df839d86fc3f7d576098d504b62ca99c76`  
**PR #134 inspected head:** `deef27ec3fc5073fa06ea9880ba38ed4bd137453`  
**Purpose:** specify the production C/JS render integration needed to make PatchGraph v1.1 executable, without silently changing existing modulation, preset or hardware contracts.

This document does not change the owner-approved PatchGraph v1.1 validator contract. It proposes the next runtime layer and records decisions that must be fixed before implementation. It is not evidence that the renderer exists.

## 1. Current source-confirmed state

At the inspected PR #134 head:

- `engine-c/m55_graph.c` validates and plans typed port edges, but no production render function consumes its plan.
- `engine-c/m55_dsp.c:m55_engine_render_f32()` still generates VCO/noise samples and unconditionally calls the 984 mixer, ladder filter and 902 gain stage.
- `web/m55-worklet.js` has the same fixed mixer → filter → VCA route.
- `web/model.js:connections()` currently synthesizes visible audio connections from `mix[]`, `noiseMix`, and fixed MIX/VCF/VCA/OUT links. Those generated connections are not all stored in `patch.cables` and are not the source of the renderer's topology.
- The 13 factory JSON files currently contain 0–3 explicit patch cables each. None currently contains the full audio route. The existing factory source SHA manifest must therefore remain unchanged until a separately reviewed migration is approved.
- The existing C patch cable record stores 8-bit source/destination enums and an amount. The graph planner uses 16-bit port IDs. A deterministic adapter is required; raw legacy enum values must not be treated as globally unique port IDs.
- The current patch sanitizer truncates over-capacity cable arrays and removes incompatible cables. That behavior is not acceptable for the new graph activation path: invalid/over-capacity graph patches must fail closed, not be silently truncated or partially repaired.

## 2. Scope of the first production renderer

Implement only the actual AUDIO signal path for the existing v1 module set:

- Sources: VCO1/2/3, Noise, MIX.OUT, VCF.OUT, VCA.OUT.
- Destinations: MIX.IN1–IN4, VCF.IN, VCA.IN, OUT.IN.
- Processing modules: 984 MIX, 904A VCF, 902 VCA, OUT.
- First release remains per-voice for VCO/MIX/VCF/VCA; OUT is global with explicit VOICE_SUM.
- Existing CV/GATE/TRIGGER and audio-rate FM modulation behavior must remain regression-tested. It must not be silently reinterpreted as an ordinary audio route.
- FX is not part of this first C/JS graph renderer until an equivalent DSP implementation exists in both engines. Do not draw a graph edge through an FX module that the production renderer does not execute.

The renderer must not add hidden connections, fallback paths, or implicit normalizations. A missing input is zero. An unconnected OUT.IN produces exact zero.

## 3. Canonical endpoint and cable representation

### 3.1 Preserve existing saved cable values

Do not renumber any existing `m55_src_t`, `m55_dst_t`, `SRC`, or `DST` values. New source/destination enum values must be append-only.

Keep all cable records in the same patch cable array so the owner-approved `maxCables=12` remains a limit on the complete patch, including existing modulation cables and new audio cables.

Extend the existing cable vocabulary with the audio endpoints listed in section 2. The JSON model continues to use readable endpoint names; C/JS conversion maps these names to append-only engine enums.

### 3.2 Typed graph-port adapter

The legacy cable model has separate source and destination enum namespaces, and a physical source may support more than one signal type (for example VCO output can be used as audio or CV). Therefore:

- Define a single canonical port registry for the graph planner.
- Give every graph port a unique uint16 port ID, physical module ID, direction, signal type, scope, aggregation and fan-in policy.
- Map each saved cable tuple `(src enum, dst enum, signal type)` to one typed graph source port ID and one typed graph destination port ID.
- Never use a raw source enum and raw destination enum as if they shared one global ID space.
- Keep this adapter table identical in C and JS and cover it with shared fixtures.
- Keep existing module IDs and new module IDs numeric uint16 values; the graph's canonical module ordering remains the v1.1 numeric ordering.

Proposed numeric module IDs follow the existing model module order and are stable once published:

| ID | Module |
|---:|---|
| 1 | VCO1 |
| 2 | VCO2 |
| 3 | VCO3 |
| 4 | NOISE |
| 5 | MIX |
| 6 | VCF |
| 7 | EG |
| 8 | LFO |
| 9 | VCA |
| 10 | FX (reserved; not executable in this phase) |
| 11 | KBD |
| 12 | SEQ |
| 13 | S960 |
| 14 | ARP |
| 15 | OUT |

These IDs are a proposal, not yet frozen. Do not implement them as final constants until approved.

### 3.3 Audio endpoint policy

| Endpoint | Scope | Fan-in | Notes |
|---|---|---:|---|
| VCO1/2/3.OUT (AUDIO) | PER_VOICE | fan-out allowed | Oscillator output |
| NOISE.OUT (AUDIO) | GLOBAL | fan-out allowed | Preserves current shared noise generator; broadcasts to voice inputs |
| MIX.IN1–IN4 | PER_VOICE | 1 each | Four distinct summing-stage channels; no multiple cables to one channel |
| MIX.OUT | PER_VOICE | fan-out allowed | 984 output |
| VCF.IN / VCF.OUT | PER_VOICE | 1 / fan-out | 904A input and output |
| VCA.IN / VCA.OUT | PER_VOICE | 1 / fan-out | 902 input and output |
| OUT.IN | GLOBAL | 1 | Explicit VOICE_SUM aggregation of per-voice outputs |

The exact port IDs and any typed aliases for modulation must be published in a dedicated shared C/JS registry. The table above fixes intended semantics, not numeric port IDs.

## 4. Proposed mixer and gain semantics

The existing `mix[3]` and `noiseMix` controls are module-channel attenuators, not connections.

Proposed rule:

- `mix[0..2]` controls the level of MIX.IN1–IN3 only when a cable is explicitly connected to that input.
- `noiseMix` controls MIX.IN4 only when a Noise.OUT → MIX.IN4 cable is explicitly connected.
- No cable means exact zero at that mixer input, regardless of the attenuator value.
- A cable's own `amount` remains an independent signed cable gain; effective input is source × cable amount × channel attenuator.
- The attenuator must never create a cable or a signal path.
- Direct VCO/Noise → VCA.IN routes bypass MIX and VCF entirely.

This preserves the existing knob parameters while removing their ability to create hidden audio paths. It also avoids silently transferring existing parameter values into cable amounts.

The current renderer applies a `/3` factor after the 984 sum. Whether that remains the documented 984 output gain or is replaced by a formally specified headroom rule must be decided before implementation. Do not change it ad hoc. Any change requires C/JS parity and factory-render comparison.

## 5. Production graph compilation and realtime ownership

### 5.1 Control-thread compilation

Compile and validate a patch before publishing it to the audio thread:

1. Validate source patch bounds and all cable records.
2. Build typed graph cables through the canonical endpoint adapter.
3. Run the existing v1.1 graph validator with mandatory `maxCables=12`.
4. Reject the patch if validation fails; do not truncate, drop or silently rewrite cables.
5. Store an immutable compiled representation containing the sanitized parameter patch, ordered graph edges and module order.
6. Publish the compiled object through the existing bounded SPSC patch queue.

The queue producer must receive a clear failure result for invalid graph, invalid endpoint, capacity or workspace errors. The audio thread must never run graph validation, sort edges, allocate memory or perform migration.

### 5.2 Audio-thread execution

- The renderer consumes only a fully compiled immutable plan.
- Use fixed-size, caller/engine-owned scratch storage sized from the v1.1 limits.
- Do not use heap allocation or unbounded recursion.
- Process each voice's VCO samples, then execute connected per-voice audio modules in the validated topological order.
- MIX reads only connected IN1–IN4 edges.
- VCF reads only its connected input; no input means zero.
- VCA reads only its connected input; no input means zero.
- OUT sums only explicit incoming per-voice connections declared with VOICE_SUM.
- Apply master gain and existing voice normalization only at the documented output stage.
- If OUT.IN has no active incoming AUDIO cable, write exact `0.0f` for every output sample. Do not leak stale filter/VCA state through a disconnected route.
- Reset or safely retire module state on patch changes so stale state cannot create a hidden path.

### 5.3 Plan storage and RAM

The current graph planner writes edges and module order into caller-owned workspace; `m55_graph_plan_t` contains counts, not the edge arrays themselves.

The production implementation must explicitly own the compiled edges and order for as long as the audio thread uses them. Candidate designs:
- embed bounded compiled-plan arrays in each queued runtime patch; or
- use a double-buffered engine-owned compiled-plan store with safe SPSC handoff.

Measure `sizeof` for raw patch, compiled patch, queue, graph arrays and engine state. Do not choose based only on host memory. The FM-1 RAM budget remains a separate target gate.

## 6. Patch-model and UI changes

- Extend `web/model.js` source/destination maps for the new explicit audio endpoints.
- Stop synthesizing VCO→MIX, MIX→VCF, VCF→VCA and VCA→OUT as unconditional connections from `mix[]` or fixed defaults.
- Draw audio cables only when present in `patch.cables`.
- Expose MIX.IN1–IN4 as separate destinations so the 984's four channels are real endpoints.
- A parameter control may change an input attenuator, but it may not add/remove an audio cable.
- Do not draw a VCA→FX→OUT cable in this phase unless the same FX path is actually executed by both production renderers.
- Keep the 240×240 LCD and existing physical controls constraints; UI work is a separate review gate from DSP correctness.

## 7. Factory migration strategy

Do not edit the 13 protected factory JSON files in this implementation phase.

Create candidate migrated fixtures outside `patches/`:
- preserve original slot, ID, name, all parameter values and existing modulation cable records;
- add explicit audio cables that reproduce the former intended route;
- use existing `mix[]` and `noiseMix` values as channel attenuators under section 4;
- ensure each candidate remains within the total 12-cable storage limit;
- render original legacy engine and candidate graph engine using identical note events, velocity, sample rate, duration and build settings;
- compare full traces plus RMS, peak, DC offset, maxAbsDiff and rmsDiff;
- retain source SHA manifest unchanged.

Only after all 13 candidates pass and the owner separately approves the migration may protected factory files and their manifest be changed in a dedicated reviewed PR.

### 7.1 Factory cable-capacity preflight (source-derived, not migration)

A read-only calculation against the 13 current factory JSON files at PR #134 head
`deef27ec3fc5073fa06ea9880ba38ed4bd137453` counted the existing saved modulation
cables plus the audio links currently synthesized by `web/model.js:connections()`.
For the proposed first renderer, FX is excluded and the final VCA.OUT → OUT.IN
link is direct. The candidate totals would therefore be:

| Slot | Factory patch | Existing cables | Proposed explicit audio cables | Candidate total |
|---:|---|---:|---:|---:|
| 1 | Lucky Man | 0 | 6 | 6 |
| 2 | Tomita Choir | 1 | 5 | 6 |
| 3 | Franken Swoosh | 1 | 5 | 6 |
| 4 | Pop Corn | 1 | 4 | 5 |
| 5 | Alien Drone | 2 | 7 | 9 |
| 6 | Mono Glide | 1 | 5 | 6 |
| 7 | Modular FX | 3 | 6 | 9 |
| 8 | Engine in G | 0 | 6 | 6 |
| 9 | Lead Seq | 1 | 5 | 6 |
| 10 | Epic Brass | 1 | 6 | 7 |
| 11 | Karn Evil 9 Seq | 2 | 5 | 7 |
| 12 | TD Schulze Seq | 2 | 6 | 8 |
| 13 | M55 Init | 1 | 6 | 7 |

The maximum candidate total is 9/12 (slots 5 and 7), so the current 12-record
limit appears sufficient for this *specific factory migration shape*. This is
not proof that 12 cables are sufficient for arbitrary user patches. It is also
not a migration test: no candidate patch files were created or changed.

The current data includes `noiseMix=1.2` in slot 3. This is another reason to
keep `noiseMix` as a mixer-channel attenuator rather than clamping it into the
existing cable `amount` range of -1..1.

## 8. Required production gates

1. **Empty graph:** active notes + zero AUDIO cables to OUT → every sample exactly `0.0f`.
2. **Disconnected intermediate:** a cable into MIX without a route onward to OUT → exact zero at OUT.
3. **VCA bypass:** VCO1.OUT → VCA.IN → OUT.IN is sample-identical whether MIX/VCF are present in or absent from the registry.
4. **Noise bypass:** NOISE.OUT → VCA.IN → OUT.IN works with global-to-per-voice broadcast.
5. **Explicit normal route:** VCOs/Noise → distinct MIX inputs → VCF → VCA → OUT.
6. **Fan-in:** two cables to one MIX input rejected by default; separate MIX inputs sum inside 984.
7. **Fan-out:** one source may feed multiple distinct destinations.
8. **Missing cable:** no fallback or normalized route is audible.
9. **Patch change:** no stale plan, stale state leak, race, use-after-free or stuck voice.
10. **Capacity:** complete patch cable array at 12 succeeds if valid; 13 fails before publication.
11. **C/JS parity:** identical endpoint mapping, module order, signal rules, amount semantics and output traces.
12. **Sanitizers and realtime:** strict C11, ASan/UBSan, concurrency checks, no heap in callback, worst-case 8-voice CPU and RAM measurements.
13. **Factory candidates:** all 13 migrated fixtures pass trace comparison before protected source files are touched.

Tests 1–3 must execute against the actual public production render entry points, not a test-only graph evaluator.

## 9. Implementation blockers to close before coding

| ID | Question | Proposed default | Why it must be explicit |
|---|---|---|---|
| R-01 | Are `mix[]` and `noiseMix` retained as attenuators active only on connected mixer inputs? | Yes, section 4 | Preserves controls without creating hidden paths |
| R-02 | Is the 984's existing `sum / 3` output factor retained for first parity release? | Retain initially, then evaluate headroom separately | Avoids an unreviewed gain change |
| R-03 | Are current CV/GATE/TRIGGER semantics retained as existing control routing while only AUDIO topology becomes fully patchable? | Yes for first DSP slice | Avoids accidental redesign of keyboard/envelope behavior |
| R-04 | Is FX excluded until both C and JS have a real FX DSP module? | Yes | Prevents a UI-only or C/JS-divergent graph node |
| R-05 | Are proposed module IDs 1–15 and the typed endpoint registry frozen append-only? | Freeze only after registry review | Prevents persisted graph identity drift |

Owner decision recorded 2026-12-23: R-01 through R-04 are approved with the defaults in this table. R-05 is only partially decided: new IDs must be append-only, but the numeric module IDs and typed endpoint registry are not frozen until their complete C/JS registry is reviewed. No implementation may silently choose those IDs.

## 10. Governance and current status

- This document is a proposal only.
- No production DSP source, worklet, patch JSON, factory preset, manifest, license, firmware or hardware was changed to prepare it.
- PR #125, #128 and #129 remain untouched.
- `dsp-c/` remains frozen.
- PR #134 remains Draft and unmerged.
- The existing host-integrated PR #129 PASS is a separate baseline and is not evidence that this graph renderer is implemented.
- Tests 9 and 10 remain FAIL/BLOCKED until they pass against the production render entry points.


## 11. Pre-implementation status review — 2026-12-24

This section supersedes stale status wording above where it conflicts with the
owner decisions recorded on 2026-12-23. It does not approve any additional
product behavior.

### 11.1 Confirmed source state

- `engine-c/m55_graph.c` and `web/m55-graph.js` implement the validator/planner
  contract v1.1; C uses caller-owned workspace and no heap allocation.
- Shared fixtures are sourced from `tests/fixtures/patchgraph_v1_1.json`;
  `engine-c/build_and_test.sh` generates the C fixture header from that JSON.
- The planner is not consumed by either production renderer.
- `engine-c/m55_dsp.c:m55_engine_render_f32()` still calls the 984 mixer,
  divides its sum by 3, then runs the ladder filter and 902 gain stage for each
  active voice without consulting explicit AUDIO graph edges.
- `web/m55-worklet.js` retains the equivalent fixed mixer/filter/VCA route.
- `web/model.js:connections()` still synthesizes MIX/VCF/VCA/OUT audio links
  from `mix[]`, `noiseMix`, and fixed links; these are not the saved patch cable
  array and cannot be treated as the graph's source of truth.
- `m55_engine_try_set_patch()` currently calls `sanitize_patch()` before
  queueing. That sanitizer truncates cable_count above 12 and removes disabled
  or incompatible cables. The new graph activation path must validate the
  original cable array and fail closed before this legacy sanitization can
  silently discard graph data.
- Legacy C source and destination enums are separate 8-bit namespaces; the
  graph contract uses globally unique uint16 port IDs. A typed adapter must map
  the complete tuple (legacy source, legacy destination, signal type) rather
  than reusing either raw enum as a graph port ID.
- The current C main-engine branch does not yet include the PWM destination
  additions present in PR #125. This is a dependency for preserving existing
  JS/C modulation parity, not permission to modify PR #125.

### 11.2 Current branch and dependency status

At this review:

| PR | State | Role |
|---|---|---|
| #125 | Draft / open / unmerged | C/JS PWM cable parity |
| #128 | Draft / open / unmerged | engine-c DSP readiness gates |
| #129 | Draft / open / unmerged | integration branch for #125 + #128 |
| #134 | Draft / open / unmerged | Option 2 design, validator and fixtures |

PR #129 head is `b3e14778434032dc74e7657f7f670bc6166ebb93`.
PR #134 head is `7dd4c2a3965692552d3cd989855b8cedba76107e`, based on
`main` at `1d26a9df839d86fc3f7d576098d504b62ca99c76`.

The two heads have diverged (53 commits ahead / 10 behind when comparing
PR #129 head to PR #134 head). Therefore the runtime implementation must not
silently assume that PR #134 already contains the integrated #125/#128 engine
baseline. Resolve the intended dependency/base strategy before changing
production renderer files. PRs #125, #128 and #129 remain untouched.

### 11.3 Latest CI evidence and its limit

On PR #134 head `7dd4c2a3965692552d3cd989855b8cedba76107e`:

- Host validation run `51361641022`: SUCCESS.
- GitHub Pages build run `51361640832`: SUCCESS; deploy was skipped for the
  pull-request event.
- The host job rebuilt and verified the standalone player and ran
  `tests/run_all.sh` successfully.

These results validate the current host suite and bundle consistency. They do
not pass the production DSP gates: empty audio graph exact silence remains
unimplemented, and VCO1 → VCA → OUT bypass remains blocked because no
production renderer consumes the PatchGraph plan. No FM-1 target build,
physical hardware test, firmware flash or deployment is claimed.

### 11.4 Next authorized engineering sequence

1. Review the proposal in
   `docs/architecture/PATCHGRAPH_ENDPOINT_REGISTRY_REVIEW_2026-12-24.md`.
   Approve the semantic endpoint inventory and legacy/audio-bus separation
   before freezing numeric module IDs, unique typed port IDs, scope, fan-in,
   aggregation and legacy cable adapters.
2. Resolve the exact C-engine integration base without modifying PRs #125,
   #128 or #129.
3. Add a separate control-thread compile/validation path that rejects invalid
   graphs before legacy patch sanitization; preserve the bounded SPSC ownership
   model and measure the memory cost of compiled plans.
4. Implement the C production audio graph against the approved registry.
5. Implement the matching JS AudioWorklet graph and patch-model connection view.
6. Run the production-entry-point gates: empty graph = exact silence,
   disconnected intermediate = exact silence, VCO1 → VCA → OUT bypass,
   Noise broadcast, normal MIX → VCF → VCA route, patch-change safety,
   capacity boundary, and C/JS trace parity.
7. Only after those gates pass, prepare separate factory migration fixtures.
   Do not edit the 13 protected factory JSON files or their source manifest in
   this phase.

No merge, main-branch change, factory-preset edit, license change, firmware
flash or deployment is part of this sequence.
