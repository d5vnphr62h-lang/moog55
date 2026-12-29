# M55 Native Patch Editor — Architecture and Interaction Proposal

**Status:** DESIGN PROPOSAL — owner direction confirmed, implementation not started  
**Date:** 2026-12-29  
**Base:** PR #172 integrated candidate, HEAD `b8b97ce8be4ee8c697ae87a71bcf47a76c8911f2`  
**Scope:** M55 Pocket firmware on FM-1. The WebPlayer is the functional/reference implementation, not the product target for this work.

## 1. Decision and objective

The firmware should expose four complementary ways to understand and edit a patch:

1. **Module View** — start from the module or parameter the musician wants to change.
2. **Matrix View** — create, inspect, enable/disable, and adjust legal source-to-destination connections in a compact matrix.
3. **Cable View** — inspect the signal topology as a visual patch diagram and create connections by selecting endpoints; touch/drag is optional, never required.
4. **Recipe View** — select a musical intent and apply a transparent, deterministic set of legal patch connections.

These are four views over one patch model. They must not create four routing implementations, four independent cable stores, or a second DSP path.

The WebPlayer remains the behavioural and conceptual reference. The FM-1 firmware UI is the actual deliverable and must be designed around its 240x240 display and physical controls.

## 2. Source baseline verified

At integrated HEAD `b8b97ce8be4ee8c697ae87a71bcf47a76c8911f2`:

- `firmware/app/app.h` defines a 240x240 canvas (`APP_CANVAS_PX`).
- `firmware/app/app.c` owns the editable mirror `ui_patch`; `commit_ui_patch()` publishes changes using the engine patch queue.
- Existing edit protection is controlled by `edit_mode`; the EDIT → LOCKED transition is intentional and must remain effective.
- Four parameter encoders are read as `EN_K1`..`EN_K4`; the preset encoder is read separately as `EN_PRESET`.
- `B_SEL` currently advances the edit page in normal edit mode and has dedicated meanings in SEQ/ARP modes. New behaviour must be mode-scoped and must not break those existing meanings.
- `engine-c/m55_dsp.h` defines `M55_MAX_CABLES = 12`, source/destination enums, signal types AUDIO/CV/GATE/TRIGGER, and `m55_cable_t { src, dst, sig_type, amount, enabled }`.
- `m55_cable_compatible()` is the authoritative legality check.
- The firmware already has bounded patch storage and a main-loop UI / audio-engine patch handoff.

This is source-level feasibility evidence only. No new UI has been implemented or tested on hardware.

## 3. Core architecture

### 3.1 Single source of truth

The canonical editable routing state remains `ui_patch.cables[]` and `ui_patch.cable_count`. The engine continues to receive a validated `m55_patch_t` through the existing patch handoff.

All views read and edit the same canonical entries:

- Module View resolves a target parameter to legal source candidates.
- Matrix View presents legal source/destination pairs.
- Cable View visualizes the same stored cables and separately marks fixed/implicit signal paths.
- Recipe View produces a proposed list of cable edits, validates it, then applies it through the same patch-edit transaction.

No view may directly alter engine internals or bypass patch validation.

### 3.2 Separate stored, derived, and proposed connections

The UI must distinguish three classes:

1. **Stored patch cables:** explicit entries in `ui_patch.cables[]`; these are user-editable and consume the 12-cable limit.
2. **Derived/fixed signal paths:** paths implied by the engine's fixed topology and patch parameters; display-only unless an explicit engine capability says otherwise.
3. **Recipe proposals:** temporary candidate edits; not committed until the user confirms.

Do not turn every line displayed by the WebPlayer's derived `connections()` view into a stored cable. In particular, do not duplicate fixed mixer/filter/VCA/output paths as patch cables.

### 3.3 Bounded edit transaction

Each user operation should:

1. Copy `ui_patch` into a bounded local candidate.
2. Add, update, disable, or remove one or more cable entries.
3. Check source and destination enum bounds, signal type, amount range, duplicate policy, and `m55_cable_compatible()`.
4. Check `cable_count <= M55_MAX_CABLES`.
5. Commit once through `commit_ui_patch()` only if the entire operation is valid.
6. Display a concise success or rejection message.

Recipe application must be atomic: either the complete validated recipe is applied, or no change is made.

Do not allocate memory dynamically. Do not edit the patch from the audio callback. Keep all navigation, validation, and drawing in main-loop context.

## 4. Interaction design for the FM-1

The display is 240x240. The UI should use a consistent header, content region, four encoder labels/value fields, and a footer with current mode and action hints.

The four encoders should be context-sensitive, but their roles must remain visible on screen. Avoid hidden gestures and avoid requiring precise touch targets.

### 4.1 Module View — default editing entry

Purpose: start with a musical goal or a parameter, not with a cable.

- Select a module/parameter using the navigation control and page selection.
- Show current value and existing modulation sources.
- Offer an explicit `ADD MOD` action.
- Present only legal source candidates for that destination.
- After source selection, expose amount and polarity only where supported by the engine contract.
- Show the resulting connection in the shared cable list/diagram.

Example: on VCF cutoff, select `ADD MOD`, choose LFO, then set the amount. The user should not need to navigate to the LFO output first.

### 4.2 Matrix View

Purpose: provide a predictable, compact alternative to drawing cables.

- Rows represent legal sources; columns represent legal destinations, or use a two-stage source/destination selector if the complete grid is too dense at 240x240.
- Show only legal source/destination pairs, using `m55_cable_compatible()` as the authority.
- Distinguish no connection, active connection, disabled connection, and selected cell.
- Selecting an empty legal cell starts a connection; selecting an existing cell edits it.
- Amount editing is a separate step, not an overloaded navigation gesture.
- Show signal type (AUDIO/CV/GATE/TRIGGER) explicitly.

A full all-to-all matrix is not assumed to fit legibly on the physical display. The first implementation should use a paged/filtered matrix or source-first compact matrix and verify readability in the actual 240x240 renderer.

### 4.3 Cable View

Purpose: retain the intuitive visual patch-cable metaphor.

- Display modules and endpoints in a compact diagram.
- Show stored patch cables with signal-type distinction.
- Show fixed/derived paths with a visibly different style.
- Create a cable by selecting a source endpoint and then a destination endpoint.
- Dragging between endpoints may be added later if the touch hardware and event model support it reliably; it is not a dependency.
- Selecting a stored cable opens amount/type/enable/remove actions.
- Never imply that a display-only fixed path is an editable patch cable.

### 4.4 Recipe View

Purpose: help users create useful musical routings without learning every endpoint first.

Initial recipes should be small and explicit, for example:

- LFO → VCF cutoff (slow filter movement)
- EG → VCF cutoff (filter contour)
- LFO → VCA gain (tremolo)
- S960 CV → supported oscillator/filter destination (step modulation)

The final list must be generated from verified engine-supported combinations, not from generic modular-synth assumptions.

For every recipe, show:
- a plain-language description;
- exact source and destination endpoints;
- signal type and default amount;
- how many cable slots it will consume;
- any existing cables it will replace or conflict with.

Require confirmation before applying. Never silently replace an existing cable. If capacity or compatibility checks fail, leave the patch unchanged and explain why.

## 5. Physical control contract — proposal, subject to control-map validation

Use the existing controls; do not assume extra buttons or encoders.

- EDIT remains the master write-protection toggle. When locked, all patch mutation actions are disabled.
- A dedicated patch-editor submode should be entered explicitly from the existing edit UI.
- PRESETS remains preset navigation outside the patch editor. Its role inside the editor must be explicitly indicated before it is repurposed.
- The four K1–K4 encoders should have on-screen dynamic labels for the current context (for example: SELECT / SOURCE / DEST / AMOUNT). Their exact roles may change by view, but must be stable within each view.
- B_SEL should confirm/advance only inside the patch-editor submode; preserve its current SEQ and ARP behaviour.
- HOME should provide a safe exit/back route without committing a partial operation.
- Existing SEQ, ARP, FX, ENV, LFO, GLO, SAVE, PLAY, REC, octave, and note-key behaviour must remain intact.

The exact button/encoder assignment must be checked against the FM-1 platform control definitions and hardware before implementation. This proposal does not assert an unverified physical mapping.

## 6. Firmware resource and display constraints

- Keep the 240x240 framebuffer; do not allocate a second framebuffer.
- Use fixed-size arrays bounded by the existing 12-cable limit and enum counts.
- Avoid heap allocation and expensive graph layout in the audio path.
- Precompute or incrementally build small view-model data in main-loop context.
- Keep drawing deterministic and bounded.
- Measure pool, stack, and render cost after each view is introduced.
- The integrated PR #172 package baseline previously reported 70,204 bytes of remaining pool. That is a baseline, not a guaranteed budget for this feature; all new memory must be measured on the resulting exact HEAD.

## 7. Implementation sequence

### Gate 0 — control and contract audit
- Confirm all physical encoder/button identifiers from the actual FM-1 platform headers and the current app mapping.
- Enumerate every legal source/destination/type tuple from the engine and test oracle.
- Document fixed/derived paths separately from stored patch cables.
- Confirm patch serialization and user-preset persistence semantics for cable entries.

### Gate 1 — shared patch-editor view model and host tests
- Add a small, pure-C, allocation-free view-model layer.
- Add validated operations: add, update amount, enable/disable, remove, enumerate legal candidates, and apply recipe atomically.
- Test capacity, duplicates, invalid enums, incompatible signal types, amount bounds, full-capacity failure, and rollback/no-partial-mutation.
- Do not change rendering yet.

### Gate 2 — Module View and Matrix View
- Implement Module View first, then a paged/filtered Matrix View.
- Test each UI action against the resulting `ui_patch` and engine patch handoff.
- Preserve EDIT lock and all existing modes.

### Gate 3 — Cable View
- Add a compact diagram and endpoint-selection flow.
- Test that stored cables and derived paths are visually distinct.
- Keep touch-drag optional.

### Gate 4 — Recipe View
- Add only recipes with verified legal endpoints.
- Test atomic apply, cable-slot accounting, conflict handling, and persistence.

### Gate 5 — integrated validation
- Run host app/UI tests and all existing M55 test suites.
- Run PI32v2 target build and FM1Kit static package/recovery audit on the exact final HEAD.
- Measure pool/stack/render impact.
- Hardware acceptance remains separate: physical navigation, legibility, edit lock, persistence, audio continuity, and no accidental patch changes.

## 8. Acceptance criteria

The feature is not accepted unless:

1. All four views edit or inspect the same canonical patch state.
2. Every stored cable is accepted by the engine's compatibility rules.
3. No derived/fixed path can accidentally be stored as a duplicate patch cable.
4. Invalid or over-capacity operations leave the patch byte-for-byte unchanged.
5. Recipe application is atomic and transparent.
6. EDIT → LOCKED blocks all mutations and preserves the existing safety behaviour.
7. SEQ/ARP and existing edit pages retain their current operation.
8. No audio callback allocation, blocking, or UI work is introduced.
9. Exact-HEAD host and target evidence is recorded.
10. Physical FM-1 testing is explicitly recorded separately from CI/static evidence.

## 9. Evidence status and governance

- **SOURCE-VERIFIED:** the current firmware has a 240x240 canvas, a UI patch mirror and engine handoff, four parameter encoders, existing edit lock, and the engine's bounded 12-cable model with compatibility validation.
- **DESIGN PROPOSAL:** the four-view interaction architecture and implementation sequence in this document.
- **NOT YET PROVEN:** display legibility, physical control ergonomics, memory/render headroom after implementation, and hardware behaviour.
- **HARDWARE-PENDING:** all physical FM-1 acceptance tests.

This document does not authorize merging, flashing firmware, changing licenses, changing existing factory patches, or weakening the EDIT lock. PR #172 remains a separate Draft / HOLD integration baseline. This proposal is a separate feature branch and must remain Draft / HOLD until reviewed and validated.


## Gate 1 implementation contract — bounded C cable transactions

The first implementation slice adds a small pure-C transaction API in:

- `engine-c/m55_patch_editor.h`
- `engine-c/m55_patch_editor.c`

It is deliberately separate from the audio callback and allocates no memory. It operates on a caller-owned candidate `m55_patch_t`; the app remains responsible for committing a successful candidate through its existing patch handoff.

### Canonical cable-edit rules

- New cable amounts are restricted to the engine-effective range **[-1.0, +1.0]** and must be finite.
- The API validates the exact typed tuple with `m55_cable_compatible()`.
- One stored slot is allowed per exact `(src, dst, sig_type)` tuple. A repeated exact tuple is rejected as a duplicate; it is not silently overwritten.
- The same source/destination endpoints may coexist under different signal types when each typed tuple is independently legal. The UI must always show the signal type.
- Capacity is the existing `M55_MAX_CABLES = 12`.
- Update changes amount/enabled state by slot index; remove compacts the fixed array.
- Every failed operation leaves the original patch byte-for-byte unchanged.
- The helper functions do not alter persistence schema, factory patches, UI modes, or audio-thread behaviour.

### Legacy amount compatibility

The pre-existing user-patch persistence validator accepts a wider range (±8) than the DSP's effective runtime range (±1). This first editor API does **not** rewrite historical stored values or change the persistence validator. New and edited values are bounded to ±1. The wider legacy acceptance remains a separately tracked compatibility/migration issue; the UI must avoid presenting an unbounded legacy value as though the DSP applies it unchanged.

### Test coverage

`engine-c/test_m55_patch_editor.c` exercises valid/invalid typed cables, finite/range checks, duplicate rejection, distinct legal signal types on shared endpoints, update, disable, remove, capacity and byte-for-byte failure atomicity. It is included in `engine-c/build_and_test.sh`.

This is a Gate 1 engine/helper slice only. It does not yet add Module View, Matrix View, Cable View or Recipe View to the firmware screen.


## Gate 1 — fixed-size view-model projections

The native C layer now also exposes fixed-size, allocation-free projections:

- **Module View projection:** for one destination and signal type, enumerates only compatible source candidates and reports whether each exact typed cable is stored, enabled and its current amount.
- **Matrix View projection:** builds legal-source bitmasks for every destination/signal-type cell and separate bitmasks for currently enabled stored cables.
- **Cable View projection:** copies only the stored cable slots, retaining slot index and enabled state. It does not insert fixed/derived audio paths or controller routes into the editable cable list.

All projections read the same `m55_patch_t`; none owns a second patch model. They are data projections only, not a rendered screen or control-navigation implementation.

The host test now checks Module View candidate/connected state, Matrix View legal and connected masks, and Cable View stored slot projection. The new projections remain subject to target compiler and memory/stack review before app integration.


## FM-1 target build integration

The canonical editor source is staged into the firmware build by `firmware/sync_engine.py`, and `firmware/app/fm1.toml` explicitly includes `dsp/m55_patch_editor.c` in the target O2 compilation list.

Target workflow run #353 compiled `dsp_m55_patch_editor.o` with the pinned FM-1 toolchain and produced a firmware package. At this stage no app code calls the helper, so the linker does not pull the unused helper functions into the final image. The target compile proves compiler compatibility only; linked resource impact must be measured after app-level integration.
