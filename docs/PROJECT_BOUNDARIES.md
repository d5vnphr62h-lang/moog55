# M55 repository project boundaries

**Status:** owner-directed architecture contract, draft for review  
**Date:** 2026-12-31

## 1. Two independent products

This repository contains two separate projects:

1. **M55 WebPlayer** — an independent browser instrument with its own JavaScript AudioWorklet DSP, UI, patch editor, transport, browser storage, browser audio and MIDI integration.
2. **FM-1 firmware** — an independent embedded instrument implementation with its own native DSP, hardware application, storage, display, physical controls and firmware build/test targets.

Neither project is the implementation source of truth for the other. The WebPlayer is not a firmware runtime or firmware wrapper. Firmware is not a runtime dependency of the WebPlayer.

## 2. Allowed shared material

The projects may share declarative, implementation-neutral material:

- versioned patch schemas and patch records;
- stable module IDs, port IDs and parameter IDs;
- parameter type/range/enum specifications;
- sequencer pattern schemas and approved fixtures;
- preset identity, names, aliases and provenance;
- import/export schemas and migration fixtures.

The shared layer must not import either runtime, call either DSP implementation, or require either product's build system.

Each project owns its own:
- runtime and DSP;
- validation and conversion code;
- user/browser/device storage;
- UI and control handling;
- build artifacts;
- unit, integration, performance and release tests.

## 3. No cross-project implementation dependencies

Forbidden dependencies include:

- WebPlayer importing firmware C, firmware binaries or firmware-generated runtime code;
- firmware importing WebPlayer JavaScript or using WebPlayer model validation as its firmware validator;
- WebPlayer branch based on a firmware feature branch;
- WebPlayer CI requiring firmware build/test success;
- firmware CI requiring WebPlayer build/test success;
- treating a pass in one project as proof that the other project works.

A shared contract workflow may validate shared JSON and fixtures. Optional cross-runtime conformance tests may compare the two implementations, but must report each product independently and must not hide or remove features when the other product fails.

## 4. Capability differences are explicit

A shared schema defines portable data, not a lowest-common-denominator feature set.

Each runtime may support additional features and runtime-specific capacities. For example, the current WebPlayer engine allows 12 patch cables. That capability must not be reduced simply because another runtime has a lower limit. Importers must report unsupported data and apply an explicit compatibility policy; they must not silently discard or normalize it.

The current WebPlayer build provides browser audio output but does not implement microphone or audio-file input. This must remain documented as a WebPlayer gap until implemented and tested.

## 5. Patch and sequencer identity

- 32 factory patches are persistent factory data.
- INIT is a RAM-only working patch, not a persistent factory slot.
- Eight browser user slots belong to WebPlayer browser storage and must be independently tested.
- Pattern Seq and Moog 960 are separate sequencer models.
- Display aliases do not change canonical patch identity. Different sound payloads must be represented as explicit variants, not falsely described as aliases.
- The six approved song-linked 16-step patterns must be preserved exactly.

## 6. WebPlayer-specific acceptance

WebPlayer release evidence must include:
- AudioWorklet/DSP tests and deterministic rendering;
- module/parameter control tests;
- typed cable compatibility and graph mutation tests;
- Cabinet, Cable and Matrix tests;
- Pattern Seq, Moog 960 and arpeggiator tests;
- factory bank, INIT, aliases, import/export and all eight user-slot save/reload tests;
- browser UI/layout tests in Chromium at mobile and desktop sizes;
- browser audio output tests and explicit input-support status;
- standalone bundle freshness and regression checks.

Firmware host or hardware tests do not substitute for any of these.

The approved fully-free-audio-patching requirement remains separate and unmet until the WebPlayer has explicit audio graph ports and no hidden/normalled default audio paths, with dedicated acceptance tests.

## 7. Firmware-specific acceptance

Firmware owns its native C tests, FM-1 target build, memory/performance checks, physical display/encoder tests, audio/XRUN tests, USB/BLE tests and hardware acceptance. WebPlayer tests do not substitute for any of these.

## 8. Transitional source layout

The source layout is being separated in stages to avoid breaking the existing standalone player and its build paths. In the first independent WebPlayer branch, the browser runtime remains under the existing root `web/` path, its WebPlayer-specific tests remain under root `tests/`, and its build tools remain under root `tools/`. These paths are owned by the WebPlayer project and are built/tested by the WebPlayer-only target; their current location does not create a firmware dependency.

A later, separately tested refactor may move those files into `webplayer/src/`, `webplayer/tests/`, `webplayer/tools/` and `webplayer/dist/`. Do not perform that broad path migration until the independent WebPlayer test target passes on the current layout.

## 9. Branch and PR model

Use independent branches from a neutral shared-contract baseline:

- `shared/m55-contracts-v1-*` — schemas, IDs, patch records and fixtures only;
- `webplayer/standalone-*` — browser runtime, UI, storage, editor, WebPlayer tests and build;
- `firmware/standalone-*` — embedded firmware/native runtime and firmware tests.

Keep product PRs separate and Draft until their own gates pass. No merge, deployment, release, firmware flash or license change is implied by this contract.

## 10. Supersession

This document supersedes earlier firmware-first parity notes wherever they imply that WebPlayer implementation, WebPlayer release or WebPlayer validation must depend on firmware implementation or firmware branch status. Historical parity notes remain useful only as optional compatibility references.
