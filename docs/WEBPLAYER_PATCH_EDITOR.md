# WebPlayer Patch Editor

## Purpose

The FM-1 firmware is the primary product and source of truth. The WebPlayer editor is a browser-based validation/emulation surface for the same patch and DSP contracts. Both editing views operate on the canonical patch object and commit through the existing application path; they must not introduce a separate patch-bank definition or imply unsupported firmware behavior.

## Cabinet View

1. Open **CABINET / PATCH**.
2. Select a highlighted DSP-backed output jack.
3. Select a compatible input jack. The editor checks the source and destination signal domains before creating a cable.
4. The new route is validated against the patch contract before it is committed to the active patch.
5. Use the cable list to inspect a route, adjust its amount in 5% increments, or remove it.
6. Use **ANNULEREN** to cancel an unfinished output selection.

The cabinet is a source-backed historical System 55 inventory. A physical panel with no engine mapping is shown for context only; it has no active patch jacks. Software and FM-1-style modules are displayed separately from the 1974 physical inventory.

## Matrix View

Select **MATRIX VIEW** in the Cabinet View header.

- Each row is a DSP-backed source endpoint.
- Each column is a DSP-backed destination endpoint.
- A plus sign marks a compatible route that can be added.
- A filled dot marks an existing route; selecting it removes that route.
- A dash marks an incompatible route. It cannot be selected.
- Moog 960 source endpoints are available only while the WebPlayer's independent sequencer mode is set to Moog 960.

The matrix and cabinet views share the same patch state. A cable added or removed in either view is reflected in the other view and in the existing patch connection list.

## Compatibility and safety boundaries

- The editor uses the WebPlayer DSP's source/destination maps and signal compatibility rules. It does not invent module ports that the engine cannot process.
- The current maximum patch-cable count remains the engine limit.
- Cable amounts are bounded to the supported range.
- Duplicate connections and incompatible signal domains are rejected.
- Existing implicit/default signal paths are retained in this increment. A fully free audio-routing model requires a separate compatibility and patch-migration design; this editor does not silently remove current default routes.
- Unmapped physical System 55 modules are informational only. Their presence in the cabinet illustration does not claim that they are emulated.
- The editor has host-level regression coverage. Manual touch, layout and audio testing on iPhone and Android remains a separate validation task.

## Related implementation

- `web/model.js`: canonical patch parameter model, endpoint maps, cable validation and DSP compilation.
- `web/cabinet-layout.js`: source-backed historical cabinet inventory and explicit engine mappings.
- `web/cabinet.js`: Cabinet View, Matrix View and cable editing interactions.
- `tests/cabinet.test.js`: editor, cabinet inventory and matrix regression checks.


## Expanded preset bank

The canonical bank contains 32 persistent factory patches. INIT is RAM-only and is not a persistent bank entry; eight browser-local user slots are storage/UI state and are not firmware factory patches. Factory indices and patch payloads are read from `patches/*.json` by `tools/build_patches.js`. The WebPlayer may display the owner-approved long aliases `RAINGLASS GUITAR` and `SOLAR BRASS`, while the engine-facing canonical names remain `RAINGLASS GTR` and `CHARIOTS FIRE`. These are display aliases only; they do not represent a second set of patch records. Existing local user slots 1–4 retain their storage keys; saved preset selection and the Moog 960 override index are migrated from the previous 14-factory-patch layout.


## Module quick edit

Cabinet View exposes an **EDIT MODULE** shortcut only for a module that is active in the current patch and has an existing parameter page. Selecting it closes the cabinet overlay and opens the normal EDIT page for that module. This reuses the established parameter descriptors and DSP commit path rather than introducing a second parameter-editing implementation.


## Display aliases and firmware contract

The long labels `RAINGLASS GUITAR` (16 characters) and `SOLAR BRASS` are WebPlayer presentation aliases. The engine-facing names remain `RAINGLASS GTR` and `CHARIOTS FIRE`, respectively. Keep the aliases in the presentation layer only; do not mark the underlying factory patches as WebPlayer-only or create duplicate patch JSON records. Any future firmware label change requires an explicit owner decision and target-display validation.
