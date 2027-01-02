# M55 Patch Matrix — Phase 1 implementation

Date: 2027-01-02  
Status: Draft implementation; host and target validation pending  
Base: `claude/m55-integration-2026-12-31`  
Owner-approved control map: Issue #168, comment `8295579887`; design PR #216

## Scope

Phase 1 adds a read-only Patch Matrix workspace to the native FM-1 firmware. It is intentionally limited to navigation and inspection. It does not create, reroute, enable, disable, or remove cables, and it does not change DSP route semantics or patch persistence.

The Matrix is rendered from the current main-loop-owned `ui_patch` via the existing fixed-size cable-view projection. The list shows stored cable rows, source, destination, signal type, amount and enabled state, plus a selectable `NEW` row. It does not list fixed/normalled routes as stored cables.

## Navigation contract

- EDIT from HOME enters PATCH MATRIX and remembers the selected HOME module detail page.
- SELECT moves across stored cable rows and the NEW row; movement is clamped, never wrapped.
- ALGO cycles the six approved operation labels (ADD, CHANGE SOURCE, CHANGE DEST, SET ON, SET OFF, REMOVE). In Phase 1 this is a display/navigation selector only; it performs no patch operation.
- K1–K4 input is consumed on the Matrix page and cannot change patch parameters or cable data.
- EDIT from Matrix opens the remembered module detail page.
- EDIT from module detail returns to Matrix.
- HOME always exits to HOME. Existing SAVE behavior is unchanged.
- Module detail K1–K4 editing remains active.

## Implementation notes

- The Matrix reuses `PAGE_CABLES` as the firmware page enum to avoid unnecessary page-ID churn; its user-facing title is PATCH MATRIX.
- `matrix_return_page` preserves the module detail target across Matrix entry/exit.
- `matrix_operation` and `cable_cursor` are UI-only state. No cable editor mutation helper is called.
- Host expectations expose Matrix cursor, row count, NEW-row state, operation, return page and patch-modified state.
- The display is 240×240; the visible list scrolls through at most six rows at a time.
- The existing audio-thread ownership model and `commit_ui_patch()` path are untouched.

## Tests added

The FM-1 host-simulator acceptance script `firmware/app/tests/basic.txt` now checks:
- HOME → Matrix transition and Matrix page identity;
- initial row and operation state;
- ALGO operation cycling;
- SELECT clamping at the NEW row;
- K1–K4 no-op behavior and unchanged patch-modified state;
- empty and populated Matrix display, including a factory preset with one stored cable and its NEW row;
- Matrix → module detail → Matrix navigation;
- continued module-page parameter editing;
- Matrix exit through HOME;
- existing preset-specific module navigation remains covered.

## Validation still required

Run the exact branch-head workflows:
1. FM-1 host simulator, including `firmware/app/tests/basic.txt` and screenshot generation.
2. C/JavaScript and engine host regression suites.
3. Persistence and playback-isolation tests.
4. Target firmware build and release gate.
5. FM1Kit compatibility gate.

Inspect generated simulator screenshots at native 240×240 scale. Confirm the NEW row, six-row scrolling, text legibility and footer do not overlap.

No FWSC package is offered until these gates pass. No firmware has been flashed and no physical FM-1 acceptance is claimed.

## Explicitly deferred

- Cable ADD/REMOVE and two-press confirmation (Phase 2).
- Reroute, amount, and ON/OFF editing (Phase 3).
- Cable persistence round-trip changes (Phase 4).
- Physical control/display/audio acceptance (Phase 5).
- Enabling any legal tuple that lacks production-renderer effect-level regression evidence.
