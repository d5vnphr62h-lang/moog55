# FM-1 BLE Platform Findings Relevant to Moog55 — 2026-12-20

## Why this note is in Moog55

Moog55 may use the physical M-VAVE FM-1 as a control surface or target platform. The following findings concern the shared FM-1 hardware connection layer only. They do not transfer FM Tune-specific DSP, pitch-processing, patch, or product behaviour into Moog55. Keep the two implementations and their repositories separate.

## Hardware observation

A tester connected an M-VAVE FM-1 to a Nubia Z2462N running Android 16 (MyOS 16.0.9, build family EEA_P720F11) over Bluetooth LE.

The FM-1 appeared as `FM-1_BLE`, was bonded, and connected successfully. The BLE GATT database exposed:

- Generic Access service: `0x1800`.
- Additional service: `0xAE40` (not yet identified).
- Bluetooth MIDI service: `03b80e5a-ede8-4b33-a751-6ce34ec4c700`.
- MIDI characteristic: `7772e5db-3868-4112-a1a9-f2669d106bf3`.
- Characteristic properties reported by the inspection app: NOTIFY, READ, WRITE, WRITE WITHOUT RESPONSE.
- Client Characteristic Configuration descriptor: `0x2902`; notifications were enabled.

The tester pressed and released piano keys, including one sustained hold of at least approximately two seconds, then several further presses. The inspection app displayed changing notification payloads. This confirms activity on the BLE MIDI characteristic during key interaction, but the raw packets have not yet been decoded into MIDI events.

## What this means for Moog55

- BLE MIDI is a viable candidate transport for FM-1 control input and possibly host-to-device output.
- The phone was the GATT client/central and the FM-1 the GATT server/peripheral in this observed connection.
- Implement a transport adapter that emits normalized MIDI events; do not couple BLE packet parsing directly to Moog55 synthesis/DSP code.
- Preserve source identity, timestamps, channel, message type, and note ownership in the event path. This is important for correct Note Off handling and for preventing USB/BLE echo or cross-source note termination.
- Validate both directions independently. The characteristic's WRITE properties indicate a write path is advertised, but successful host-to-FM-1 MIDI control has not yet been demonstrated.
- Do not assume the phone's support for BLE 2M PHY means this connection negotiated 2M or that latency has been measured.

## Audio and USB boundaries

BLE MIDI transports control data, not audio. The FM-1's built-in speaker and headphone output remain separate audio paths. A wireless lapel microphone can acoustically capture the speaker, but it is not a direct line-level audio interface.

The USB-C port, USB device descriptors, VID/PID, USB-MIDI endpoints, MCU, bootloader, flash layout, and update/recovery process remain unverified. BLE discovery does not establish any of these.

## Required validation before platform integration

1. Capture complete timestamped BLE MIDI notifications for a single known key: press, sustained hold, release.
2. Decode the BLE MIDI framing and verify Note On/Off, velocity, channel, and timestamp semantics.
3. Test simultaneous and overlapping keys, rapid repetitions, disconnect/reconnect, and All Notes Off.
4. Perform a separate host-to-FM-1 write test before claiming bidirectional MIDI.
5. Keep all transport tests read-only until the hardware revision and a recoverable firmware-update method are documented.

## Evidence status

| Item | Status |
|---|---|
| BLE connection and GATT discovery | Observed |
| Standard BLE MIDI service/characteristic UUIDs | Observed |
| Notification activity during piano-key use | Observed |
| Correct MIDI event decoding | Pending |
| Host-to-FM-1 MIDI write operation | Pending |
| Negotiated PHY and measured latency | Unknown |
| USB hardware identity and firmware update path | Unknown |

This note is a platform-level observation only. Moog55 implementation decisions must be made and tested within the Moog55 repository.
