# WebPlayer Patch Editor

## Product boundary

The WebPlayer is an independent browser instrument. It owns its JavaScript AudioWorklet DSP, patch model, parameter controls, transport, browser storage and editing UI. It may share declarative schemas, patch data and fixtures with the FM-1 firmware, but it does not depend on firmware code, firmware builds or firmware branches.

The Cabinet View, Cable View and Patch Matrix operate on the WebPlayer's own patch state and commit through the WebPlayer DSP path. They are not a firmware runtime and must not imply that a module or route is implemented in firmware.

## Cabinet View

1. Open **CABINET / PATCH**.
2. Select a highlighted DSP-backed output jack.
3. Select a compatible input jack. The editor checks the WebPlayer source/destination maps and signal compatibility.
4. The route is validated before it is committed to the active WebPlayer patch.
5. Use the cable list to inspect a route, adjust its amount, or remove it.
6. Use **CANCEL** to cancel an unfinished output selection.

The cabinet is a source-backed historical System 55 inventory. A physical panel without a WebPlayer DSP mapping is shown for context only; it has no active patch jacks. Software and FM-1-style modules are displayed separately from the 1974 physical inventory.

## Matrix View

Select **MATRIX VIEW** in the Cabinet View header.

- Each row is a WebPlayer DSP-backed source endpoint.
- Each column is a WebPlayer DSP-backed destination endpoint.
- A plus sign marks a compatible route that can be added.
- A filled dot marks an existing route; selecting it removes that route.
- A dash marks an incompatible route.
- Moog 960 source endpoints are available only while the WebPlayer's independent sequencer mode is set to Moog 960.

The matrix and cabinet views share the same WebPlayer patch state. A cable added or removed in either view is reflected in the other view and in the existing patch connection list.

## Current compatibility and safety boundaries

- The editor uses the WebPlayer DSP's source/destination maps and pairwise signal compatibility rules. It does not invent module ports that the WebPlayer engine cannot process.
- The current WebPlayer engine allows up to 12 patch cables. This is a WebPlayer capability; it must not be reduced to match another runtime without an explicit product decision.
- Cable amounts are bounded to the supported range.
- Duplicate connections and incompatible signal domains are rejected.
- The current renderer still contains fixed/normalled audio paths. These are legacy implementation behaviour, **not** a completed free-patching feature and not an approved substitute for explicit audio cables.
- Fully free audio patching remains a separate WebPlayer implementation and release gate. It requires explicit audio ports for the mixer, filter, VCA, effects and output path; no audible default route when no audio cables are connected; deterministic fan-in/gain/clipping/cycle rules; and migration plus render-regression tests for all 32 factory patches.
- Unmapped historical System 55 modules are informational only. Their presence in the cabinet illustration does not claim that they are emulated.
- The WebPlayer currently implements browser audio output. Microphone and audio-file input are not implemented in this build.

## Preset bank and browser storage

The shared patch data is under `shared/patches/`. The WebPlayer generator reads that shared data and applies presentation aliases from `shared/contracts/preset-aliases.json`.

- 32 persistent factory patches;
- INIT is a RAM-only working patch, not a persistent factory slot;
- eight browser-local user slots;
- Pattern Seq and Moog 960 remain separate sequencer modes.

The six owner-approved song-linked 16-step patterns must remain unchanged. Browser-local save/reload behaviour has dedicated Playwright test coverage, independent from firmware storage; the test result remains pending a completed browser workflow.

The display aliases RAINGLASS GUITAR and SOLAR BRASS are separate presentation metadata from canonical patch identity. Their payload equivalence to firmware records must be explicitly verified before claiming that they are identical patches.

## Module quick edit

Cabinet View exposes an **EDIT MODULE** shortcut only for a module that is active in the current patch and has an existing WebPlayer parameter page. Selecting it opens the normal EDIT page for that module. This reuses the established WebPlayer parameter descriptors and DSP commit path.

## Validation

WebPlayer validation is independent and must cover:

- AudioWorklet DSP and deterministic render tests;
- module and parameter controls;
- cable compatibility, graph mutation and Patch Matrix;
- Pattern Seq, Moog 960 and arpeggiator;
- factory bank, aliases and all eight browser user slots;
- browser UI at mobile and desktop viewport sizes;
- browser audio output and explicit audio-input support status;
- standalone bundle freshness and regression checks.

Firmware host or hardware tests do not substitute for WebPlayer tests.

## Related implementation

- `web/model.js`: WebPlayer patch model, parameter descriptors, endpoint maps, cable validation and DSP compilation.
- `web/m55-worklet.js`: WebPlayer AudioWorklet DSP.
- `web/cabinet-layout.js`: historical cabinet inventory and explicit WebPlayer mappings.
- `web/cabinet.js`: Cabinet View, Matrix View and cable editing interactions.
- `tests/cabinet.test.js`, `tests/shared_contract.test.js`, `tests/ui_smoke.py`: WebPlayer editor, shared-contract and browser regression coverage.
