# M55 RemoteFM1 / FM-1 Controller Interoperability — Project Audit

**Date:** 2026-12-31  
**Status:** Documentation-only integration record. No firmware source changes, merge, release or flash.

## Purpose

Record the existing Moog-specific FM-1 controller and RemoteFM1 work in one project-owned document, with a clear separation between WebPlayer implementation, firmware/core integration, native iOS hosting and physical hardware evidence.

The cross-project principles and evidence rules are maintained in [FM1 InterSpecs — Moog Remote Controller and Audio Unit Interoperability Audit](https://github.com/d5vnphr62h-lang/fm1-interop-specs/blob/audit/moog-remote-controller-auv3-2026-12-31/docs/moog-fm1-remote-controller-auv3-interoperability-audit-2026-12-31.md).

## 1. Existing Moog work to preserve

| Existing work | Scope | Treatment |
|---|---|---|
| PR #74 | Universal FM-1 control architecture and RemoteFM1/AUv3 feasibility | Reuse as architecture reference; re-check current source before implementation |
| PR #75 | Protocol/channel corrections | Preserve the corrections; verify they remain in the active integration lineage |
| PR #143 | Selective RemoteFM1 protocol port | Reuse only the required protocol layer; do not import unrelated code blindly |
| PR #144 | Runtime adapter | Reconcile against current event-router and transport ownership |
| PR #145 | Production opt-in integration | Draft/HOLD; do not assume production integration is complete |
| PR #195 | WebPlayer expansion/editor | Separate WebPlayer workstream; Draft; no firmware source change |

The current WebPlayer PR #195 explicitly keeps its patch/editor work separate from firmware source. Its 32-patch/8-user-slot plan and six approved sequencer patterns must not be changed by this interoperability audit.

## 2. Architecture boundary

The intended controller path is:

`FM!-!1 controls ightarrow USB/BLE MIDI ightarrow transport adapter
ightarrow RemoteFM1 panel decoder ightarrow M55 control router
ightarrow M55 engine ightarrow audio output
`

The WebPlayer may implement a parallel browser adapter, but it must not create a second owner for the same MIDI ports or silently broadcast to multiple outputs.

Keep these profiles explicit:
- stock FM-1 MIDI;
- RemoteFM1 panel protocol (requires compatible RemoteFM1 firmware);
- any future M55-specific mapping profile.

Raw MIDI discovery is not semantic identification. A port name or device presence does not prove which firmware/profile is installed.

## 3. Audio Unit implications

The external [RemoteFM1IOS](https://github.com/Quixotic7/RemoteFM1IOS) source tree declares:
- an AUv3 instrument component (`aumu`);
- a second AUv3 music-effect component (`aumf`) named “RemoteFM1 (audio in)”.

Its `RFMAudioUnit.swift` defines a stereo input bus for the effect variant. `AudioInTests.swift` tests the effect input-bus shape and the engine audio-input path.

This provides a possible future host route for an M55 firmware that genuinely implements the required audio-input capability. It does **not** prove that M55 currently implements `ain1`, that an M55 `.rfm1` package exists, or that GarageBand has been accepted.

Do not classify the M55 synthesizer as an AUv3 effect solely because RemoteFM1 exposes an effect component. The instrument and effect roles must be evaluated separately.

## 4. Required M55 integration work

1. Reconcile PR #143, #144 and #145 against the current Moog integration base; record exact branch ancestry and duplicate/overlapping adapter code.
2. Verify the existing WebPlayer FM1LINK adapter remains isolated from RemoteFM1 protocol decoding and the live audio path.
3. Establish one transport/port owner, with explicit input and output selection and no silent USB/BLE failover.
4. Verify Note On/Off ownership, disconnect cleanup, resynchronization and encoder/button semantics.
5. Determine whether M55 needs a native `.rfm1` core and the minimal FM1VST/fm1-base glue required. Do not assume a WebPlayer build is a firmware core.
6. Build a minimal M55 core package only after the source/ABI/licence review. This document does not authorize licence changes.
7. Measure core performance and audio stability before claiming realtime suitability.
8. Treat AUv3 instrument, AUv3 effect and GarageBand acceptance as separate tests.

## 5. Acceptance evidence

| Gate | Required evidence | Current status |
|---|---|---|
| WebPlayer adapter | Exact PR branch/commit, tests and port-owner audit | Existing work; exact current-head reconciliation required |
| RemoteFM1 decoder | Protocol fixtures and decoder tests on current integration base | Existing PR work; not assumed integrated |
| Physical controller | Identified FM-1 firmware, USB and BLE traces | Not hardware-accepted |
| M55 core package | Valid package, manifest/capability inspection and SHA-256 | Not established by this audit |
| Realtime audio | Sustained render, CPU and underrun/XRUN measurements | Open |
| AUv3 instrument | Physical iOS host discovery, MIDI and audio test | Open |
| AUv3 effect | Real host-routed audio input through an `ain1`-capable core | Open |
| GarageBand | Named iOS/GarageBand versions, routing, latency and recovery record | Open |

CI results must be tied to the exact commit. A successful host build is not physical controller or GarageBand acceptance.

## 6. Non-regression constraints

- Preserve the existing 14 factory-patch identities and the approved 32-patch bank work.
- Preserve the six approved sequencer patterns.
- Preserve the current eight-user-slot WebPlayer direction in PR #195.
- Do not silently change stock MIDI semantics or invent unverified FM-1 V16 mappings.
- Do not merge to main, flash firmware, deploy, publish a release or change a licence without separate owner approval.
- Do not claim physical validation without a recorded physical test.

## 7. Current conclusion

The Moog repository already contains meaningful controller and RemoteFM1 groundwork. The right next step is reconciliation and targeted validation, not a fresh controller implementation.

The external RemoteFM1 AUv3 effect is a promising reuse route, but it is not yet an M55 feature. M55-specific core glue, capabilities, performance and host acceptance remain to be established.
