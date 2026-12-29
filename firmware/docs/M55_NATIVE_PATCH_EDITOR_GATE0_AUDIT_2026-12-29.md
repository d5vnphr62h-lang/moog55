# M55 Native Patch Editor — Gate 0 Source Audit

**Status:** SOURCE AUDIT — partial; implementation not started  
**Date:** 2026-12-29  
**Parent design:** `M55_NATIVE_PATCH_EDITOR_DESIGN_2026-12-29.md`  
**Target:** M55 Pocket firmware on the physical FM-1  
**Baseline inspected:** `integration/m55-pr163-169-reconciliation-2026-12-28`, HEAD `b8b97ce8be4ee8c697ae87a71bcf47a76c8911f2`

## Owner decision — unambiguous product requirement

The four patch-editor views are a committed design direction for the **native FM-1 firmware**:

1. Module View
2. Matrix View
3. Cable View
4. Recipe View

All four must be available as ways to inspect/edit the same native firmware patch state on the FM-1 itself. They are not WebPlayer-only features, optional mock-ups, or separate routing implementations. The WebPlayer is the functional/reference implementation used to inform behaviour and compare results; it is not the delivery target for this feature.

The physical FM-1 screen, encoders and buttons are the primary interaction surface. No computer, browser, mouse, touchscreen drag gesture or external controller may be required to use the four views. Touch/drag may be an enhancement only if the actual platform supports it and hardware tests prove it reliable.

This is a product-level design requirement, not evidence that the feature has already been implemented or hardware-validated.

## 1. Verified firmware and persistence facts

### Display and touch

- `firmware/app/app.h` defines `APP_CANVAS_PX (240u * 240u)`.
- The same header defines `APP_TOUCH`.
- `firmware/app/app.c` includes `touch.h` and calls `touch_keys()` in the input/ownership path.
- These facts establish touch-related platform integration, but do **not** establish coordinate-based touch hit-testing, cable dragging, or a usable drag event API for this editor.
- Do not design any essential editor action around dragging until the platform touch implementation is inspected and proven on hardware.

### Existing app controls and mode boundaries

Source inspection of `firmware/app/app.c` confirms:
- The normal edit pages are enumerated as VCO1, VCO2, VCO3, MIX, VCF, EG, EG-A, EG-B, LFO, VCA, FX, REVERB and 952.
- `edit_mode` is the current write-protection state.
- `seq_ui_mode` and `arp_enabled` route the UI into separate sequencer and arpeggiator screens.
- The current normal renderer draws four parameter boxes, one per K encoder.
- The sequencer screen already uses a dedicated physical-control contract, including ALGO/SELECT and K1–K4 roles; ARP also has its own dedicated control contract.
- The exact physical identifier-to-control mapping comes from the FM-1 platform headers included by `plat.h`; those definitions are not contained in the inspected application header. Therefore the exact hardware map remains a Gate 0 item and must not be guessed from app-level names alone.

**Consequence:** the patch editor must be a clearly entered, mode-scoped submode. It must not steal or reinterpret controls while SEQ/ARP is active. The exact button/encoder assignment must be documented from the actual platform definitions before UI implementation.

## 2. Cable model and compatibility findings

Source: `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c`.

- `M55_MAX_CABLES = 12`.
- Source enum count: 11.
- Destination enum count: 14.
- Signal types: AUDIO, CV, GATE and TRIGGER.
- Each stored cable contains `src`, `dst`, `sig_type`, `amount` and `enabled`.
- `m55_cable_compatible(src, dst, sig_type)` is the authoritative legality function.
- Compatibility is signal-type-specific. The UI must never collapse all connections into generic lines or treat every legal pair as audio.
- Engine processing has distinct behaviour for special trigger destinations VCO2_SYNC and VCO3_SYNC, and for LFO_RATE modulation. A view-model must preserve those semantics.

### Amount-range discrepancy — must be resolved

Two source-level rules currently differ:

1. `firmware/app/user_patches.c::patch_valid()` accepts enabled cable amounts in the range **-8.0 to +8.0**.
2. `engine-c/m55_dsp.c` clamps cable amounts to **-1.0 to +1.0** in runtime processing (and the engine sanitization path also bounds the value).

This means a user patch may be accepted by persistence with an amount that the DSP later reduces. The new editor must not silently expose a misleading effective range.

**Required resolution before Gate 1 implementation:** decide and test one canonical amount contract. Preferred direction is to expose the engine-effective range in the editor and align persistence validation with it, but changing existing persistence validation or schema behaviour requires an explicit compatibility/migration review. Until that review is complete, the editor must not write values outside the proven effective range.

### Duplicate and disabled entries

- `patch_valid()` validates compatibility and amount for enabled entries, but the inspected code does not reject duplicate source/destination/type tuples.
- Engine sanitization skips disabled cables and compacts enabled compatible entries.
- Therefore the UI needs a deterministic duplicate policy and must not assume cable array indices remain stable after the engine sanitization boundary.
- Any proposed operation must be validated against a local candidate before a single commit. Invalid operations must leave the original patch unchanged.

## 3. User-patch persistence findings

Sources: `firmware/app/patch_state.h`, `firmware/app/user_patches.h`, `firmware/app/user_patches.c`, `firmware/app/app.h`.

- Four user-patch slots are defined.
- The app store map allocates four independent A/B storage object pairs in the checked user-data window.
- `m55_saved_patch_t` contains the complete `m55_patch_t dsp` plus auxiliary sequence/ARP/960/FX state.
- The current user-patch schema is version 4.
- The schema-4 record stores the complete current `m55_patch_t`, including `cable_count` and the fixed `cables[M55_MAX_CABLES]` array.
- `patch_copy()` explicitly copies cable count and every cable field, including source, destination, signal type, amount and enabled state.
- Save/load validation calls `patch_valid()`, which checks enabled cable enum bounds, signal-type bounds, amount range and `m55_cable_compatible()`.
- Schema-3 and schema-2 migration layouts also contain cable count and cable arrays. The existing migration path therefore has cable persistence history that must be preserved.

**Conclusion:** the current user-patch persistence model already has a place for stored patch cables. The four-view editor should use this existing state and persistence path; it must not invent a parallel cable store or casually change the save schema.

**Still to inspect:** the exact app-level save/load call sequence and whether every patch-editor commit updates the intended user-patch state before SAVE. The storage module's cable serialization alone does not prove that the UI's save workflow is correct.

## 4. Gate 0 open items

1. Inspect the actual FM-1 platform header/source supplying `plat.h` and record exact physical button/encoder identifiers and semantics.
2. Inspect touch implementation and determine whether coordinate events exist; treat drag as unsupported until proven.
3. Enumerate the complete legal source/destination/signal-type tuple set directly from `m55_cable_compatible()`, then cross-check it against existing engine tests.
4. Resolve the persisted ±8 versus runtime ±1 cable amount discrepancy without breaking old user-patch compatibility.
5. Define duplicate tuple semantics, including whether disabled duplicates are retained or compacted.
6. Trace app-level save/load and confirm cable edits persist only through the intended user-patch SAVE flow.
7. Audit fixed/derived paths in the DSP separately from stored cable entries before implementing any Cable View diagram or recipes.

## 5. Gate status

- **SOURCE-VERIFIED:** 240x240 canvas; touch compile flag and key-level touch use; four user slots; schema-4 patch persistence includes cable fields; 12-cable fixed model; compatibility function; signal-type-specific engine processing; current edit/SEQ/ARP mode separation.
- **PARTIAL:** physical control mapping; touch capability; app-level save workflow.
- **OPEN CONTRACT ISSUE:** persistence amount range ±8 versus runtime effective range ±1.
- **NOT YET PROVEN:** complete legal-tuple inventory against test oracle; duplicate policy; final view-model contract.
- **NOT IMPLEMENTED:** no firmware source changes or editor UI.
- **HARDWARE-PENDING:** all physical ergonomics, legibility, save/load and runtime acceptance.

No merge, firmware flash, factory-patch modification, license change or unrelated configuration change is authorized by this audit.
