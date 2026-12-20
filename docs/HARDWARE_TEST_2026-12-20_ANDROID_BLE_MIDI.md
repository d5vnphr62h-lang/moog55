# Owner hardware test log — Android BLE-MIDI / M55 Pocket

**Date:** 2026-12-20  
**Evidence type:** Owner-reported physical test on an FM-1 and Nubia Android phone. This is not an independently observed lab capture.

## Test setup

- Physical FM-1 connected to the Nubia Android phone over BLE-MIDI.
- Android BLE-MIDI connection app used to expose the FM-1 through Android's MIDI subsystem.
- M55 Pocket browser player opened in Chrome from the project's HTTPS GitHub Pages deployment.
- Webplayer MIDI IN/OUT selector had previously shown only the unrelated `MIDI DRC (connected)` port before the BLE-MIDI connection app was used.
- Physical FM-1 firmware was described by the owner as the original/stock firmware. Treat stock V16 as the likely profile based on the project test context, but confirm the exact firmware version before interpreting any panel-control result.

## Owner-reported observations

1. After connecting the FM-1 with the Android BLE-MIDI connection app, physical FM-1 keyboard presses produced sound from the Android phone through the M55 Pocket webplayer.
2. The Chrome webplayer visibly responded to physical key presses. This establishes a working physical FM-1 → Android BLE-MIDI → Android MIDI subsystem → Chrome Web MIDI input → M55 note/audio path for musical notes.
3. The owner heard audio both from the FM-1's own sound engine and from the Android phone. Turning the physical FM-1 MASTER down removed/reduced the FM-1's own audio while the Android M55 audio remained audible. This separates the two audio paths.
4. Physical FM-1 encoders/knobs did not visibly change webplayer parameters.
5. Physical FM-1 program/preset selection did not control the webplayer.
6. No raw MIDI capture of encoder, button, or MASTER movement was supplied in this test. Therefore the evidence does not yet distinguish between stock firmware not transmitting those events, a channel/message-map mismatch, and host decoder/UI limitations.

## Interpretation and protocol boundary

- The successful musical-note path is a meaningful physical BLE-MIDI acceptance result for the Android Chrome host route.
- The missing encoder/button/preset control is consistent with the documented stock-firmware limitation: the manufacturer manual documents musical Note On/Off transmission, but does not document stock V16 encoder/button/MASTER panel-event transmission. This must not be presented as proof that no such events exist until raw MIDI input is captured while moving each control.
- The browser's `RemoteFM1` panel decoder is not a valid default mapping for stock V16. It must remain explicitly profile-gated.
- The custom M55 firmware's panel MIDI output contract (channel 15 buttons/encoders and MASTER CC pair) applies only when the physical FM-1 itself is running the compatible custom M55 firmware. It does not retrofit panel messages onto stock V16.
- The 27 physical musical keys must remain musical Note On/Off input and must not be repurposed as control buttons.
- The M55 Pocket browser player running in Chrome is not firmware flashed to Android. The Android phone hosts the web application and generates audio. A `.fwsc` package is target firmware for the physical FM-1/emulator package format, not an Android APK and not something to flash into Chrome.

## Next validation steps

1. Record the exact physical FM-1 firmware/profile/version shown by the device or updater.
2. Keep the known-good BLE-MIDI bridge app connected and verify Chrome selects the FM-1 port as MIDI IN (not merely the unrelated DRC port).
3. Capture raw MIDI bytes while testing, separately: one encoder clockwise/counter-clockwise, MASTER movement, each relevant function button, and preset selector movement. Test one control at a time.
4. Repeat the same raw capture over USB-MIDI if available, keeping USB and BLE tests separate.
5. If stock V16 emits no panel events, do not attempt to solve that in browser JavaScript: the host cannot decode messages the device never transmits. The choices are to retain stock V16 and use the physical keys for notes while operating controls in the webplayer, or separately evaluate a compatible custom M55 firmware build for the physical FM-1.
6. Before any physical firmware flash, require an exported full-flash backup/recovery plan, verified package identity/hash, and explicit owner approval. No flash is authorized by this test log.

## Current acceptance status

| Capability | Result |
|---|---|
| Android BLE-MIDI bridge | Owner reports working |
| FM-1 physical keys → Chrome Web MIDI | Owner reports working |
| M55 audio on Android | Owner reports working |
| Independent FM-1 and Android audio paths | Owner reports working |
| Stock encoder/button/preset messages | Not observed; raw capture still required |
| M55 custom firmware panel messages on physical hardware | Not tested |
| Physical firmware flash/recovery | Not tested |
