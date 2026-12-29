# M55 v1.2 — General Architecture and Integration Contract

Date: 22 December 2026
Repository: d5vnphr62h-lang/moog55
Working branch: chatgpt/m55-v1-2-general-architecture-2026-12-22
Baseline: PR #120 head 041a07d98325747f4f0a1490e119ddcb8d16a8a8
Status: Architecture document / review draft. No production integration.

## 1. Purpose

This document defines the project-wide structure connecting the historical Moog System 55 model, patch data, validation, simulation, DSP implementation, user interface, presets and eventual FM-1 target.

It is deliberately independent of the still-in-progress historical module inventory. The separate module-by-module research must supply verified facts before those facts are promoted into the canonical registry.

Guiding rule: one canonical patch description, multiple explicit and testable projections. No layer may claim capabilities that the next layer cannot execute.

## 2. Scope and non-goals

In scope:
- Boundaries between historical reference data, the canonical patch model and executable engine behavior.
- Validation and capability layers.
- How simulator, UI, preset fixtures and future firmware adapter consume the model.
- Unresolved architecture decisions recorded without guessing historical facts.
- Acceptance gates for the agreed A → C → B → E → D development order.

Not in scope:
- Reconstructing undocumented module circuitry.
- Declaring the current registry historically complete.
- Replacing the current AUDIO/CV/GATE/TRIGGER model.
- Implementing a registry-to-m55_patch_t compiler in this documentation increment.
- Changing production DSP, firmware, FM-1 MIDI mappings, storage, factory presets or LCD code.
- Merging, flashing, deploying or changing licenses.

## 3. System layers

The architecture is divided into six layers. Each has a distinct source of truth and responsibility.

### L0 — Historical reference catalog

Contains historically documented equipment and source evidence.

Each module record should eventually distinguish:
- Canonical module identity and panel designation.
- Documented revision / serial applicability, when available.
- Physical controls and switch positions.
- Input/output jacks and their electrical or functional descriptions.
- Signal behavior and parameter ranges.
- Source document, page/drawing number and exact quotation or paraphrase.
- Evidence status: verified, disputed, inferred or not yet researched.

A module appearing in the historical catalog does not imply software implementation.

### L1 — Canonical module registry

Describes the normalized module and port model used by patches and the simulator.

The registry owns stable module/port identifiers, direction and signal-domain declarations, coupling, aggregation and multiplicity rules, switch and normal-route metadata, capability and engine-target metadata, and references back to L0 evidence.

The registry must not invent historical behavior to make a fixture validate. Where evidence is incomplete, represent uncertainty explicitly.

### L2 — Canonical patch graph

A patch consists of:
- Schema version and stable patch identity.
- Module instances with unique instance IDs.
- Parameter values attached to the correct instance.
- Routes with explicit source and destination instance/port IDs.
- Route class and required switch/normalization metadata.
- Optional layout metadata with no electrical effect.

A visual wire is a projection of a route record. A UI line must never create or imply a route absent from the patch graph.

A module definition is not a module instance. A patch may contain multiple instances of one module type where the eventual hardware/runtime model permits it.

### L3 — Validation and compilation

Validation is staged. Passing an earlier stage is not proof of a later stage.

1. Strict data boundary: accept only bounded JSON-compatible data; reject unsupported prototypes, accessors, symbols, cycles and non-finite numbers.
2. Structural validation: schema version, required fields, IDs, module types, ports, route classes, limits and references.
3. Semantic validation: direction, signal compatibility, coupling, multiplicity, route provenance, switch references and domain-specific feedback rules.
4. Capability validation: determine whether selected modules/features are implemented, isolated or planned.
5. Engine-target validation: verify every route maps to an actual engine source/destination and the exact pair is accepted by the engine compatibility function.
6. Compilation: translate a validated executable patch into the engine runtime representation (currently the m55_patch_t contract), or return explicit diagnostics for unsupported constructs.

The compiler is a separate stage, not an implicit side effect of validation. No compiler is currently claimed.

### L4 — Runtime and DSP engine

The engine owns voice allocation and note lifecycle, oscillator/noise/filter/envelope/amplifier processing, deterministic event scheduling and modulation updates, bounded route/event pools, parameter sanitization and real-time safety, rendering and output.

The current engine has a fixed signal-processing chain plus a bounded cable interface. It is not equivalent to an unrestricted modular graph. The registry must model that limitation honestly until a graph compiler and corresponding engine implementation exist.

An engine module file or unit test alone does not prove that the module participates in the render path. Record separately:
- Code exists.
- Unit tests exist.
- Render path invokes it.
- Patch data can reach it.
- Physical target build contains it.
- Target/hardware behavior has been measured.

### L5 — UI, simulator and device adapters

The same canonical patch data drives HOME graph view, PATCH route list/editor, module detail pages, validation diagnostics, preset preview, and future generated engine tables and LCD state.

The simulator is a software model, not proof of target timing, RAM, flash capacity, analog response or physical control behavior.

Device adapters translate explicit host/device events. They must not redefine canonical patch semantics or silently alter stock FM-1 behavior.

## 4. Capability is multidimensional

The current v1.2 vocabulary (integrated, isolated, planned) is retained for compatibility in this increment. It must not be interpreted as a complete statement of executability.

For future schema evolution, track these dimensions independently:

| Dimension | Meaning | Example evidence |
|---|---|---|
| Historical status | Whether the module/feature belongs to the selected historical target | Brochure, service manual, panel drawing |
| Software status | Whether implementation code exists | Source file and commit |
| Runtime status | Whether the render path invokes it | Call graph and integration test |
| Patch reachability | Whether a patch can configure/control it | Compiler mapping and route test |
| Target status | Whether it is present in the target build | Exact target build/package |
| Verification status | Whether behavior was measured on intended hardware | Test record with device/revision |

Do not collapse these into one boolean or one overloaded capability label. A module may be historically verified but planned in software; it may have isolated DSP code but no patch route; it may be integrated in the host engine but unavailable on the FM-1 target.

## 5. Signal and route semantics

The current signal vocabulary remains AUDIO, CV, GATE and TRIGGER. Do not replace it globally with a generic voltage type in this increment. A future abstraction may describe electrical quantities, but it must preserve the functional distinctions required by routing, validation and DSP.

Route provenance remains explicit:
- PATCH_CABLE: a user-created connection.
- NORMAL_ROUTE: a documented internal/normalled connection.
- SWITCH_ROUTE: a connection selected by a physical or modeled switch.

These route classes are not interchangeable. The registry must define which route classes are available for each module/port and how switch state affects the graph.

Coupling and modulation behavior must be modeled at the destination/route boundary, not inferred from a generic signal label. AC/DC coupling, linear/exponential frequency modulation, sync, PWM and attenuation are distinct concepts. Their exact availability and semantics are gated by historical research and engine evidence.

Feedback validation must be domain-aware. AUDIO feedback, bounded CV modulation, and GATE/TRIGGER loops are not equivalent. Until each domain has a defined execution model, the validator should reject only proven-invalid structures and issue precise warnings for semantics that remain unspecified.

## 6. Engine adapter contract

The future adapter between the canonical graph and the engine must be explicit and deterministic.

For every module port it must answer:
- Does a corresponding engine source or destination exist?
- Is it a fixed-chain connection or a user-patchable endpoint?
- Which instance(s) does it address?
- Does the engine compatibility function accept this exact signal and endpoint pair?
- Is the destination already occupied or over its fan-in limit?
- Is the feature integrated in the render path?
- Can the parameter be represented without lossy conversion?

The adapter must not silently map semantically different ports to one engine destination, discard routes or module instances, convert AUDIO to CV or vice versa without an explicit rule, pretend a fixed-chain node is freely patchable, or clamp invalid patch values without reporting sanitization.

Compilation should return either a complete executable representation or structured diagnostics. Partial compilation must be an explicit, user-visible mode, never the default.

## 7. Presets and storage boundaries

Preset data is content, not executable code.

- Historical factory patches are read-only reference material.
- Educational/reference fixtures must be labelled as original studies, not exact factory presets unless verified.
- User patches are separate and require an explicit save action.
- The large external catalog must not be silently mapped onto the FM-1's limited internal slots.
- Device slot count, serialization size, atomic-save behavior, flash wear and recovery requirements must be verified before storage contracts are changed.

The canonical patch schema should remain independent of any one physical slot layout. A separate preset adapter handles import/export and explicit slot mapping.

## 8. UI and simulator contract

FM-1 presentation constraints remain:
- 240×240 display.
- Landscape orientation.
- All 27 physical keys remain musical Note On/Off input.
- Internal memory only; no SD-card dependency.
- Charcoal/anthracite hardware appearance, white labels and dark controls.

The UI must render the actual patch graph, distinguish connected/normalled/switch-selected routes, show capability and validation status without presenting planned DSP as operational, provide deterministic paging/overflow behavior, preserve patch and route identity across navigation, and never use a decorative cable as a substitute for an actual route.

The simulator may expose more editing and inspection than the physical screen, but must label simulator-only controls and capabilities.

## 9. Development gates

The agreed order remains A → C → B → E → D.

### Gate A — Registry and patch contract

Exit only when historical facts are linked to evidence or explicitly marked unknown; module/port IDs are stable; strict JSON and structural/semantic tests pass; route classes, multiplicity and coupling rules are explicit; and capability labels do not imply unproven engine reachability.

### Gate C — HOME/PATCH simulator

Exit only when HOME is rendered from actual patch data; every displayed wire maps to one route; PATCH view exposes source, destination, route class and diagnostics; pagination and overflow are deterministic; all 27 keys remain available as musical input; and simulator-only behavior is labelled.

### Gate B — Engine adapter and C model

Begin only after A+C are reviewed. Exit only when compiler coverage is explicit for every supported module/port; unsupported graph constructs fail with structured diagnostics; C/JS parity covers accepted patch behavior; target memory, stack, CPU and real-time budgets are measured; and no existing production behavior is silently replaced.

### Gate E — Preset library

Begin after the schema stabilizes. Exit only when historical and original study patches are clearly distinguished; user patches remain separate; import/export is versioned; and hardware slot mapping is explicit and capacity-verified.

### Gate D — StateSync v2

Begin after the patch schema and engine adapter stabilize. StateSync must transfer versioned patch state, not become a second source of truth.

## 10. Current known constraints and unresolved decisions

At this baseline:
- PR #120 is an open Draft and contains strict JSON/validator reconciliation; it is not production integration.
- The registry accepts a free graph while the current engine has a fixed chain and a bounded cable interface.
- A complete registry-to-m55_patch_t compiler is not present.
- engineTarget checks existence/direction but does not by itself prove exact cable compatibility.
- The 921B signal/output and coupling decisions are under active historical review. Do not edit them based only on assumptions in this document.
- The status and exact historical presence/behavior of 984, 994 and 995 remain unresolved pending source review.
- Parameter schemas and their reject-versus-clamp policy are not complete.
- The strict JSON layer still needs bounded key-count/preflight work before recursive traversal on very large objects can be considered resource-safe.
- Full-suite test reports must distinguish a clean test result from known masked or tolerated failures in frozen reference directories.
- No physical FM-1 or analog System 55 validation is claimed here.

## 11. Evidence and change discipline

Every architecture-affecting change should include baseline commit and branch, files and exact sections changed, tests and exact commands, pass/fail/skip status including masked failures, source citations for historical claims, and an explicit statement of what was not tested.

Keep independent historical research separate from implementation assumptions. When Gemini's module study arrives, reconcile each finding against the catalog and registry in a dedicated evidence pass before changing module definitions.

## 12. Safety boundary

This branch is documentation-only. It does not modify production code, DSP, firmware, FM-1 mappings, factory presets, storage contracts, licenses or deployment configuration.

No merge, firmware flash, release or production integration is authorized by this document.
