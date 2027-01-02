# M55 MIDI-controller and DAW integration audit

**Date:** 2027-01-02  
**Repository owner:** Moog Modeler 55  
**Status:** Architecture/source audit; no production code changed.  
**Control Room handoff:** This document and its commit are the durable M55-side record. Bring subsequent physical-device and host acceptance evidence back to the Moog Control Room.

## 1. Executive result

The M55 currently has three distinct capability layers. They must not be collapsed into one claimed end-to-end system:

1. **Firmware MIDI I/O and ownership:** source-aware internal note ownership exists for USB, BLE, TRS and local/sequencer/ARP sources. Firmware sends key and panel messages to USB and BLE. BLE peripheral enable/pairing UI exists on Draft PR #223. This is source-level and host-test evidence, not proof of simultaneous physical USB/BLE operation.
2. **WebPlayer controller integration:** a dedicated M55 firmware profile exists in Draft PR #213 and is included in the integrated WebPlayer candidate PR #215. It is a Web MIDI/browser adapter and visual control surface, not an AUv3 instrument. Exact-head browser CI is green; physical FM-1 USB/BLE acceptance is still open.
3. **iOS CoreMIDI / DAW:** no M55 native iOS CoreMIDI host or M55 AUv3 instrument is implemented. FM1UNE PR #77 supplies a useful reference architecture and test contract, but it is a separate project and does not provide an M55 instrument or GarageBand integration. M55 PR #197 is documentation/architecture research only.

**End-to-end chain status:** the complete chain `FM-1 → MIDI transport → iOS/DAW host → M55 instrument → audio out` is **not implemented or proven**. No GarageBand host test has established an M55 AUv3 instrument, MIDI automation, parameter feedback, audio recording, or project-state restoration.

## 2. Scope and evidence rules

Evidence is classified as:
- **Source-confirmed:** implementation or mapping visible in the exact repository source.
- **Host/browser CI:** tests run against host simulator, browser, or test harness.
- **Native iOS CI:** Swift tests / simulator build, not a physical iPhone test.
- **Physical acceptance:** raw messages and behavior observed on named FM-1, OS, transport and host.
- **Design/documentation:** proposal only; not implementation.

A passing fixture validator or simulator does not prove a physical MIDI transport or GarageBand integration. No production code, firmware, PR state, deployment, merge or license was changed by this audit.

## 3. M55 MIDI architecture

### 3.1 Firmware wire contract (M55-specific)

Source inspected: `firmware/app/app.c` on PR #223 branch `firmware/home-ble-pairing-2027-01-02`, head `a1cec6a5f23fd774b2dc05acdf769a632f12ed42`.

| Message | M55 firmware contract | Evidence boundary |
|---|---|---|
| Physical musical keys | MIDI channel 1, Note On/Off, note table 53 + key index + 12 × octave shift; shift -2..+2 | Source-confirmed; physical capture pending |
| Panel buttons | MIDI channel 15, Note IDs 0–13, Note On on press / Note Off on release | Source-confirmed; physical capture pending |
| Panel encoders | MIDI channel 15, CC16–22, relative-64; large deltas split into packets | Source-confirmed; physical capture pending |
| MASTER | Channel 15 CC7 MSB + CC39 LSB, 14-bit pair | Source-confirmed; physical capture pending |
| M55 parameter input | Channel 16 absolute CC40–54 | Source-confirmed |
| Panel echo prevention | channel 15 reserved; incoming channel 15 ignored as control-only; channel 16 CC map is distinct; no MIDI-thru in this path | Source-confirmed, not a universal echo policy |
| Output destinations | Firmware panel/key output uses USB and BLE destinations | Source-confirmed; simultaneous physical availability not established |

The M55 profile in WebPlayer PR #213 is therefore **not** the RemoteFM1 profile:
- M55 keys use channel 1 and account for firmware octave offsets.
- RemoteFM1 keys use channel 16, notes 53–79.
- Both profiles may use channel 15 for panel controls, but that shared subset does not make the protocols interchangeable.
- Generic STOCK MIDI remains generic. The M55-specific map is explicit opt-in.

### 3.2 Firmware source-aware note ownership

In `firmware/app/app.c`:
- `note_owners[128][OWNER_BYTES]` tracks internal sounding-note ownership by source token.
- `midi_output_owners` separately tracks notes sent outward to USB/BLE.
- `arp_midi_owners` and `arp_note_refcount` preserve source ownership while notes are routed through the arpeggiator.
- Local physical keys use tokens starting at `OWNER_LOCAL_BASE=64`; sequencer and arpeggiator use reserved tokens 91 and 92.
- MIDI source base: USB 0; BLE host 16; BLE device 32; TRS 48. Each MIDI source token is base + MIDI channel.
- `owner_change()` emits one engine Note On on the transition from zero owners to one, and one Note Off only on the transition from one owner to zero. A duplicate Note On from the same source is idempotent.
- CC123 cleanup is scoped to the exact source + channel. BLE host/device link loss releases only its own source range after debounce. USB generation change releases USB ownership at the reconnect epoch; this is not an immediate physical-detach signal.
- Queue exhaustion enters a two-sided panic barrier: main-loop ownership reset and audio-side queue/voice flush must both complete before new Note On ownership is admitted.

This architecture addresses the key invariant: **one source must not release another source's held pitch**. It does not yet prove every multi-transport lifecycle on physical hardware. The current source identity is a bounded source-class/channel token, not a persistent per-endpoint identity for multiple same-class devices.

### 3.3 Firmware BLE connectivity

PR #223 uses the FM-1 BLE-MIDI peripheral role:
- BLE stack enabled at boot (`APP_BLE_AT_BOOT 1`, `ble=true`, `ble_stack="own"`).
- HOME long-press (800 ms) calls `plat_ble_enable(1)` and displays status.
- It does not enable BLE central scanning.
- Short HOME behavior is deferred until release; long press suppresses short action.

Host and target workflows for the PR head are green (see matrix). Still required: physical discovery, pairing, MIDI traffic, reconnect/debounce, and confirming USB MIDI enumeration remains available.

## 4. WebPlayer controller branches

### 4.1 PR #213 — decoder/profile implementation

- Branch: `webplayer/fm1-m55-controller-profile-2027-01-02`
- HEAD: `7cbf8d4c2aae6106754fcfd1995f1d5e3b858ca6`
- Base: `webplayer/ios-hud-fullscreen-2027-01-01` at `ab514734908217ace7eb041ea3746ac7504c7677`
- State: open, Draft.
- Adds explicit `M55 FIRMWARE` profile; preserves STOCK MIDI and REMOTE FM1 separation; tests octave/key mapping, Note Off/velocity-zero, channel isolation, panel button and encoder direction.
- Exact-head push workflow `53253175247` completed success. The test is browser/software evidence, not raw physical FM-1 capture.

### 4.2 PR #215 — integrated controller profile + visual controls

- Branch: `webplayer/m55-controller-visual-2027-01-02`
- HEAD: `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`
- Base: `webplayer/ios-hud-fullscreen-2027-01-01` at `ab514734908217ace7eb041ea3746ac7504c7677`
- State: open, Draft.
- Integrates #213's M55 profile with #214 visual-control/event-log work. It is the more complete WebPlayer candidate; #213 and #214 independently edit overlapping files and should not be integrated separately alongside #215.
- Exact-head workflow `53227579820` completed success; standalone Chromium test and artifact identity checks passed. The PR body records artifact ID `18436093845` and ZIP SHA-256 `8798345328bcfe08a3b7511409721ba43ee08ae53dfd8b02ee9dee8792e3351a`.
- The PR description says Pages publishes an isolated `/test/` preview. That is a preview only, not a production deployment or native iOS app.
- Physical USB-C/BLE and iPhone Safari acceptance remain open.

### 4.3 Relationship between #213 and #215

#215 contains the #213 controller-profile work plus #214 visual controls on a single candidate branch. The branches are siblings off the same baseline, not a sequential stack. For integration planning, use #215 as the combined review candidate; do not combine #213 and #214 separately on top of it. Preserve #213 as the focused source/audit trail.

### 4.4 WebPlayer limitations

- Standard Web MIDI works only where the runtime exposes it; iOS Safari does not expose `navigator.requestMIDIAccess()`.
- WebPlayer is a browser app. A successful browser test does not make it an AUv3 component.
- A WebPlayer MIDI profile can map incoming FM-1 controls to browser UI/DSP parameters, but that does not prove DAW MIDI automation or AUv3 parameter-tree integration.
- Physical raw USB and BLE captures remain required. Do not infer the physical message map from simulated byte arrays alone.

## 5. FM1UNE and InterSpecs applicability

### 5.1 FM1UNE PR #77 and #68

FM1UNE PR #77:
- Branch: `fix/midi-router-disconnect-resync-2027-01-02`
- HEAD: `d6187db9481a4584629780b17a5e237f03459dbb`
- Base: `main` at `5234384030888fe8ec7c127a6da5972d382341a0`
- State: open, Draft.
- Consolidates earlier #68/#70 work: native CoreMIDI host + WKWebView bridge, source-aware WebPlayer routing, portable C parser/router/runtime, source disconnect and overflow resync tests.
- Exact-head PR workflows recorded green: WebPlayer CI `53229692669`, WebPlayer checks/native C suite `53229692690`, CodeQL `53229692678`, isolated target probe `53229692654`, native iOS host `53229692807`. The target probe is not a full M55 firmware build or physical hardware test.

FM1UNE PR #68:
- Branch: `integrate/fm1-ios-native-host-2027-01-01`
- HEAD: `25d2faf9fe559e96bfd7b63603d2392dc46b7227`
- Base: `main` at `5234384030888fe8ec7c127a6da5972d382341a0`
- State: open, Draft, explicitly superseded/consolidated into #77. Do not integrate #68 independently while #77 is the consolidated review path.

Reusable M55-relevant principles from #77:
- Native CoreMIDI host creates input/output ports, enumerates endpoints and reports hot-plug state to WKWebView.
- Exact origin/main-frame and message-shape validation at the bridge.
- Native endpoint IDs are opaque and session-scoped; profile ID is not a pair ID.
- Source-aware note key is input port + channel + note; disconnect synthesizes Note Off only for notes owned by that input.
- Echo suppression is exact-byte and limited to verified paired input/output group identity within a bounded time window; do not suppress globally or guess endpoint pairs.
- Failed native send removes the exact pending echo token and propagates failure.
- Native host and browser router are separate from a complete DAW arbitration protocol; no global priority, state snapshot/resync handshake, clock/transport routing or SysEx is currently provided by that contract.

### 5.2 Generic InterSpecs contract boundary

Repository: https://github.com/d5vnphr62h-lang/fm1-interop-specs, default branch `main`.

Files reviewed: `SPEC.md`, `docs/SPEC-v0.2.md`, `docs/architecture.md`, `docs/buffer-and-concurrency.md`, `docs/transport-profiles.md`, `docs/test-matrix.md`, `docs/project-status-and-integrations.md`.

Important status:
- InterSpecs v0.3 is explicitly **Proposal — Not Implemented / Not Hardware-Validated** and incompatible with v0.2.
- It defines generic transport-specific USB-MIDI Event Packet / BLE-MIDI decoding, normalized MIDI byte stream, SysEx stream parsing, framing/reassembly, bounded buffers, ACK/NACK, duplicate/timeout and disconnect rules.
- It does not provide production adapters, parser code, shared headers or firmware.
- Its fixtures validate the proposal and fixture semantics, not M55 firmware or physical transport.

**Applicability to M55:** for ordinary Note On/Off, CC, pitch bend, clock and transport messages, M55 needs MIDI 1.0 event normalization and source-aware lifecycle semantics. It does **not** need the InterSpecs SysEx DATA/ACK/NACK proposal to operate as a MIDI controller or AUv3 instrument. Adopt only generic, reviewed transport/lifecycle/concurrency test principles where relevant. Do not copy the InterSpecs framing, checksum, ACK/NACK, or fixture vectors into M55 without a separate product-specific protocol need and owner-approved adoption.

M55-specific StateSync/RemoteFM1 protocols and CC maps remain in M55. Do not copy FM Tune-specific CC maps or runtime code from FM1UNE into M55.

## 6. DAW / AUv3 architecture

These are different product types and have different audio/MIDI directions:

| Product type | MIDI | Audio | M55 status |
|---|---|---|---|
| MIDI controller | FM-1 controls send MIDI to a host/instrument | Does not itself imply audio instrument output | Firmware outbound mapping and WebPlayer profile exist; physical validation open |
| AUv3 instrument | MIDI input → synthesis → audio output | Host receives instrument audio | No M55 AUv3 instrument implementation or GarageBand host proof found |
| AUv3 effect | Audio input → processing → audio output; MIDI optional if supported | Host supplies audio to effect | No M55 AUv3 effect implementation or GarageBand host proof found |
| WebPlayer | Web MIDI input/output where supported | Browser Web Audio output | Browser candidate only; not AUv3 |

### 6.1 Proposed target topology (not current implementation)

`FM-1` (USB-MIDI or BLE-MIDI)  
→ iOS CoreMIDI native host / AUv3 extension host  
→ M55 AUv3 instrument MIDI event input  
→ M55 DSP engine / audio render callback  
→ AUAudioUnit output bus  
→ GarageBand track / recording / project save.

This requires an actual AUv3 extension target, an `AUAudioUnit` instrument subclass with MIDI event handling and real-time-safe audio render, host-visible component registration, extension entitlements/packaging, and a working GarageBand load/record/save/restore test. A WKWebView CoreMIDI bridge alone does not satisfy this architecture.

Potential code reuse must be audited:
- M55 engine C DSP may be reusable if it is isolated from firmware platform dependencies and can be built as an iOS extension target.
- Firmware UI, LCD/platform HAL, BLE peripheral code and firmware event loop are not an AUv3 wrapper.
- Existing WebPlayer DSP is a separate implementation and is not automatically a native AUv3 binary.
- Need a native parameter mapping and AU parameter tree, plus host automation and parameter feedback semantics.

### 6.2 Current evidence gaps

No evidence found for:
- M55 AUv3 instrument target, Audio Unit registration, or component description;
- AUv3 effect target;
- iOS signed host/container app specifically hosting M55;
- FM-1 input routed to an M55 AUv3 MIDI event bus in GarageBand;
- audio emitted by that AUv3 unit and recorded to a GarageBand track;
- AU parameter automation and host-to-unit/unit-to-host parameter feedback;
- reliable GarageBand project save/restore of M55 preset, patch, sequencer and controller state.

PR #197 is documentation/architecture audit only. It is not an AUv3 implementation.

## 7. Branch and PR dependency matrix

| Project area | PR / branch | Exact HEAD | Base / dependency | State and evidence |
|---|---|---|---|---|
| M55 WebPlayer M55 profile | #213 `webplayer/fm1-m55-controller-profile-2027-01-02` | `7cbf8d4c2aae6106754fcfd1995f1d5e3b858ca6` | Base `ab514734908217ace7eb041ea3746ac7504c7677` | Draft; exact-head browser CI green |
| M55 integrated controller UI | #215 `webplayer/m55-controller-visual-2027-01-02` | `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e` | Same baseline as #213; integrates #213 + #214 | Draft; exact-head standalone/browser CI green; preferred combined candidate |
| M55 BLE firmware | #223 `firmware/home-ble-pairing-2027-01-02` | `a1cec6a5f23fd774b2dc05acdf769a632f12ed42` | `claude/m55-integration-2026-12-31` at `0999e0b237d13ad830b0a8010e521c76c5210896` | Draft; host + target package CI green; physical BLE acceptance open |
| M55 DAW research | #197 `docs/moog-remotefm1-interop-audit-2026-12-31` | `d0508f8ff14e955d7a77347a4271d8ddfb14bb6f` | `feature/webplayer-expanded-editor-2026-12-31` at `37e4053ffcde08fbe3a65f098502de171ed024c1` | Draft; documentation only; not an instrument |
| FM1UNE consolidated reference | #77 `fix/midi-router-disconnect-resync-2027-01-02` | `d6187db9481a4584629780b17a5e237f03459dbb` | `main` at `5234384030888fe8ec7c127a6da5972d382341a0` | Draft; exact-head software/native iOS CI green; no physical M55/DAW proof |
| FM1UNE earlier native-host candidate | #68 `integrate/fm1-ios-native-host-2027-01-01` | `25d2faf9fe559e96bfd7b63603d2392dc46b7227` | `main` at `5234384030888fe8ec7c127a6da5972d382341a0` | Draft; superseded by #77; do not integrate separately |

The M55 and FM1UNE branches are independent. There is no shared code dependency or cross-repository submodule/link established by these PRs. #77 is a reference implementation candidate, not an M55 dependency.

## 8. Acceptance matrix

| Area | Owner | Current evidence | Required acceptance |
|---|---|---|---|
| Firmware USB MIDI | M55 firmware | Source routing and host tests | Physical USB-C capture: key/button/encoder/MASTER, input/output enumeration, simultaneous external MIDI |
| Firmware BLE MIDI | M55 firmware | BLE peripheral enable path; host/target CI | Physical advertising/pairing, MIDI traffic, reconnect, debounce and USB remains enumerated |
| Source-aware note ownership | M55 firmware | Source-token ownership, source-scoped CC123 and disconnect cleanup in source/host harness | Concurrent USB + BLE + local key + sequencer/ARP same-pitch tests on device; each source release leaves other owners sounding |
| Queue overflow / RESYNC | M55 firmware | Two-sided panic barrier and host ownership harness | Target stress/overflow test, verify all voices and external outputs recover without stuck notes |
| WebPlayer controller profile | M55 WebPlayer | #213 exact-head CI green | Raw USB and BLE captures; compare exact bytes against M55 profile; test Note Off and encoder direction |
| WebPlayer visual controller | M55 WebPlayer | #215 exact-head standalone Chromium CI green | Physical FM-1 controls and iOS Safari/native runtime behavior |
| iOS CoreMIDI bridge | FM1UNE reference; M55 owner for adoption | #77 Swift tests + simulator build green | Actual signed iPhone host, CoreMIDI endpoint enumeration, hot-plug and FM-1 event path |
| Echo prevention | M55 + interop contract | M55 channel separation; FM1UNE exact paired-group byte echo ledger | Verify M55 routing path end-to-end; no global suppression; no false suppression on unrelated ports |
| AUv3 instrument | M55 | No implementation found | Build/install AUv3 instrument, MIDI event input, M55 audio render, GarageBand track load/record |
| AUv3 effect | M55 | No implementation found | Separate effect target with audio-in/audio-out and GarageBand host test |
| DAW automation/feedback | M55 | No AU parameter tree evidence | Automate parameters in GarageBand; test host→unit and unit→host feedback without MIDI echo loops |
| Project persistence | M55 | Firmware patch persistence and WebPlayer local storage are separate | Save/reopen GarageBand project; verify preset/parameters/sequencer state and controller reconnection |

### Multi-source negative/positive test vectors

1. USB holds C4; BLE holds C4; USB Note Off → C4 remains sounding; BLE Note Off → C4 stops.
2. USB holds C4; BLE holds E4; BLE disconnect → E4 releases, C4 remains.
3. USB holds C4; local FM-1 key also holds C4; USB CC123/disconnect → local C4 remains.
4. BLE holds C4 while sequencer plays C4; BLE disconnect → sequencer gate continues.
5. ARP holds same pitch from USB and BLE; one source releases → other source remains in held set.
6. Reconnect same port after disconnect: no stale parser/ownership state; fresh Note On works once.
7. Duplicate Note On from same source: no duplicate owner/gate; exactly one final release.
8. Echo test: only exact matching bytes on verified paired endpoints within the defined window are suppressed; unpaired endpoints remain visible.
9. Queue overflow: all stale notes are safely released, new Note On is blocked until both panic phases finish, then routing recovers.
10. Device hot-plug: removing one endpoint must not silently switch to another input/output.

## 9. Missing implementations and risks

### P0 — before claiming controller parity
- Physical raw USB-C and BLE captures of actual M55 firmware messages.
- Confirm simultaneous USB/BLE endpoint availability and that selecting/losing one transport does not terminate ownership from the other.
- Confirm the native M55 panel output mapping is understood by the actual receiving host, not only simulated tests.
- Add M55 target-level lifecycle/ownership tests beyond the host harness where possible.

### P1 — before iOS MIDI/DAW integration
- Decide whether to port/adapt the FM1UNE CoreMIDI bridge into an M55-owned native iOS host, or use a native AUv3 extension directly as the CoreMIDI destination. Do not create two competing ownership layers.
- Define stable CoreMIDI endpoint identity and paired input/output identity without guessing.
- Define M55-specific note ownership across CoreMIDI source endpoints, channel and note; do not reuse FM1UNE's three-source-class C enum if M55 requires multiple same-class endpoints.
- Add a native M55 adapter with exact send-failure rollback and scoped disconnect release.
- Decide how sequencer/ARP/clock/transport are routed and arbitrated with external MIDI sources.

### P2 — AUv3 instrument and GarageBand
- Create an AUv3 instrument extension around the M55 engine with MIDI event input and audio render output.
- Isolate the engine from fm1-base firmware platform/HAL dependencies; establish iOS real-time-safe buffers, parameter updates and state serialization.
- Implement AU parameter tree and automation/feedback contract.
- Verify GarageBand can instantiate, play, record and save/reopen the instrument project.
- Treat AUv3 effect as a separate optional target; do not conflate it with instrument MIDI-in/audio-out.

### Architectural risks
- M55 firmware currently has a fixed source-token map for USB, BLE host/device and TRS. It is adequate for the present platform source classes, but not a general arbitrary multi-endpoint CoreMIDI ownership namespace.
- BLE link cleanup is debounced; USB stale source cleanup is observed at reconnect generation, not guaranteed at physical detach time.
- Firmware's channel 15 panel events and channel 16 parameter CCs are M55-specific. Generic MIDI controller hosts may not understand these semantics without the explicit M55 profile.
- RemoteFM1 uses a different key channel/profile. Auto-selecting it from port names is unsafe.
- CoreMIDI endpoint IDs may be session-scoped; profile identity is not endpoint pairing identity.
- Exact-byte echo suppression is not the same as preventing all MIDI loops through multiple hosts or DAW tracks.
- Clock/transport routing, MIDI 2.0, SysEx and DAW arbitration are not proven by current source.

## 10. Proposed implementation order and owners

1. **M55 firmware owner:** capture raw USB and BLE MIDI from the current FM-1 firmware candidate; verify the wire map and simultaneous multi-source ownership cases. Keep #223 Draft until physical BLE acceptance.
2. **M55 WebPlayer owner:** retain #215 as the integrated review candidate; run raw-capture fixtures against #215's M55 profile and confirm physical K1–K4, panel buttons, octave behavior and reconnect. Keep #213 as focused mapping/audit history.
3. **M55 + InterSpecs contract owners:** extract only generic lifecycle/ownership/echo/overflow principles into InterSpecs if needed; keep M55-specific channel maps and parameter semantics in moog55. Record exact spec version and commit if any normative contract is adopted.
4. **M55 native iOS owner:** create a separately scoped M55 native CoreMIDI host or AUv3-host path. Reuse #77 as reference only; first demonstrate FM-1 CoreMIDI MIDI IN/OUT on iPhone with M55 profile, endpoint identity, reconnect and source-scoped note cleanup.
5. **M55 AUv3 owner:** build a real AUv3 instrument target around the M55 DSP engine, then prove MIDI-in/audio-out in GarageBand. Add AU parameter automation and state persistence only after the instrument host path works.
6. **Optional AUv3 effect owner:** evaluate separately only if a genuine audio-in/audio-out effect use case is approved.

## 11. Handoff to Moog Control Room

- M55 source-level MIDI ownership is present; physical simultaneous USB/BLE acceptance is not.
- #215 is the integrated WebPlayer controller candidate; #213 remains the focused M55 mapping PR. Both remain Draft.
- #223 is the firmware BLE peripheral/pairing UI candidate; it remains Draft.
- FM1UNE #77 is the consolidated reference for native CoreMIDI + source-aware routing + portable parser/router disconnect/overflow tests; #68 is superseded by #77.
- InterSpecs v0.3 is a generic SysEx framing proposal, not an implemented runtime and not required for ordinary M55 MIDI Note/CC controller traffic.
- PR #197 is documentation only. No M55 AUv3 instrument/effect or GarageBand chain has been demonstrated.
- No production code changed, no PR merged, no firmware flashed, no deployment performed.

**Initial report commit:** `9de13bd50c26baabcde9e0df31d6616d96fcb47e` (documentation branch; no production code changed).
