# M55 MIDI StateSync v1 — parameter snapshot contract

**Status:** implemented as a bounded firmware + browser-adapter slice for the existing CC40–54 parameter map. Host and PI32v2 target validation are required for every implementation head; physical USB/BLE round-trip testing remains outstanding.

## Scope

StateSync v1 snapshots only the existing absolute parameter map CC40–54 (15 values). It does not represent a complete M55 patch. In particular it excludes oscillator waveforms and FM indices, envelopes, patch cables, FX, sequencer/arpeggiator state, preset identity/storage, and UI navigation. Those domains require later schema versions or typed extensions.

The protocol is M55-custom-firmware-only. It must be enabled only after explicit selection of the M55/RemoteFM1-compatible profile; it must never be inferred for stock V16. The stock V16 profile and existing RemoteFM1 panel decoder remain unchanged.

## MIDI wire format

All messages are Control Change on a dedicated channel:
- Host → firmware: MIDI channel 16 (status 0xBF).
- Firmware → host: MIDI channel 15 (status 0xBE), separate from the channel-16 inbound control map and from musical notes.
- CC40–54 retain their current parameter meaning and 7-bit scaling.
- CC55 = BEGIN (value 1).
- CC56 = generation MSB (0–127).
- CC57 = generation LSB (0–127).
- CC58 = COMMIT (value 1).
- CC59 = REQUEST_CURRENT_STATE (value 1), host → firmware only.

A snapshot is exactly 19 CC messages: BEGIN, generation MSB, generation LSB, all 15 parameter values in any order, COMMIT. The receiver stages values privately and applies nothing until COMMIT verifies that all 15 fields and both generation bytes arrived. Duplicate parameter CCs are last-value-wins; unknown CCs are ignored. A malformed or incomplete transaction is discarded.

The receiver is scoped to one selected MIDI input port. Firmware keeps separate bounded assemblers for USB, BLE-host, BLE-device and TRS input sources; FM1LINK keeps one assembler for the explicitly selected input. Assemblers are reset on port detach, source/profile change and session teardown. Do not combine packets from USB and BLE into one transaction. The 14-bit generation is RAM/session scoped: the browser clears its remembered generation on input/output disconnect or endpoint change so a device reboot that restarts its counter can establish a fresh baseline on reconnect.

## Generation semantics

Generation is a 14-bit modulo counter (0–16383). A candidate is newer when its modulo-forward distance from the current generation is in 1..8191. Equal generations, older generations, and the ambiguous half-range distance 8192 are rejected. Wrap from 16383 to 0 is valid.

The first complete snapshot may establish the generation when no generation is known. Local accepted state mutations increment the generation exactly once per logical patch commit, not once per field. Rejected snapshots do not change generation or state.

This version's codec exposes the wrap-safe comparison and transactional assembly rules. The firmware must maintain the authoritative generation and only commit a complete accepted snapshot. The browser must maintain its own acknowledged generation and must not retry a stale snapshot as a newer one without first requesting current state.

## Reconnect and authority policy

1. On a new selected-port connection, clear stale note ownership for the disconnected route using the existing transport cleanup path.
2. Reset any partial snapshot assembler for that port.
3. Send CC59=1 on channel 16.
4. Firmware responds with its current parameter snapshot on channel 15.
5. The host accepts only a complete snapshot with a newer generation (or the first snapshot when generation is unknown).
6. The host updates its parameter mirror from the accepted snapshot without echoing those values back as fresh control deltas.
7. Host-originated edits use a newer generation and a complete transactional snapshot. Firmware rejects stale/equal generations. An accepted transaction becomes one patch-buffer update at a render boundary, then the firmware returns a three-message generation ACK. A stale transaction receives the current full snapshot instead.

Local panel edits remain authoritative on the firmware. A stale host snapshot must never overwrite a later panel edit. A rejected transaction should trigger a state request; no blind retry with an incremented generation is allowed.

## Quantization and mapping

The codec mirrors the existing firmware CC40–54 equations, including square-root inverse encoding for the cutoff, LFO-rate and oscillator-frequency mappings. All wire values are 7-bit, so the reconstructed values are quantized approximations, not bit-identical float state. The browser UI should show the accepted quantized state after a round trip.

## Regression coverage and remaining validation

- Complete 15-field snapshot accepted once.
- Missing field, missing generation byte, invalid BEGIN/COMMIT and timeout are rejected without partial mutation.
- Wrong channel and unknown CCs are ignored.
- Duplicate field uses the final value.
- Equal, older and half-range generations are rejected.
- 14-bit wraparound accepts 16383 → 0.
- Interleaved USB/BLE packets cannot complete one another's transaction (separate assembler instances and firmware source slots).
- Reconnect discards partial transactions before requesting a fresh snapshot.
- Applying a snapshot creates one bounded patch queue update and performs no flash write.
- Firmware-originated snapshots are not decoded as incoming control events or echoed back.

## Implementation boundary

Legacy unversioned CC40–54 deltas remain supported. FM1LINK can send versioned snapshots for local web-player parameter changes after an initial state request; it suppresses echo while applying firmware-originated state and queues a newer local edit while an earlier transaction is awaiting its ACK. Firmware generation announcements after local edits trigger a fresh state request. The v1 feature is implemented only for this parameter subset; do not describe it as complete patch FullState or complete cross-domain RESYNC. The complete patch/session state remains a later extension. Physical tests must verify selected USB and BLE routes, reconnect behavior, generation convergence and no echo on an actual FM-1 running the compatible M55 firmware.
