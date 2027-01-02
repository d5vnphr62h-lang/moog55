# M55 Firmware Patch Matrix — Design Proposal
Date: 2027-01-02
Status: Design proposal for owner review — no Patch Matrix implementation in this change
Parent integration head: `fd40fbbf4f0e3ff04f8fb766022efbeff8977f02`
Owner requirement: Issue #168 comment `8291576353`
Roadmap sequence: Issue #168 comment `8294791745`, item 6 (Patch Matrix in small, gated phases)

## 1. Purpose and non-goals

Promote the Patch Matrix into the physical M55/FM-1 firmware as the primary DIY cable-patching workspace.

The product contract is:
- HOME is the active patch overview.
- EDIT from HOME enters the Patch Matrix.
- HOME exits the Matrix and immediately displays the same edited patch state.
- HOME, Matrix, save/reload and the native production renderer use one authoritative patch model.
- A displayed cable must never imply an audio route that the production C renderer does not execute.

This document is a control/UI design proposal only. It does not add cable editing, change DSP, alter patch values, or authorise a flash. The first implementation PR must not be started until the owner approves the exact physical-control mapping below.

Non-goals for this first Matrix slice:
- unrestricted System 55 routing;
- new signal types or DSP destinations;
- replacing the current C renderer with a graph interpreter;
- changing fixed/normalled routes into stored patch cables;
- importing WebPlayer/browser runtime code into firmware.

## 2. Current firmware baseline

Inspected at integration head `ee88c5c93bd73a1d379d3955d48fb388c1e27cbd` (the documentation update in this branch does not change firmware source).

- `firmware/app/app.c` currently maps EDIT from HOME to a selected module detail page. HOME returns to the patch overview.
- PAGE_CABLES is a read-only cable list. It displays the stored cable tuples and amount/ON state; SELECT moves the row cursor. K1–K4 are deliberately ignored on that page.
- HOME draws the module overview and stored enabled cables from `ui_patch`.
- `engine-c/m55_patch_editor.h/.c` already exposes fixed-size, allocation-free projections and candidate-patch operations:
  - `build_matrix_view`: legal and connected source masks by signal type and destination;
  - `build_cable_view`: stored cable rows;
  - `validate_cable`, `add_cable`, `update_cable`, `remove_cable`.
- The helpers validate against `m55_cable_compatible`, reject duplicate/full/invalid operations, and leave the caller patch unchanged on failure.
- `engine-c/m55_dsp.h` currently defines 11 source IDs, 14 destination IDs, 4 signal types and `M55_MAX_CABLES = 12`. Amount is bounded to [-1.0, +1.0].
- The helpers are not proof that every legal tuple is fully executed by the production renderer. The route-family audit below is a mandatory gate.

### Important data-flow constraint

The UI owns `ui_patch` on the main loop. A proposed edit must be applied to a local candidate copy, validated, and committed through the existing `commit_ui_patch()` path. Do not mutate the audio thread's `engine.current_patch` directly. The renderer must consume the same committed patch model shown by HOME and saved by SAVE.

## 3. Proposed screen states

1. **HOME overview** — unchanged role; active patch name/number, module state, stored supported routes, status and current controls remain visible.
2. **MATRIX / BROWSE** — list or compact grid of stored cable rows plus a `NEW` row. Highlight one row; show source, destination, signal, amount and enabled state. Unsupported/invalid stored tuples must be flagged, not drawn as valid connections.
3. **MATRIX / DRAFT** — display proposed operation and complete before/after tuple. No audio or persistent state changes before confirmation.
4. **MATRIX / CONFIRM** — explicit confirmation of ADD, REROUTE, ENABLE/DISABLE or REMOVE. A rejected operation shows a specific reason (incompatible, duplicate, full, invalid amount, missing row).
5. **HOME / MODIFIED** — after HOME, display the newly committed working patch immediately and retain the modified marker until SAVE or preset reset.

No modal may trap the user: HOME always returns to HOME, and an abandoned draft is discarded without changing `ui_patch`.

## 4. Proposed FM-1 physical control mapping — OWNER APPROVAL REQUIRED

This is the recommended mapping for review, not an implemented contract.

| Control | Matrix action |
|---|---|
| EDIT (from HOME) | Enter Matrix. From Matrix, no destructive action; HOME is the explicit exit. |
| HOME | Exit Matrix to the live HOME overview; keep committed unsaved edits in RAM. |
| ALGO encoder | Cycle operation: ADD, CHANGE SOURCE, CHANGE DESTINATION, SET ON, SET OFF, REMOVE. |
| SELECT encoder | Select a stored cable row; a dedicated NEW row is selected for ADD. |
| K1 | Select/cycle the source jack from the legal candidates for the selected destination and signal. |
| K2 | Select/cycle the destination jack from the legal candidates for the selected source and signal. |
| K3 | Adjust amount, bounded to [-1.00, +1.00], with deterministic detents and endpoint no-op. |
| K4 | Cycle only signal types compatible with the current source/destination pair. If only one type is legal, show it and do not imply another choice exists. |
| SEL button | First press opens a confirmation preview; second press commits the validated operation. No immediate delete or reroute on a single accidental press. |
| SAVE button | Use the existing save flow to persist the complete working patch to a user slot. |

Operation semantics:
- ADD is available only on NEW. Both endpoints, signal and amount must validate before commit.
- CHANGE SOURCE and CHANGE DESTINATION operate on the selected row; the unedited endpoint and other fields are preserved.
- SET ON / SET OFF alter only the enabled flag.
- REMOVE requires the two-step confirmation.
- Duplicate tuples, incompatible combinations, invalid amounts and capacity overflow are refused with visible status.
- K1/K2 candidate lists must be derived from the compatibility contract, not hard-coded guesses. K4 must not permit an invalid signal tuple.
- The display must identify the active field and pending value so no encoder action is ambiguous.

### Owner decision requested

Approve this mapping as written, or request changes to any control assignment before implementation. In particular, confirm:
1. ALGO operation selector and SELECT cable-row selector;
2. K1 source / K2 destination / K3 amount / K4 signal;
3. two-press SEL confirmation;
4. SAVE persistence and HOME exit semantics.

## 5. Display and navigation constraints

- Target panel is 240×240; keep all text legible at the native scale.
- Show a maximum of 12 stored cable rows plus NEW. Scroll deterministically; never silently wrap the selected row.
- Always show the selected row number, operation, endpoint IDs/names, signal type, amount and ON/OFF state.
- Use the existing canonical source/destination names, with stable enum IDs in code. Text labels are presentation only.
- Show legal/connected state distinctly. Do not display fixed/normalled routes as user-created cables.
- Keep the existing HOME module overview and K1–K4 parameter feedback usable. Moving EDIT to Matrix must not silently remove module-parameter editing; any revised access path for module detail pages must be specified and regression-tested in the implementation PR.

## 6. PatchGraph and renderer safety gate

The Patch Matrix is not a free-patching promise. Only routes proven to execute in the native production renderer may be offered as valid/active routes.

Before enabling each route family:
1. Enumerate legal tuples from `m55_cable_compatible()`.
2. Trace the production C render path for the exact source, destination and signal type.
3. Add a deterministic render test proving that the route affects the intended destination and does not affect unrelated destinations.
4. Add negative tests proving incompatible tuples are rejected and do not mutate the patch.
5. Confirm HOME's visual route and Matrix's connected state derive from the same authoritative tuple.
6. If a legal tuple is not yet executed by the renderer, mark it unsupported in the UI and keep it out of the add/reroute candidate list until DSP support and tests exist.

Do not infer production coverage from the editor helper's legal-source mask alone. Do not silently normalise unsupported routes into a different audio path.

## 7. Preliminary source-level route audit

Inspected `engine-c/m55_dsp.c` and the current C regression suites. This is a source audit, not a claim of exhaustive acoustic validation.

### Production render paths found

- `M55_DST_LFO_RATE` is handled in a dedicated global LFO-rate modulation path before the per-voice route loop. The path iterates enabled compatible cables and applies a bounded source × amount contribution to LFO frequency.
- Other ordinary destinations are handled in the per-voice route loop:
  - VCO 1V/oct destinations → per-voice pitch CV accumulators;
  - VCO linear-FM destinations → per-voice FM accumulators;
  - VCO PWM destinations → per-voice pulse-width modulation;
  - VCF cutoff → per-voice filter cutoff modulation;
  - VCA gain → per-voice gain modulation.
- VCO2/VCO3 sync destinations are handled by a separate trigger/sync branch. The current compatibility rules allow VCO1 → VCO2 sync, and VCO1/VCO2 → VCO3 sync.

### Semantic issue to resolve before UI exposure

For ordinary destinations, the generic renderer computes `source * amount` and applies it to the destination. It does not branch on `M55_SIG_AUDIO`, `M55_SIG_CV`, `M55_SIG_GATE` or `M55_SIG_TRIGGER` in that generic destination switch. The dedicated LFO-rate path likewise applies a scalar modulation contribution for its compatible signal types. Trigger-to-sync has explicit edge/sync semantics; the other gate/trigger-compatible destinations currently share the generic modulation path.

This may be the intended simplified signal model, but the Matrix must not label gate/trigger routes as edge-triggered behavior unless the renderer actually implements that behavior. The user-facing signal names and semantics need to be explicit and tested.

### Existing test coverage found

- `engine-c/test_m55_patch_editor.c` tests legal masks, connected masks, cable-view projection, typed duplicate distinction, invalid cable rejection, amount bounds, enable/disable, removal and capacity/full behavior.
- `engine-c/test_m55_dsp_regression.c` includes representative render checks for EG1 CV → VCF cutoff, VCO1 audio → VCO3 linear FM, VCO1 trigger → VCO2 sync, and cable removal restoring baseline output. It also checks some compatibility cases and LFO-rate modulation.
- These tests are valuable but do not constitute an exhaustive production-renderer test for every legal source × destination × signal tuple. Several allowed endpoints and signal-type combinations are only compatibility-checked, not individually rendered and measured.

### Required next audit before enabling add/reroute options

Create a generated route inventory from the canonical `m55_cable_compatible()` function. For each legal tuple, classify it as:
1. production path identified and covered by an effect-level regression;
2. production path identified but missing an effect-level regression;
3. semantic ambiguity (especially GATE/TRIGGER on non-sync destinations);
4. unsupported or not actually rendered.

Only category 1 routes may be enabled in the first editing UI. Category 2 requires deterministic effect tests. Category 3 requires a documented owner-approved semantic decision and tests. Category 4 must be hidden/rejected until the production DSP is extended. Do not equate editor-helper acceptance with audible route support.

## 8. Transaction and persistence rules

- Every operation starts from a full local `m55_patch_t candidate = ui_patch` copy.
- Validate the candidate before commit. On any failure, the original `ui_patch`, audio queue and saved user record remain byte-identical.
- Commit through `commit_ui_patch()`; use the existing bounded patch queue and main-loop/audio-thread ownership rules.
- Update HOME only from the committed working patch.
- SAVE writes the complete patch using the existing user-slot storage path. Reload must restore all supported cable tuples and amounts exactly.
- Factory presets remain protected; editing a factory preset does not overwrite the factory bank. The existing user-slot save flow remains authoritative.
- No heap allocation; preserve C11/target memory budget and the fixed-size design.

## 9. Phased implementation and acceptance

| Phase | Scope | Required evidence before next phase |
|---|---|---|
| 0 — design approval | Owner approves screen states and control map above | Written owner approval in Issue #168 / PR |
| 1 — read-only Matrix navigation | EDIT enters Matrix; browse cable rows/NEW; ALGO/SELECT navigation; HOME exit | Host app tests for entry/exit, bounds, row selection, no patch mutation; simulator screenshot |
| 2 — add/remove | Candidate transaction, compatibility validation, duplicate/full handling, confirmation | Positive/negative editor tests, app tests, route-family renderer tests for each enabled tuple |
| 3 — reroute and amount | Change source/destination; bounded amount adjustment; ON/OFF | Atomic-failure tests, deterministic amount endpoint tests, renderer tests |
| 4 — persistence | SAVE, reload, exact cable tuple and amount round-trip | User-slot persistence tests, corrupt/short-record safety, exact equality after reload |
| 5 — physical acceptance | FM-1 control feel, display legibility, no stuck input, audio route confirmation | Owner hardware test; CI alone is insufficient |

Each phase should be a separate small PR or clearly isolated commit series. Exact-head host tests must pass before starting the next phase. Target/package gates are required before any firmware package is offered for hardware testing.

## 10. Existing regressions to preserve

- HOME overview and boot-to-HOME.
- SELECT cursor and ALGORITHM group navigation.
- K1–K4 HOME parameter edits and module-page parameter edits.
- SEL module OFF/ON snapshot/restore behaviour outside Matrix.
- SAVE overwrite prompt, user-slot selection and reload.
- Existing factory bank order and names (32 factory patches, RAM-only INIT, 8 user slots).
- Six owner-approved song sequencer patterns, 960 and ARP behaviour.
- Playback snapshot isolation across preset changes.
- USB/BLE/MIDI and panic/ownership tests.

## 11. Explicitly open items

- Owner approval of the proposed physical-control mapping.
- Per-route production renderer coverage audit; legal compatibility is not sufficient.
- Whether all currently legal signal/destination combinations can be implemented without DSP architecture changes.
- Physical FM-1 usability and timing acceptance.
- Any additional cable metadata or persistence versioning required by future route types.

No firmware code, patch data, DSP semantics, release branch, licence or physical device was changed by this design proposal.
