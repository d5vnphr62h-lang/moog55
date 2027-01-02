# M55 macro contract v2 — proposal for Blondie Atomic candidates

Status: implementation proposal; no runtime behavior is claimed until both WebPlayer and firmware adapters pass conformance tests.

## Purpose

A macro is a named, user-facing control over one or more existing M55 parameters. It is not a new DSP module or an additional synthesis capability. A macro position is normalized to 0..1 and is mapped deterministically onto an existing parameter's already-supported range.

A two-position toggle is a macro with two named normalized positions (for example Tight and Open). The selected position is stored as patch state. It is not a binary DSP feature: selecting a position writes the mapped value to the same underlying parameter as a continuous macro.

## Proposed data model

Keep the existing `macros: string[]` field unchanged for v1 compatibility. Add optional `macroControls` as a versioned extension only after the schema version and consumers are deliberately upgraded.

Each control:
- `id`: stable unique ID within the patch (M1–M4 or semantic IDs).
- `label`: short UI label.
- `parameter`: exact existing M55 parameter registry key.
- `defaultPosition`: normalized 0..1 control position.
- `mapping`: `linear` or `log`; log is only valid for positive parameter ranges.
- `positions`: optional named discrete positions, each with a normalized `position`. Two positions implement a toggle; more positions implement a stepped selector.
- `scope`: `patch`; no global or cross-patch side effects.

No macro may target an unknown parameter, bypass that parameter's declared range, create a cable implicitly, or invoke unsupported DSP. Multiple macros may not write the same parameter unless a future explicit arbitration rule is added. A macro change must be equivalent to changing that parameter through the normal M55 parameter control.

## Runtime invariants

1. The authoritative target is the existing parameter registry in `web/model.js` and the matching firmware parameter/control registry.
2. The WebPlayer and firmware adapters must use the same normalized mapping and rounding rules.
3. Patch load applies `defaultPosition` deterministically; toggle selection applies the selected named position.
4. Macro metadata is presentation/control metadata only. It must not alter engine topology, add modules, or exceed existing parameter limits.
5. Unsupported target parameters cause a clear compatibility failure; they must never be silently ignored or approximated.
6. A macro must be reflected in the ordinary parameter value, so the LCD, patch state, persistence and audio engine agree.
7. No hidden automation, modulation source, or parameter coupling is implied by a macro.

## Atomic candidate mappings

### ATOMIC PULSE

Four continuous macro controls, with the supplied Fabric defaults interpreted as normalized positions:
- Cutoff → `vcf.cutoff`, default position 0.55.
- Resonance → `vcf.res`, default position 0.28.
- Drive → `fx.drive`, default position 0.45.
- Space → `fx.rev.mix`, default position 0.38.

These positions are not raw Hz or gain values. The adapter maps them through the target parameter's declared range. This preserves the patch's actual base values unless the owner explicitly chooses macro position as the authoritative load value. Before implementation, resolve this distinction: the patch's current base cutoff is 1850 Hz, while a normalized logarithmic cutoff position of 0.55 would map to a different frequency. The initial implementation should preserve base parameter values and expose macro positions as UI metadata until a consistent position-to-value contract is approved.

### ATOMIC BASS

Four two-position controls, mapped only to existing M55 parameters:
- Cutoff → `vcf.cutoff`: Tight 0.25; Open 0.70. Default Tight.
- Resonance → `vcf.res`: Dry 0.15; Bite 0.45. Default Dry.
- Drive → `fx.drive`: Clean 0.30; Grit 0.80. Default Grit.
- Decay → `eg.d`: Staccato 0.12; Push 0.35. Default Staccato.

The values above are normalized positions, not seconds or raw parameter values. The target parameter mapping must use the authoritative M55 range and the same mapping in both runtimes. In particular, `eg.d` is logarithmic and its existing range is 1 ms–10 s. The macro must not introduce a new envelope stage or alter the ADSR model.

## Compatibility and rollout

- Do not change the meaning of the existing v1 `macros` string array.
- Do not put `macroControls` into v1 candidate records while the v1 JSON Schema rejects additional properties.
- First add a versioned schema extension and shared validation/conformance tests.
- Then implement WebPlayer adapter and firmware adapter against the same test vectors.
- Only after both adapters pass should candidate patches carry executable macro controls.
- A target that lacks a listed parameter must report the patch as incompatible; no fallback mapping.
- This proposal does not change factory-bank capacity, INIT semantics, user-slot allocation, or firmware release state.

## Required tests

- Every macro parameter exists in the authoritative registry.
- Every normalized position is finite and in [0,1].
- Every mapped raw value is within the existing parameter min/max.
- Log mappings reject non-positive bounds.
- Named positions are unique and have stable ordering.
- Default and toggle positions map to identical raw values in JS and C within the agreed numeric tolerance.
- Applying a macro changes only its declared parameter and does not change cable topology.
- Save/load round-trip preserves selected position and effective parameter value.
- Existing v1 patches load unchanged.
