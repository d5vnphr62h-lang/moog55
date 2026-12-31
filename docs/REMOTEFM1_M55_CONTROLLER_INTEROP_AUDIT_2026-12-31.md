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


## 8. Reconciliation of PRs #143–#147 against the WebPlayer branch (31 Dec 2026)

### Exact repository state

| PR | Current state | Finding |
|---|---|---|
| #143 | Open / Draft | Adds the isolated protocol-v2 session, panel decoder and PANEL_R reconciliation modules with focused tests. |
| #144 | Open / Draft | Adds the main-thread runtime adapter and isolated runtime tests on top of the same protocol modules. |
| #145 | Open / Draft / HOLD | Adds the production opt-in, production lifecycle, UI and standalone-bundle wiring. Its integration branch contains its own copies of the #143/#144 modules. |
| #147 | Merged into the #145 integration branch | Repairs four #145 audit findings: duplicate MIDI ownership, missing handshake timeout, UI state feedback and standalone/service-worker bundle updates. This is not a merge to `main`. |
| #195 | Open / Draft | Separate WebPlayer expansion/editor branch; does not contain the RemoteFM1 protocol/runtime modules from #143–#145. |

PR #147's merge target is `integration/remotefm1-production-optin-2026-12-26`, the production-integration line used by #145. Therefore the #145 branch should be reviewed at its post-#147 state, not against its original pre-fix snapshot. The fixes are software-tested in the PR record; they do not establish physical FM-1 acceptance.

### What is already implemented

- Protocol v2 SysEx framing and 7-in-8 packing, HELLO/HELLO_R, SESSION/ACK, PANEL_REQ/PANEL_R and host-id ownership handling.
- RemoteFM1 panel decoding for 27 keys, 14 buttons, seven relative encoders and 14-bit MASTER.
- PANEL_R reconciliation and a main-thread adapter that normalizes events into the existing M55 UI event vocabulary.
- Explicit SysEx opt-in, input/output selection, restoration of the ordinary FM1LINK handler, release of held notes, session-loss handling and a 3-second handshake timeout.
- Isolated Node tests and a Chromium production-opt-in test on the recorded PR #145/#147 heads.

### Integration defects / limits to carry forward

1. **No single integrated branch yet.** The #143/#144/#145 work is not present in #195's WebPlayer base. The production branch contains duplicated copies of the protocol/runtime files; future integration must choose one canonical copy and avoid cherry-picking the same modules twice.
2. **Do not infer stock V16 support.** The panel map and SysEx session belong to RemoteFM1 custom firmware. Stock V16 remains a separate ordinary-MIDI/MIDI-learn profile. Owner hardware observations recorded in #145 confirm that the tested unit remained on stock V16; no RemoteFM1 flash was performed.
3. **Protocol version 2 is additive.** The reviewed implementation parses the 67-byte HELLO_R and 25/29-byte PANEL_R layouts and the early v2 session/panel fields. The upstream protocol document also defines later additive capabilities (including TOUCH/velocity/pressure, MIDI_IN, BLE audio and newer network capabilities). The current adapter does not implement the complete later protocol surface; capability-gate any use and do not claim feature parity.
4. **No display feedback implementation is proven here.** The session adapter has command constants for LEDS/TILES but no complete screen-tile encoder, pacing, FRAME_ACK/recovery or display UI integration. The 240×240 RemoteFM1 screen is not yet a working M55 mirror.
5. **No audio transport is implied by MIDI.** RemoteFM1's AUv3 effect/audio-input path is a separate host/audio feature. The panel MIDI adapter does not provide an M55 `.rfm1` core, an `ain1` implementation, or an audio-input route.
6. **Production code is not yet reconciled with current M55 firmware architecture.** PR #145 changes `fm1link.js`, `ui.js`, `sw.js`, `index.html` and the generated standalone bundle. Port the minimal source changes onto the current Moog integration base only after checking current event-router/transport ownership; do not copy the generated `dist` artifact as the source of truth.

### Integration decision

Retain #143/#144 as isolated protocol/runtime references and #145+#147 as the production opt-in candidate. Do not start a parallel implementation. The next code task is a branch-level reconciliation against the current Moog firmware integration branch and the #195 WebPlayer branch, followed by one canonical adapter integration with explicit profile gating. The stock V16 route must remain functional when RemoteFM1 SysEx opt-in is off.

No firmware source, factory patch, sequencer pattern, license, release or physical device state is changed by this audit.


## 9. Native firmware controller profile — separate from RemoteFM1

A review of the current Moog firmware integration branch `claude/m55-integration-2026-12-31` and its `docs/FM1_EVENT_ROUTING.md` / `docs/FM1_VS_M55_MAPPING.md` establishes a second, project-specific controller profile:

- Native M55 firmware panel output uses channel 15 momentary Note On/Off for 14 buttons, channel 15 relative CC16–22 for seven encoders, and 14-bit CC7/39 for MASTER.
- Native M55 musical keys remain ordinary channel-1 Note On/Off. RemoteFM1 uses channel 16 for its 27 musical keys. Therefore the native M55 panel-output subset is **not the full RemoteFM1 panel protocol**.
- Native M55 control input accepts musical notes on channels 1–14 and uses channel 16 absolute CC40–54 for parameter control; channel 15 is reserved/ignored on input as an echo guard. This is not a RemoteFM1 control-input implementation.
- The current native firmware event-routing design explicitly separates source ownership, routing, echo prevention and RESYNC authority. It does not claim that a complete central cross-platform router or RemoteFM1 SysEx/TILES implementation exists.

**Integration consequence:** preserve three distinct profiles in the Moog implementation: (1) stock V16 generic MIDI/MIDI-learn, (2) RemoteFM1 custom-firmware panel protocol, and (3) native M55 firmware panel MIDI subset. Similar CC/button shapes do not make these profiles interchangeable. The native firmware's channel-1 keys must not be silently remapped to channel 16, and RemoteFM1 SysEx must not be enabled merely because the M55 firmware emits a subset of RemoteFM1-shaped MIDI events.

The firmware-branch mapping document currently contains older bank-count statements than the latest #168 integration record (32 factory patches and eight user slots). Treat that mapping document as a controller-profile source only until its bank section is refreshed against the exact current integration commit; do not use its old bank counts as current release facts.

This finding is based on source/document review of the named branch. It is not physical USB/BLE interoperability evidence.
