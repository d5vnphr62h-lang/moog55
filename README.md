# M55 Pocket — WebPlayer and FM-1 firmware

This repository contains **two independent products**:

1. **M55 WebPlayer** — a browser instrument with its own JavaScript AudioWorklet DSP, UI, patch editor, transport, browser storage and browser audio/MIDI integration.
2. **FM-1 firmware** — a separate embedded instrument implementation with its own native DSP, hardware application, storage, display, physical controls and firmware build/test targets.

Neither product is the implementation source of truth for the other. The WebPlayer is not a firmware runtime or wrapper, and firmware is not a runtime dependency of the WebPlayer. A defect or failed build in one project must not remove, hide or block the other project's functionality.

## Shared contracts

The projects may share implementation-neutral schemas, stable module/port/parameter IDs, patch records, sequencer fixtures, preset identity/aliases and import/export definitions under `shared/`.

Each project must independently implement and validate those contracts. Shared data does not imply shared DSP or UI implementation. See [Project Boundaries](docs/PROJECT_BOUNDARIES.md).

The shared contract branch currently contains 35 factory patch records (indices 1–12 and 14–36) and a separate RAM-only INIT record at the reserved index 13. This is shared-data/schema capacity only; it does not prove that the independent firmware or WebPlayer consumers have imported and validated all 35 records. The WebPlayer additionally owns eight browser-local user slots. INIT is never a persistent factory slot.

## WebPlayer

The WebPlayer is an independent browser instrument. Its own implementation includes the AudioWorklet engine, Cabinet View, Cable View, Patch Matrix, patch editor, Pattern Seq, Moog 960 mode, arpeggiator and browser MIDI support.

The current WebPlayer build provides browser audio output. Microphone and audio-file input are not implemented and must not be reported as supported.

The patch editor is not yet a fully free audio graph: fixed/normalled audio paths remain in the renderer. The approved free-patching requirement is a separate WebPlayer implementation and release gate; hidden routes must not be added to mask missing patch connections.

The standalone WebPlayer branch and its Draft PR are being validated independently. Its dedicated test entry point is `sh webplayer-test.sh` once that branch is checked out. WebPlayer test results do not prove firmware behaviour or physical FM-1 operation.

## FM-1 firmware

Firmware has its own source, DSP, target build, native tests, storage, physical UI and hardware acceptance. Firmware tests do not substitute for WebPlayer tests. WebPlayer tests do not substitute for firmware or hardware tests.

## Development and release

- Shared schemas and patch data: `shared/`
- WebPlayer implementation: `web/`, with its own tests and generated standalone bundle.
- Firmware implementation and tests: owned by the independent firmware project branch/PR.
- Keep shared, WebPlayer and firmware PRs separate.
- Do not merge, deploy, release, flash firmware or change licences without the head developer's explicit authorization.

Earlier parity documents are historical references only where they conflict with the current independent-project boundary.