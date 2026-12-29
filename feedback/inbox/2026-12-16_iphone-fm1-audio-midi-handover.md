# Session handover: iPhone, FM-1 audio and MIDI
Date: 2026-12-16 · Source: owner session and text from `Som55_fm1_session_bundle_2026-12-16.zip`

## Status of supplied material

The ZIP binary was not available in the workspace. This note is based on content pasted by the owner; the completeness and integrity of the ZIP file have not been checked. The cited code fragments are not automatically part of this repository and must not be treated as an integrated implementation.

## Owner test / device context

- The owner opened the published WebPlayer on an iPhone using iOS Safari.
- WebPlayer audio was audible through the physical FM-1 speaker.
- Controls on the physical FM-1 did not control the virtual WebPlayer.
- The owner confirms: Bluetooth/BLE-MIDI was not tested.
- This proves a working audio-output route in that setup, not MIDI input, parameter synchronisation or bidirectional control.

## What the bundle fragments record

| Fragment | Contents | Status / interpretation |
|---|---|---|
| `fm1_audio_bridge.json` | `direction=virtual_fm1_to_physical_fm1`, `payload_type=audio_only`, `sync_hardware_parameters=false`, `send_midi_cc=false`, 48 kHz stereo. | Explicitly describes audio output only; no return MIDI or parameter connection. |
| `fm1_bidirectional_config.json` | Desired mode `bidirectional_control_and_audio_return`; mentions MIDI CC/NRPN/notes from FM-1 to WebPlayer, but also `safari_webmidi_usb_supported=false` and `bluetooth_tested=false`. | Goal/configuration description, not evidence that this route works or is implemented. |
| `m55_fm1_midi_bridge.h` | C header with example bindings CC74, CC71, CC1, CC73 and CC75 to parameters. | Scaffold from the supplied text; not verified with physical FM-1 messages and not shown to be integrated. Do not use as a real FM-1 mapping. |
| `m55_patch_patcher.py` | Example data types for modules, cables and patch JSON. | Not shown to be part of the existing patch/engine pipeline. |
| `fm1_flash_preflight.sh` | Inventories the presence of some tools and displays a backup/recovery reminder. | Not run. It is not a preflight result or proof of recoverability; no flash was performed. |
| `lab_formulator.py` | Pressure, agar and formula calculations. | Not relevant to M55/FM-1; do not include it in the synth repository. |

## Verification against the current M55 WebPlayer code

- `web/fm1link.js` requests Web MIDI with `navigator.requestMIDIAccess({ sysex: false })` and reads MIDI input ports; it does not send MIDI or SysEx back to the FM-1.
- The app processes controller input through the **FM-1 / MIDI** button. Existing project documentation reports that iPhone Safari does not support Web MIDI.
- The existing decoder expects, among other things, keys on MIDI channel 16 and encoder messages on CC16–22. The CC74/71/1/73/75 fragments in the bundle are generic examples and do not match that encoder layout.
- LED/display feedback to the physical FM-1 is not implemented.
- This session performed no iPhone MIDI, BLE-MIDI, USB-MIDI, GarageBand or physical FM-1 test.

## Follow-up for contributors

1. Treat the current iPhone/Safari setup as audio output without hardware MIDI input. An audible audio signal does not prove a return controller connection.
2. First test physical MIDI input in a Web-MIDI-capable environment (for example desktop Chrome/Edge or Android Chrome) and record the raw MIDI monitor messages. USB and Bluetooth are separate tests that remain to be performed.
3. Do not use any CC mapping from the example header file until it has been measured on the actual device. Then align measured messages with `web/fm1link.js` and add decoder/integration tests.
4. iPhone Safari requires a separate native CoreMIDI route or an iOS app/browser that actually supports Web MIDI; those options have not been tested. AUv3/GarageBand remains a separate workstream.
5. Do not flash firmware based on the supplied checklist. No backup, recovery or flashing procedure has been validated.
