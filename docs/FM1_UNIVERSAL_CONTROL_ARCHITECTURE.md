# Universal FM-1 Control Architecture

**Status:** architecture contract and implementation plan; no claim of completed cross-platform or hardware validation.  
**Date:** 2026-12-18

## 1. Product invariant

The physical M-VAVE FM-1 is the preferred tactile MIDI control surface for every M55 host. The same 27-key keyboard, encoders, buttons, transport controls and feedback concepts must retain consistent M55 meanings across supported host paths.

The FM-1 has two distinct roles:

1. **Local instrument:** controls an M55 engine running on the FM-1 itself.
2. **External control surface:** controls M55 running in the webplayer, an iOS host/AUv3, GarageBand instrument chain or another DAW.

USB audio, USB MIDI and BLE-MIDI are separate capabilities. USB audio does not imply MIDI connectivity; BLE-MIDI does not carry audio. Each must be selected, tested and represented independently.

The webplayer's existing FM-1-shaped UI is frozen. This work adds architecture and adapters; it does not redesign the panel.

## 2. Four firmware/host paths

### A — Webplayer

- **Desktop Chrome/Edge:** FM-1 USB-MIDI or OS-exposed BLE-MIDI → Web MIDI adapter → normalised M55 control router → M55 engine.
- **Android Chrome:** same intended route, subject to Android BLE/USB enumeration and permission tests.
- **iPhone/iPad browsers:** do not assume Web MIDI works, including Chrome on iOS. A native CoreMIDI bridge (for example a WKWebView host with a typed message bridge) is required if the webplayer is to receive/send physical MIDI on iOS. Touch remains available without it.

Panel controls beyond the keyboard are firmware-profile-dependent. Stock V16 has no documented encoder/button MIDI map. RemoteFM1 firmware does.

### B — Native M55 flashable firmware

The M55 engine runs on the FM-1. Hardware key/encoder/button drivers feed the same logical control map directly; audio uses the FM-1's own audio path. The firmware may also expose class-compliant USB-MIDI/BLE-MIDI to a DAW if those endpoints are implemented.

This is the standalone end-state. Display/LED feedback can use native board APIs. Requirements include a pinned SDK/toolchain, exact audio/MIDI callbacks, internal flash persistence, target CPU/RAM measurements, recoverable firmware image and owner-approved physical flash.

### C — Stock M-VAVE firmware V16

The FM-1 remains on stock firmware and acts as a conventional MIDI controller for the webplayer, GarageBand or another host.

Documented baseline from the manufacturer manual/release notes:
- physical keyboard, arpeggiator and sequencer transmit Note On/Off on the configured Note Channel;
- the device receives standard MIDI notes/CC and selected documented effect/volume controls;
- V16 release notes document key-LED feedback using Note messages 0–26 on the configured Effect Channel.

Important limits:
- manufacturer documentation reviewed so far does not define stock-V16 encoder turns, MASTER movements or function-button presses as MIDI output;
- do not decode RemoteFM1 channel-15/16 conventions when the unit is on stock V16;
- do not assume the stock display can show arbitrary M55 pages or parameter values;
- MIDI-learn can map only messages that stock firmware actually emits.

Therefore V16 is a viable **keyboard MIDI controller** baseline with limited documented LED feedback. It is not yet a proven full encoder/button control surface. Capture raw MIDI from a real V16 device before advertising additional panel control.

### D — RemoteFM1 custom firmware

The FM-1 runs compatible RemoteFM1 firmware and becomes a richer remote panel for a host engine.

The RemoteFM1 protocol documentation in this repository records:
- 27 keys on MIDI channel 16, notes 53–79 (F3–G5);
- 14 buttons on MIDI channel 15, note IDs 0–13;
- seven encoders on channel 15, CC16–22, relative detents encoded around 64;
- MASTER on CC7/CC39 (14-bit);
- optional SysEx sessions, LED commands and 240×240 screen-tile updates.

These mappings and SysEx capabilities apply only to compatible RemoteFM1 firmware. Never assume them for stock V16 or FM1 Open V14.

Host options:
- webplayer on supported desktop/Android browsers, using Web MIDI and the relevant RemoteFM1 protocol;
- RemoteFM1 iOS app and its existing AUv3 core host, if M55 can be packaged as a compatible .rfm1 core and licensing is resolved;
- other supported RemoteFM1 host targets, after validation.

This is the strongest documented route for full physical encoder/button/display feedback without writing the panel protocol from scratch. The iOS GarageBand + real FM-1 panel chain is not yet proven end-to-end.

## 3. Capability matrix

| Physical firmware | Webplayer desktop / Android | Webplayer iOS browser | GarageBand iOS | M55 local audio | Full panel feedback |
|---|---|---|---|---|---|
| Stock V16 | Keyboard MIDI; other panel events unconfirmed | Native CoreMIDI bridge required | Keyboard MIDI via OS MIDI route; other panel events unconfirmed | Stock instrument only, not M55 | Limited documented key LEDs; no arbitrary screen |
| RemoteFM1 | Full key/button/encoder protocol, subject to host implementation | Native RemoteFM1 app/bridge route; not ordinary browser Web MIDI | RemoteFM1 AUv3 route is candidate; actual GarageBand + hardware panel validation open | Host engine on phone/host, not automatically local FM-1 DSP | Protocol supports LEDs/display; end-to-end host route open |
| Native M55 firmware | FM-1 can expose MIDI to browser if implemented | Native bridge still needed for browser; local FM-1 synth works independently | Can act as MIDI controller; M55 itself is not automatically an AUv3 | Yes, on FM-1 | Native board display/LED APIs |
| FM1 Open V14 / other custom | Depends on that firmware's actual MIDI profile | Native bridge or supported app | Standard MIDI controller route if exposed | Depends on firmware | Do not assume RemoteFM1 capabilities |

**Key distinction:** firmware identity controls what the physical FM-1 emits and what feedback it accepts. Host identity controls where the M55 engine runs. They are separate axes; do not collapse them into one “FM-1 connected” state.

## 4. One logical M55 control contract

All adapters translate physical events into one platform-neutral semantic model. The first implementation should be small and fixed-size.

### 4.1 Input event categories

| Domain | Logical event | Meaning |
|---|---|---|
| Musical | NOTE_ON, NOTE_OFF, PITCH_BEND, AFTERTOUCH (if available) | Performance input |
| Parameter | PARAM_ABSOLUTE, PARAM_DELTA, PARAM_RESET | M55 parameter control; absolute and relative modes remain distinct |
| Navigation | BUTTON_PRESS, BUTTON_RELEASE, ENCODER_PRESS (if available) | Select pages, modules, modes and commands |
| Transport | CLOCK, START, CONTINUE, STOP, RECORD, TAP | DAW/sequencer sync |
| Feedback | LED_STATE, DISPLAY_FRAME, PARAMETER_READBACK, CONNECTION_STATE | Host-to-panel only; never re-enters musical input |

Every event should carry source endpoint, firmware profile, semantic domain, timestamp, channel where relevant, control ID, value/encoding, origin/route and owner token for note/gate lifetime.

### 4.2 Normalised controls

Define semantic controls independently of physical CC/note numbers:
- KEY[n] (27 physical keys);
- MASTER;
- ENCODER[0..6];
- BUTTON[0..13];
- TRANSPORT.PLAY_STOP and TRANSPORT.RECORD;
- M55 parameter IDs resolved from the active patch/module graph.

The mapping table is versioned and profile-specific. A RemoteFM1 raw CC number must never become a permanent M55 parameter ID.

### 4.3 Adapter boundaries

Implement separate adapters:
- stock_v16_midi_adapter: standard notes/CC and documented LED feedback; no invented encoder/button decoding.
- remotefm1_panel_adapter: channel/note/CC profile plus SysEx session, LEDs and screen protocol where licensed/supported.
- native_firmware_panel_adapter: direct FM-1 key/encoder/button/display driver API.
- web_midi_adapter: browser port enumeration, selected endpoint and permission lifecycle.
- ios_coremidi_bridge: native USB/BLE-MIDI endpoints exposed to the webplayer through a narrow typed bridge.
- auv3_host_adapter: AU host MIDI input/output and parameter automation; must not assume arbitrary raw USB/BLE access from inside the extension.

The common router owns event normalisation, note ownership, echo prevention, route policy, RESYNC authority and bounded DSP event delivery. Adapters own physical protocols and platform APIs.

## 5. MIDI routing and ownership invariants

1. One explicitly selected FM-1 input is active by default. If USB and BLE expose the same unit simultaneously, do not merge both inputs automatically.
2. USB and BLE outputs are not broadcast together by default. Dual output is an explicit later feature with duplicate-note tests.
3. Every accepted Note On records an owner token and captures its destination route/channel. Its Note Off releases only that owner on the captured route.
4. USB input is not echoed to the same USB endpoint; BLE input is not echoed to the same BLE endpoint. Cross-transport forwarding requires an explicit bridge policy.
5. Panel feedback is a separate domain and must not be interpreted as musical notes by the DSP.
6. Parameter updates carry encoding mode (absolute, relative-64, relative-2's-complement, etc.) and range; never infer mode from port name.
7. RESYNC uses explicit authority and generation. A newly connected host must not silently overwrite a more recent local edit.
8. USB audio, USB MIDI and BLE-MIDI are independent capabilities. Connection UI must show them separately.
9. MIDI, BLE, USB and display I/O never run on the realtime audio callback. Use bounded queues and preserve Note Off/STOP/PANIC under overflow.
10. A disconnect or profile change clears owned notes/gates before the new route becomes active.

## 6. GarageBand-specific routing

### Route 1 — Stock V16 as controller

FM-1 keyboard → iOS CoreMIDI USB or BLE-MIDI → GarageBand instrument track. This should provide note input. Encoder/button control of M55 parameters is not promised until stock-V16 raw MIDI captures establish what is emitted.

### Route 2 — RemoteFM1 firmware + RemoteFM1 AUv3

FM-1 RemoteFM1 panel ↔ RemoteFM1 iOS host / .rfm1 M55 core ↔ GarageBand AUv3 host. GarageBand supplies host MIDI/transport to the AUv3; RemoteFM1 runs the core and returns audio. The standalone RemoteFM1 app may also be needed as a CoreMIDI/panel bridge depending on host MIDI restrictions.

This is the leading full-panel GarageBand candidate, not yet a verified complete chain. Open gates:
- M55 core must implement the exact RFM1 ABI and fit WebAssembly/Wasm3 constraints;
- file-level license compatibility must be established;
- RemoteFM1 AUv3 must load in the installed GarageBand version on a real iPhone;
- real FM-1 panel input and display/LED feedback must coexist with AUv3 host MIDI;
- USB audio to FM-1 speaker and BLE-MIDI panel connection must be tested concurrently, not inferred.

### Route 3 — Native M55 firmware as controller/instrument

FM-1 runs M55 standalone. If the firmware also exposes class-compliant MIDI, it can send keyboard/controls to GarageBand and receive permitted feedback. This is separate from the internal local engine; native firmware is not automatically an AUv3 instrument hosted by GarageBand.

## 7. Test plan and acceptance gates

### Gate 1 — Capture real stock V16 messages
- Record raw USB-MIDI and BLE-MIDI while pressing every key, turning each encoder, moving MASTER and pressing each function button.
- Repeat separately for USB and BLE; note channel, message, value, velocity, timing and firmware build.
- Confirm whether encoder/button messages exist. Until then, retain keyboard-only claims.
- Verify documented key LED feedback without triggering the internal sound engine.

### Gate 2 — RemoteFM1 profile
- Confirm all 27 keys, 14 buttons, seven encoders, MASTER high/low resolution and button releases.
- Verify SysEx session, screen tile and LED feedback on physical hardware.
- Test USB and BLE separately before attempting simultaneous use.

### Gate 3 — Host integration
- Desktop Chrome: Web MIDI in/out with RemoteFM1 and stock profiles.
- Android Chrome: USB and BLE enumeration, permissions, reconnect and audio coexistence.
- iPhone: native CoreMIDI bridge or RemoteFM1 app; do not use browser support assumptions.
- GarageBand: AUv3 load, MIDI note input, MIDI output/feedback path, host transport, save/restore and multiple-instance behavior.

### Gate 4 — Audio and concurrency
- Test FM-1 USB audio output separately from USB MIDI and BLE-MIDI.
- Test USB audio to FM-1 speaker while BLE-MIDI is used for control; repeat with USB MIDI control.
- Measure round-trip latency, jitter, dropouts, duplicate notes, stuck notes and CPU use.
- Verify routing when the iPhone's audio output device changes.

### Gate 5 — Native firmware
- Build against pinned official SDK/toolchain; measure actual target CPU/RAM.
- Verify all 27 keys, every encoder/button, display, internal patch storage and audio path.
- Backup and prove recovery before owner-authorised physical flash.

No gate passes on README inspection or CI alone. Record each result as source-inspected, host-tested, simulator-tested or physical-hardware-tested.

## 8. Prioritised next work

1. Complete Issue #73's source/ABI/licence audit for RemoteFM1 .rfm1 + AUv3.
2. Prepare a real stock V16 MIDI capture checklist so the owner can establish actual encoder/button capabilities without flashing.
3. Define the shared event/control IDs and adapter interfaces in the platform-neutral C layer; keep DSP and webplayer UI unchanged.
4. Prototype one end-to-end RemoteFM1 control path (key + one encoder + one button + feedback) before expanding.
5. Keep the native flashable M55 firmware milestone on Issue #71 independent; do not make RemoteFM1/AUv3 a blocker for first FM-1 sound.

## 9. Existing project references

- docs/FM1_EVENT_ROUTING.md — detailed ownership, echo, RESYNC and real-time routing contract.
- docs/FM1_MIDI_TWOWAY_BLE.md — current browser transport and firmware-profile findings.
- docs/REMOTE_FM1_MODULATION_FIRMWARE_PROPOSAL.md on branch docs/remote-fm1-flashable-architecture — broader RemoteFM1 and System 55 architecture proposal.
- Issue #71 — first native flashable M55 firmware.
- Issue #73 — RemoteFM1 .rfm1 / AUv3 / GarageBand feasibility audit.
