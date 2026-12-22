# FM-1 automatic MIDI identification and control mapping

**Status:** design contract / implementation not yet claimed  
**Date:** 2026-12-22  
**Repository:** `d5vnphr62h-lang/moog55`  
**Isolation:** dedicated feature branch; does not modify PR #125, #128 or #129, `main`, firmware, factory presets, or `dsp-c/`.

## 1. Product requirement

When a physical FM-1 is connected to M55 Pocket over USB-MIDI or BLE-MIDI, the webplayer should identify the available device profile and load its verified control map automatically. The user must not have to assign every knob, encoder, button, key, MIDI channel, or CC number manually.

Manual MIDI Learn remains a fallback for unknown third-party controllers or unrecognized firmware, not the normal FM-1 setup path.

## 2. Important protocol constraint

Web MIDI exposes MIDI ports and incoming MIDI messages. It does not expose a standardized semantic identity for a physical knob or button. A Control Change message contains a channel, controller number and value; it does not say "this was the SELECT encoder" unless the firmware protocol or a verified profile defines that relationship.

The current repository evidence distinguishes:
- **Stock M-VAVE firmware (owner target: V16):** manufacturer documentation describes standard MIDI behavior for keyboard/arpeggiator/sequencer notes and MIDI reception. The available manual does not document panel encoder/button transmission as MIDI. This is not proof that V16 never emits such messages; it means the behavior must be captured on a real V16 unit before a panel map can be asserted.
- **RemoteFM1 custom firmware:** a separate protocol with documented key/button/encoder assignments. It is an opt-in profile and must never be assumed to be stock V16.
- **Other/custom firmware:** unknown until identified and validated.

Therefore the implementation must not invent a stock V16 knob map from the RemoteFM1 protocol or from arbitrary CC traffic.

## 3. Recognition strategy

Use a confidence-ranked resolver:

1. **Exact verified profile match** — match a versioned profile using the strongest metadata available (port manufacturer/name/version and a verified protocol signature). Load the profile automatically.
2. **Known protocol signature** — if metadata is incomplete, inspect a bounded, passive sample of incoming events and compare it with signatures that have been validated on hardware. Never send probe messages automatically.
3. **Guided automatic calibration** — only if the device actually emits panel events but no exact profile exists. The UI can ask the user to move/press one indicated control at a time; the software captures the changed channel/message identity and assigns the prompted semantic identity. The user does not edit CC numbers or build a map manually.
4. **Keyboard-only / unknown profile** — if only musical Note On/Off is observed, keep the 27-key musical input active and report that panel controls are not exposed by the current firmware/protocol. Do not invent controls or map piano notes to buttons.
5. **Manual MIDI Learn fallback** — retain the existing explicit MIDI Learn for non-FM-1 controllers and exceptional cases.

A device name containing "FM-1" is a useful hint, not proof of firmware version or panel protocol. USB vs BLE is also only a hint unless established by the host environment; Web MIDI port metadata does not reliably standardize transport type.

## 4. Non-negotiable keyboard and mapping rules

- All 27 physical FM-1 keys remain musical Note On/Off input at all times.
- No key may be reassigned to a menu, transport, preset, encoder, or other control function.
- A key-note event must not be reinterpreted as a panel button merely because its note/channel overlaps a custom protocol convention.
- Buttons and encoders may be mapped only when their physical identity and transmitted event are supported by an exact verified profile or completed guided calibration.
- Unknown messages remain visible in diagnostics and unmapped.
- Conflicting mappings are rejected; one incoming source tuple must not silently control two unrelated functions.
- Store channel, message family, number, value mode (absolute / relative-64 / two's-complement relative), firmware profile, evidence and confidence for every mapping.
- Keep musical note channel and control-event channel separate where the firmware does so.

## 5. Device profile record

Each profile should be versioned and evidence-bearing. Suggested fields:

- `profileId`, `profileVersion`, `firmwareFamily`, `firmwareVersion` (nullable unless verified)
- `deviceName`, `manufacturer`, `portMetadata` (observed, not treated as unique identity)
- `transportHint` (USB / BLE / unknown)
- `keyInput`: fixed musical Note On/Off behavior and channel policy
- `controls[]`: semantic ID, event family, channel, number, value mode, range and polarity
- `evidence[]`: source document, hardware capture, test date, device/firmware identity, reviewer
- `confidence`: verified / calibrated / partial / unknown

Persist mappings per device/profile, not globally. A profile update must invalidate stale learned data when its firmware signature changes.

## 6. Diagnostics required for safe auto-identification

The FM-1 diagnostic view must expose:
- Web MIDI availability, secure-context state, permission result and browser/platform runtime.
- Every input/output port: name, manufacturer, version, state, selected status and stable port ID as provided by the browser.
- Raw incoming MIDI bytes and decoded event family, channel, number and value, with timestamps.
- Counts by Note On/Off, CC, pitch bend, program change, system/realtime and unknown.
- Selected input/output and reconnect events; no silent USB/BLE merging or failover.
- Resolved profile, confidence, matched signature and reason for every mapping decision.
- A visible distinction between "FM-1 device recognized", "firmware profile verified", "musical keys received" and "panel controls observed".
- Exportable redacted diagnostic report; do not include private device identifiers beyond what is needed for local troubleshooting.

## 7. Runtime architecture

Keep transport, identity and semantic mapping separate:

`Web MIDI ports -> transport adapter -> raw event monitor -> profile resolver -> validated control map -> M55 event router`

Suggested modules:
- `fm1-device-identify.js`: port metadata and verified profile resolution.
- `fm1-control-profiles.js`: immutable, versioned profile registry with provenance.
- `fm1-auto-calibrate.js`: bounded guided capture for unknown but emitting controls.
- `fm1-diagnostics.js`: diagnostic snapshot, event counters and export.
- Existing `web/fm1link.js`: transport and event decoder; retain backward compatibility while the adapter boundary is introduced.

Do not let profile resolution write directly into the DSP engine. All events must pass through the existing M55 event-routing/ownership path, including echo prevention and note ownership rules.

## 8. Acceptance criteria

1. Connecting a known, verified FM-1 profile selects it without manual per-control MIDI Learn.
2. A profile is never selected solely because a port name contains "FM-1".
3. A stock V16 profile is not marked verified until real V16 captures establish the exact panel event behavior.
4. If stock V16 sends no panel CC/button events, diagnostics report this accurately; the 27 keys still work as musical notes.
5. RemoteFM1 mappings remain opt-in and cannot leak into stock V16.
6. Guided calibration identifies an emitting unknown control without requiring the user to type channel/CC values.
7. Duplicate USB/BLE views do not cause duplicate note or control events; the user-selected route remains explicit unless a verified safe policy is introduced.
8. Disconnect/reconnect cannot silently switch to another device or stale profile.
9. Mapping conflicts, unsupported message types and unknown events fail closed (unmapped).
10. Unit tests cover note-key protection, profile matching, false-positive device names, firmware mismatch, absolute/relative encoders, duplicate ports, disconnect/reconnect, conflict rejection and profile persistence.

## 9. Evidence needed before stock V16 panel mapping

A real stock V16 capture is required. With diagnostics recording raw MIDI:
- connect the FM-1 and capture idle traffic;
- play several notes and confirm the musical key event pattern;
- move each encoder separately through a small and large movement;
- press/release each physical function button separately;
- move MASTER separately;
- repeat over USB and BLE if both are to be supported;
- record the exact firmware version shown by the device and the selected MIDI port.

If a control emits no MIDI message, the webplayer cannot infer its identity over MIDI. That is a firmware/protocol limitation, not a missing JavaScript mapping. In that case the choices are to use firmware that exposes those controls, or keep those controls unavailable in the browser.

## 10. Governance

This branch is a design/contract workstream only. No merge, firmware flash, deployment, stock firmware modification, factory-preset modification, licence change, or edit to PR #129 is authorized by this document. Implementation changes must be separately reviewed and tested against these acceptance criteria.
