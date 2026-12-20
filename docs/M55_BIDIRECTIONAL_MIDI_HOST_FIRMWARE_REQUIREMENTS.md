# M55 firmware and host contract — bidirectional MIDI setup

Date: 2026-12-20

## Confirmed host-side finding

An owner-operated physical FM-1 V16 + iPhone MIDI Connect + M55 Pocket webplayer test initially appeared one-way. The webplayer MIDI I/O panel showed `MIDI OUT: UIT`. After the owner enabled MIDI OUT and routed it to the FM-1, the owner confirmed that:
- physical FM-1 keys triggered the webplayer audio and the FM-1's own audio;
- webplayer on-screen keys triggered the FM-1 audio and the webplayer audio.

The FM-1 MASTER controls the FM-1's internal audio path; the webplayer's audio output is independent. This is a host configuration discovery, not evidence that stock V16 sends encoder or button messages.

## Firmware requirements

1. Preserve the existing M55 StateSync protocol: host parameter transactions on channel 16, firmware snapshots/ACK feedback on channel 15, with the existing generation checks and atomic commit behavior.
2. Keep the existing profile gating. Do not enable the M55 panel protocol when the device is running stock V16.
3. Preserve note ownership, source isolation, panic/release handling, and echo prevention. Bidirectional operation must not be implemented as unconditional MIDI thru.
4. Firmware-originated feedback must remain directed to the supported host transports and must not be mistaken for incoming musical notes or parameter deltas.
5. Continue to treat the 27 physical piano keys as musical input, never as repurposed control buttons.
6. Do not assume that enabling host MIDI OUT changes what stock firmware transmits. Encoder/button/preset messages require separate raw capture and mapping validation.

## Host/webplayer requirements (companion to firmware)

- Show MIDI IN and MIDI OUT as independent connection states.
- Make MIDI OUT enablement explicit and visible.
- Warn when MIDI IN is connected but MIDI OUT is disabled; explain that this creates a one-way setup.
- Keep the selected output endpoint visible and verify it is the intended physical FM-1 BLE/USB port.
- On reconnect, revalidate both endpoints independently.
- Add a diagnostic bidirectional test: host sends a harmless documented MIDI event; firmware response/ACK is observed on the return path. Avoid undocumented SysEx or flash commands.
- Do not claim full panel/parameter synchronization merely because notes/audio work in both directions.

## Required automated acceptance coverage

- MIDI IN connected + MIDI OUT disabled is represented as receive-only, with a clear warning.
- MIDI IN and MIDI OUT enabled on the correct endpoints permit independent inbound and outbound traffic.
- StateSync request → firmware snapshot and host transaction → firmware ACK still pass on the expected channels.
- Feedback does not echo back as a new host edit or musical note.
- Reconnect, port change, and transport loss clear stale transactions and require fresh state synchronization.
- Stock profile emits no M55-specific StateSync/panel messages.
