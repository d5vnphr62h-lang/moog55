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


## 6. Additional source trace — app save flow and legal tuple inventory

### App-level save/load trace

Further inspection of `firmware/app/app.c` confirms:

- `select_preset()` loads user slots through `m55_user_patch_load()`, then assigns the loaded `saved.dsp` to `ui_patch` and `saved.aux` to `ui_aux`.
- Empty user slots fall back to the current base patch and show `USER EMPTY - EDIT/SAVE`.
- `save_current()` builds `m55_saved_patch_t` from the current `ui_patch` and `ui_aux`, then calls `m55_user_patch_save()` for the selected user slot.
- Saving while a factory/init preset is selected does not overwrite that factory patch; the non-user path only saves settings.
- Therefore cable edits made in `ui_patch` will be included in the existing user SAVE operation, provided the editor commits into `ui_patch` and the user is on a user slot when SAVE is invoked.

This verifies the app-level save/load route at source level. It does not yet verify physical SAVE interaction, power-loss behaviour in hardware, or end-to-end cable round-trip tests.

### Compatibility tuple inventory — source-derived, oracle cross-check pending

The compatibility function contains 11 source enum values, 14 destination enum values and four signal types. Direct enumeration of its current branches gives:

| Signal type | Legal source/destination tuples |
|---|---:|
| AUDIO | 25 |
| CV | 74 |
| GATE | 9 |
| TRIGGER | 12 |
| **Total** | **120** |

These are source-derived tuple counts, not yet CI-proven test-oracle counts. Some endpoint pairs can be legal under more than one signal type, so 120 is the count of typed tuples, not necessarily 120 distinct source/destination endpoint pairs.

The inventory must be materialized as an explicit test fixture and cross-checked against the existing engine test suite before Gate 0 is closed. Recipe definitions and UI candidate lists must be generated from this exact typed legality contract, not from assumptions about generic modular synthesizers.

## 7. Updated Gate 0 status

- **SOURCE-VERIFIED:** app-level user-slot save/load path includes the current `ui_patch`; factory presets are not overwritten by the user SAVE path; source-derived legal typed tuple counts are 25 AUDIO / 74 CV / 9 GATE / 12 TRIGGER.
- **ORACLE-CROSS-CHECK-PENDING:** explicit 120-tuple fixture against existing tests.
- **STILL OPEN:** exact platform control definitions and touch-coordinate capability; amount-range contract; duplicate semantics; fixed/derived path inventory.


## 8. Pinned FM-1 platform control and touch contract — now source-verified

The firmware build pins `tidelands/fm1-base` at commit `e635cda7a27e30d6d20876a5ae2eefac511e4705`. The relevant platform API was inspected at that exact pinned commit:

- `include/plat.h`
- `lib/touch.h`

### Physical button identifiers

The platform header defines the panel button enum in this order:

`B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTDN, B_OCTUP`.

The FM-1 panel comment explicitly notes that Felucca calls the second button SCL while the panel prints **SEL**. Firmware code uses:
- `B_SEL`: normal edit-page advance; in SEQ it toggles sequencer settings; in ARP it toggles ARP settings.
- `B_EDIT`: toggles EDIT enabled/locked.
- `B_HOME`: selects the INIT preset.
- `B_SAVE`: calls `save_current()`.
- `B_ENV`, `B_LFO`, `B_GLO`, `B_FX`: direct page shortcuts in normal mode.
- `B_SEQ` and `B_ARP`: enter/leave their dedicated modes.

### Physical encoder identifiers

The platform header defines:

`EN_SELECT, EN_ALGO, EN_PRESET, EN_K1, EN_K2, EN_K3, EN_K4`.

Firmware usage confirms:
- `EN_PRESET`: preset navigation.
- `EN_ALGO`: selects the 960 row, normal sequencer pattern, or ARP mode, depending on active mode.
- `EN_SELECT`: selects the 960 stage, sequencer step, or ARP octave, depending on active mode.
- `EN_K1`–`EN_K4`: four context-sensitive parameter encoders; in normal EDIT mode they edit the four parameters on the current page.

This is the software role mapping. It does not by itself establish the physical placement of each encoder on the chassis; the view design should use the printed control labels and verify placement on the actual unit before hardware acceptance.

### Touch capability — important correction

The pinned `lib/touch.h` describes **velocity and pressure sensing on the 27 musical keys**. Its API exposes key press/release events, held-key state, velocity and pressure. It is not a touchscreen coordinate API and exposes no screen hit-testing or drag coordinates.

Therefore, for the current pinned platform:
- **Touchscreen cable dragging is not available through the existing touch API.**
- Cable View must use a deterministic encoder/button endpoint-selection workflow.
- No essential feature may depend on touch dragging.
- Touch/pressure on the musical keyboard may later be used for musical expression, but it is unrelated to patch-diagram interaction.

### Interaction consequence

The editor must work with the existing physical controls only. A candidate control design is:
- `EN_ALGO` or `EN_PRESET` selects the current view/list context only when the screen labels that role;
- `EN_SELECT` moves the selection/cursor;
- `EN_K1`–`EN_K4` edit the four visible fields, with dynamic on-screen labels;
- `B_SEL` confirms/advances inside the patch-editor submode only;
- `B_HOME` exits safely without committing an incomplete cable operation;
- `B_EDIT` remains the global write-protection gate;
- `B_SAVE` retains its existing user-patch SAVE semantics.

This is a candidate interaction contract, not yet an implementation mapping. Exact assignment and button precedence must be tested against the existing input loop and on hardware. In particular, the editor must not intercept B_SEL/EN_ALGO/EN_SELECT while SEQ or ARP is active.

## 9. Revised Gate 0 status

- **SOURCE-VERIFIED:** exact pinned platform button and encoder enum identifiers; existing software roles; touch API is keyboard velocity/pressure only and has no screen coordinates.
- **CLOSED FOR DESIGN:** no drag dependency; Cable View will use endpoint selection through encoders/buttons.
- **STILL OPEN:** detailed editor control assignment and precedence; amount contract; duplicate semantics; fixed/derived path inventory; compatibility tuple test-oracle cross-check.


## 10. Stored patch cables versus derived topology — source comparison

The WebPlayer's `web/model.js::connections()` intentionally returns more than the patch cable array. It derives display connections from the patch parameters and active control state. Its own source comment distinguishes the patchable endpoints from the complete displayed topology.

The derived display includes:
- VCO outputs into MIX when their mix levels are non-zero;
- NOISE into MIX when its level is non-zero;
- the fixed MIX → VCF → VCA → OUTPUT signal chain;
- the envelope-to-VCA path, which differs between legacy ADSR and dual-911 mode;
- FX insertion/return display when FX is active;
- KBD, SEQ, S960 and ARP control/gate paths when their control states are active;
- LFO pitch and amplitude modulation paths when those depths are active.

The native DSP source independently confirms the fixed oscillator/mixer/filter/VCA/output processing path and the dedicated controller/envelope processing. Those paths are not additional entries in `m55_patch_t.cables[]`.

**Editor rule:** the native Cable View may display these paths as context, but they must be marked as fixed/derived and must not be selectable for deletion or consume one of the 12 stored cable slots. Only entries in the canonical stored cable array are editable patch cables. Recipe View must not generate a recipe by duplicating a fixed path or a control route that is already managed elsewhere in firmware.

### Cross-runtime boundary

The WebPlayer's derived graph is a useful reference for the distinction between stored and implicit connections, but it is not itself the firmware routing model. The firmware editor must derive its display from native patch fields and the native runtime/control state. Do not copy WebPlayer-only controller nodes or names into firmware unless a matching native source is verified.

## 11. Test status for the compatibility matrix

An exhaustive C test fixture has now been added at `engine-c/test_m55_cable_compat_matrix.c`. It compares every source × destination × signal-type cell against explicit expected bitmasks, verifies per-type counts, and checks invalid enum bounds. `engine-c/build_and_test.sh` now runs this test as part of the canonical engine C suite.

**CI status:** run `52434438223` (M55 FM-1 host validation, run #1315) completed **SUCCESS** on code/test HEAD `61707a1fffaec35f2a86223468b97a6672df6475`. Its canonical engine C regression step passed, including the new exhaustive compatibility matrix. The two commits after that tested code HEAD contain documentation changes only; a GitHub compare confirms no code or test files changed. The current PR head is `bccfc5c18559d0bb069786aa9c99763b11b3d724`. Therefore the compatibility test source and build-script integration are unchanged on the current PR head.

## 12. Revised Gate 0 status

- **SOURCE-VERIFIED:** stored cables are distinct from WebPlayer/native fixed and derived topology; fixed signal chain and controller/envelope paths are not additional stored cable slots.
- **CI-PROVEN (code/test HEAD `61707a1`):** exhaustive 120-cell typed compatibility oracle test; canonical engine C regression suite passed. Current PR HEAD adds documentation only after that tested code HEAD.
- **STILL OPEN:** exact editor control precedence; amount contract and backward-compatible handling; duplicate semantics; native controller-path display inventory and recipe eligibility.


## 13. Gate 1 — bounded cable transaction layer implemented and host-validated

The first native C implementation slice is now present:

- `engine-c/m55_patch_editor.h`
- `engine-c/m55_patch_editor.c`
- `engine-c/test_m55_patch_editor.c`
- `engine-c/build_and_test.sh` includes the new test.

The API is a main-loop helper, not an audio-thread API. It performs no heap allocation and works on a caller-owned `m55_patch_t`. A successful operation changes the supplied candidate; every failure leaves the patch byte-for-byte unchanged.

Verified behaviours covered by the test:
- typed compatibility validation through `m55_cable_compatible()`;
- finite amount range [-1.0, +1.0];
- rejection of duplicate exact `(src,dst,sig_type)` tuples;
- acceptance of the same endpoints with distinct legal signal types;
- update of amount/enabled state;
- removal with bounded array compaction;
- full 12-slot capacity handling;
- invalid index, invalid tuple, non-finite and out-of-range amount rejection;
- byte-for-byte unchanged state on all tested failure paths.

The persistence validator was not changed. Legacy ±8 values remain a separate compatibility/migration issue; the new editor API only creates or edits values in the engine-effective range.

### CI evidence

- **PASSED:** M55 FM-1 host validation run #1318 — run ID `52435451226`.
- Exact tested code/test HEAD: `636e46c547caf2b7efad9f73f895d94106b7b8d9`.
- Canonical engine C regression suite passed, including both the 120-cell compatibility matrix and the new patch-editor transaction tests.
- The full host workflow also passed its remaining host acceptance steps.
- Current PR HEAD `b27d591dd962cb9e6c82d4c483aac18669b68292` is one documentation-only commit beyond the tested code/test HEAD. GitHub compare confirms that no code/test files changed after the tested commit.

**Evidence classification:** CI-PROVEN for the bounded cable transaction helper on host. This is not yet PI32v2 target-build evidence for the new helper, not a physical FM-1 UI implementation, and not hardware acceptance.

## 14. Gate 1 remaining work

The transaction helper is complete for this slice, but Gate 1 is not complete as a whole. Remaining work:
1. Add bounded Module View and Matrix View model builders over the same canonical patch state.
2. Add Cable View row projection that distinguishes stored cables from fixed/derived paths.
3. Add a Recipe View proposal structure only after recipe tuples and native semantics are verified.
4. Integrate successful candidate edits with the existing app commit function without changing SAVE semantics or mode ownership.
5. Verify target compiler, stack usage, static RAM and firmware package headroom.
6. Keep physical control mapping and all FM-1 ergonomics hardware-pending.


## 15. Gate 1 extension — Module, Matrix and Cable projections

The bounded C view-model layer is now implemented in `m55_patch_editor.c` and declared in `m55_patch_editor.h`:

- Module projection enumerates compatible sources for a chosen destination/signal type and marks exact stored cable state.
- Matrix projection provides legal-source and enabled-connected source bitmasks for every destination/signal type.
- Cable projection lists only stored cable slots, preserving original slot indices and enabled state. Fixed/derived paths are intentionally excluded.

These are fixed-size data structures with no allocation. They read the canonical `m55_patch_t`; they do not create a second model and do not render the UI.

The test suite now verifies all three projections. The canonical engine C regression suite passed on exact code/test HEAD `7eb28c18ff28471a77dcc9cabf2641fe15031b42`.

### Exact-head CI

- **PASSED:** M55 FM-1 host validation run #1320 — run ID `52435653797`.
- Exact code/test HEAD: `7eb28c18ff28471a77dcc9cabf2641fe15031b42`.
- Canonical engine C regression suite and all other host workflow steps passed.
- Current PR HEAD `35d6c6771324881ca0abed5bc2a32a0826a640e0` is documentation-only after the tested code/test HEAD; no code/test files changed after the successful run.

**Evidence classification:** CI-PROVEN on host for the transaction helpers and the Module/Matrix/Cable data projections. Still not PI32v2 target-build/resource proof or physical FM-1 UI acceptance.

## 16. Remaining Gate 1 / Gate 2 boundary

Still not implemented:
- rendered firmware screens or view navigation;
- physical control binding/precedence;
- Recipe View proposal generation;
- native fixed/derived topology projection;
- app-level integration/commit call site.

Before app-level screen integration, run target compilation and measure stack/RAM/package headroom. The legacy cable amount compatibility issue remains open and persistence validation remains unchanged.


## 17. FM-1 target compilation — editor object included

The firmware sync/build integration is now explicit:

- `firmware/sync_engine.py` stages `m55_patch_editor.c` and `m55_patch_editor.h` into `firmware/app/dsp`.
- `firmware/app/fm1.toml` includes `dsp/m55_patch_editor.c` in the target `o2` compilation list.
- The target workflow is enabled for this feature branch.

### Target CI evidence

- **PASSED:** M55 FM-1 target package workflow run #353, run ID `52435934123`.
- The build log explicitly lists `firmware/app/build/o2/dsp_m55_patch_editor.o`; the new editor translation unit was compiled by the pinned FM-1 target toolchain.
- The package was produced successfully.
- Package SHA-256: `18c5f640099405ba39948632c0a64122d4c34a31e680f7b6a37a8242e810dae4`.
- Build resource report: image 186,992 B; RAM code 3,752 B / 32,768 B; RAM data+BSS 40,924 B / 98,304 B; pool 273,860 B / 344,064 B.

**Important boundary:** the helper is compiled as a target object, but no app code calls it yet. The linker therefore does not pull the unused helper functions into the final firmware image; the unchanged package hash/resource totals are expected. This proves target compiler compatibility for the object, not runtime integration or incremental linked-size cost. Link/resource measurement must be repeated when app.c calls the helpers.

The FM1Kit static package/recovery audit job for this run was still in progress at the time this note was written.

## 18. Updated evidence classification

- **CI-PROVEN HOST:** compatibility matrix, cable transaction API and Module/Matrix/Cable projections.
- **CI-PROVEN TARGET COMPILE:** `m55_patch_editor.c` compiles with the pinned FM-1 target toolchain.
- **TARGET PACKAGE:** package creation passed; editor functions are not yet linked/reachable from app code.
- **OPEN:** app-level integration, control precedence, recipe model, fixed/derived topology projection, historical amount compatibility, and linked resource headroom.
- **HARDWARE-PENDING:** all UI and audio/runtime acceptance.
