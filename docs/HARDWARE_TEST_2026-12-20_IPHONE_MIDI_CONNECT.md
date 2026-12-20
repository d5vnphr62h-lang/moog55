# Owner hardware test log — iPhone MIDI host / M55 Pocket

**Date:** 2026-12-20  
**Evidence:** Owner-supplied screenshot and report from the iPhone's MIDI Connect app/browser. Not an independently captured MIDI trace.

## Setup and confirmed result

- Physical FM-1 remains on official stock firmware V16 (owner-confirmed).
- The owner opened the M55 Pocket webplayer inside the iPhone MIDI Connect app/browser environment.
- MIDI I/O panel showed `devices: 2 IN / 2 OUT`.
- Incoming Bluetooth log showed MIDI note messages; owner confirmed physical FM-1 piano keys produce sound through the iPhone webplayer.
- Initially, the panel showed **`MIDI OUT: UIT`**. With MIDI OUT disabled, the owner observed only the FM-1 → iPhone direction.
- The owner then enabled MIDI OUT. After that change, the owner confirmed bidirectional operation:
  - Playing the physical FM-1 keys produces sound from both the FM-1 and the iPhone webplayer.
  - Playing the webplayer's on-screen keys also produces sound from both the webplayer and the FM-1.
- The FM-1 MASTER knob controls the FM-1's own audio output; turning it down does not mute the independent webplayer audio path.
- Physical encoders/knobs and preset/program controls have not yet been confirmed as mapped to webplayer parameters. No raw MIDI trace of those controls has been captured.

## Interpretation

1. The iPhone MIDI Connect host path is now owner-tested for bidirectional MIDI/audio triggering after enabling MIDI OUT. The earlier one-way result was caused by the host/webplayer MIDI OUT setting being disabled.
2. The `devices: 2 IN / 2 OUT` count only indicates enumerated ports; the working test also required MIDI OUT to be enabled and routed to the physical FM-1 endpoint.
3. The two audible sound sources are independent: the FM-1's internal engine and the webplayer's software engine. Their master-volume controls are not automatically linked.
4. This result applies to MIDI Connect's embedded browser/host environment. It does not prove ordinary iOS Safari or Chrome supports Web MIDI directly.
5. The screenshot's byte pairs resemble MIDI Note Off and Note On with velocity zero, but they do not establish the full BLE-MIDI packet format or the encoder/button map.
6. No raw MIDI capture exists for encoders, buttons, MASTER, or preset selector. Their control mapping remains unresolved.
7. Do not make manual MIDI Learn for every control the default product workflow. Keep it as an optional fallback only. Default mappings must be known, versioned, and enabled only for a matching firmware profile.

## Required host configuration

- MIDI IN: enabled and set to the physical FM-1 BLE input endpoint.
- MIDI OUT: **enabled** and set to the physical FM-1 BLE output endpoint.
- Verify that IN and OUT are not both pointed at an unrelated virtual/loopback port.
- Test musical Note On/Off in both directions independently.
- Treat host-side MIDI OUT disabled as a configuration fault, not as evidence of a firmware limitation.

## Firmware and host implementation implications

- Firmware must continue to accept documented host MIDI input and return the defined StateSync acknowledgements/snapshots on the documented feedback channel.
- Preserve the existing channel/profile separation, transaction validation, and no-MIDI-thru/echo-prevention rules. Do not introduce unconditional note or CC echo to make the two audio paths sound simultaneously.
- Host integration must expose clear IN and OUT port selection and an explicit MIDI OUT enabled state. It should show a useful warning when an input is connected but output is disabled, because that configuration creates an apparently one-way setup.
- Reconnection must reselect or revalidate both directions; do not assume that selecting MIDI IN implicitly enables MIDI OUT.
- A successful bidirectional note/audio test is not proof that parameter StateSync, encoder/button mapping, or physical panel feedback is fully validated. Those need dedicated event and state assertions.

## Acceptance status

| Capability | Status |
|---|---|
| Physical stock V16 keys → iPhone MIDI Connect | Owner-tested, working |
| iPhone webplayer audio from physical keys | Owner-tested, working |
| MIDI OUT disabled caused one-way setup | Owner-observed |
| Enable MIDI OUT → bidirectional MIDI/audio triggering | Owner-tested, working |
| FM-1 and webplayer each produce their own audio | Owner-tested, working |
| FM-1 MASTER independent of webplayer master | Owner-tested, working |
| Encoder/button/preset mapping | Not captured; unresolved |
| Full parameter StateSync / panel feedback | Not yet validated by this hardware test |
| Ordinary iOS Safari/Chrome Web MIDI | Not tested |
| Firmware flash/recovery | Not tested; no flash authorized |
