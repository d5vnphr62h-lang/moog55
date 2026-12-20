# Owner hardware test log — iPhone MIDI host / M55 Pocket

**Date:** 2026-12-20  
**Evidence:** Owner-supplied screenshot and report from the iPhone's MIDI Connect app/browser. Not an independently captured MIDI trace.

## Setup and observed result

- Physical FM-1 remains on official stock firmware V16 (owner-confirmed).
- The owner installed MIDI Connect on the iPhone and opened the M55 Pocket webplayer inside the app's browser/host environment.
- Screenshot shows the webplayer's MIDI I/O panel with `devices: 2 IN / 2 OUT`.
- Screenshot shows incoming log entries labelled Bluetooth, including `80 00 64` and `90 00 00`, displayed by the UI as note 0.
- Owner reports that pressing physical FM-1 piano keys sends notes to the iPhone and the M55 webplayer produces audio from the iPhone.
- Owner reports the webplayer otherwise functions in this host/browser environment.
- Owner reports physical encoder/knob and preset/program controls still do not operate the webplayer.
- Owner reports that changes made on the webplayer do not operate or update the physical FM-1.

## Important UI observation

The MIDI I/O panel visibly displays **`MIDI OUT: UIT`** (MIDI OUT disabled). This is a concrete configuration issue to test before concluding that host-to-device MIDI is broken. The device count `2 IN / 2 OUT` only indicates that ports are enumerated; it does not prove that the correct FM-1 output port is selected, enabled, or receiving messages.

## Interpretation and caveats

- The physical-note-to-iPhone audio path is now owner-tested on a second host platform, in addition to the earlier Android Chrome test.
- The screenshot appears to come from MIDI Connect's own browser/host environment. Do not generalize this result to ordinary iOS Safari or Chrome without a separate test; iOS browser engines do not normally expose Web MIDI in the same way as Android Chrome.
- The displayed bytes resemble MIDI channel-1 Note Off (`0x80`) and Note On with velocity zero (`0x90 ... 0`, semantically Note Off), but the screenshot alone is insufficient to validate BLE-MIDI packet framing, timestamps, or the application's decoding. The UI labels both as note 0. Capture a raw trace and compare it with a known physical key before drawing protocol conclusions.
- No raw messages were captured while moving encoders, MASTER, buttons, or preset selector. Their non-response is unresolved: stock firmware may not transmit these controls, or the host may not decode/map them.
- No successful host-to-FM-1 MIDI command or bidirectional panel feedback has yet been demonstrated. MIDI OUT is visibly disabled in the screenshot, so first enable it and verify the actual FM-1 output port before testing a return path.
- Do not require manual MIDI Learn for every control as the product solution. Learn may be retained as a fallback for user-defined mappings, but the default experience should use an explicitly versioned/profile-gated known control map when the firmware actually transmits the corresponding events.

## Required next test

1. In MIDI Connect, enable the webplayer's MIDI OUT control (currently shown as UIT).
2. Confirm the selected MIDI OUT is the physical `FM-1_BLE` endpoint, not a virtual/loopback or unrelated `MIDI DRC` port.
3. Send a harmless, known MIDI test message supported by the host and observe whether the FM-1 reacts. Do not send undocumented SysEx or firmware commands.
4. Keep a raw MIDI monitor active while moving one physical encoder clockwise and counter-clockwise, MASTER, a function button, and the preset selector separately.
5. Record whether each event appears at the webplayer's MIDI IN and its exact bytes/channel.
6. Treat MIDI Connect's embedded browser as a distinct iOS host adapter. Validate normal Safari/Chrome separately only if the product intends to support them.

## Acceptance matrix

| Capability | Result |
|---|---|
| Physical FM-1 stock V16 → iPhone MIDI Connect host | Owner-tested, working for notes |
| iPhone M55 webplayer audio from physical keys | Owner-tested, working |
| MIDI ports enumerated | Screenshot shows 2 IN / 2 OUT |
| MIDI OUT enabled | No — UI shows UIT |
| Correct FM-1 output selected | Not confirmed |
| Physical encoder/button/preset messages | Not captured; unresolved |
| iPhone host → physical FM-1 MIDI | Not yet demonstrated |
| Bidirectional parameter/panel sync | Not yet demonstrated |
| Ordinary iOS Safari/Chrome Web MIDI | Not tested |
| Firmware flash/recovery | Not tested; no flash authorized |
