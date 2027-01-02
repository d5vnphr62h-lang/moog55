# FM-1 ↔ M55 MIDI Controller Contract

**Date:** 2027-01-02  
**Status:** Firmware source cross-check complete; physical USB/BLE acceptance pending.  
**Related WebPlayer work:** PR #213 and `docs/audits/FM1_M55_WEBPLAYER_MIDI_MAPPING_AUDIT_2027-01-02.md` on branch `webplayer/fm1-m55-controller-profile-2027-01-02`.

## Purpose and boundary

This document records the native M55 firmware MIDI messages consumed by the FM-1 WebPlayer. It is a firmware compatibility contract, not an instruction to import browser/WebPlayer runtime code into firmware.

The current native firmware message format already matches the WebPlayer's explicit `M55 FIRMWARE` profile at source level. Do not change the outbound firmware mapping merely to accommodate the separate RemoteFM1 profile. Any future change to channel, note range, button IDs, encoder CCs, relative encoding or role order must update this contract, the WebPlayer profile and the cross-project regression fixtures together.

## Confirmed source-level mapping

| Control family | MIDI mapping | Semantics |
|---|---|---|
| 27 musical keys | Channel 1 Note On/Off; pitch = 53 + key index + 12 × octave shift | Key index 0–26; octave shift −2..+2; possible pitch window 29–103 |
| Panel buttons | Channel 15 Note On/Off; Note IDs 0–13 | Press = Note On; release = Note Off |
| Panel encoders | Channel 15 CC16–CC22 | Relative-64; value = 64 + signed detent, split into packets for deltas greater than 63 |

Encoder role order is source-confirmed against the pinned `tidelands/fm1-base/include/plat.h` enum:

1. CC16 — SELECT
2. CC17 — ALGO
3. CC18 — PRESET
4. CC19 — K1
5. CC20 — K2
6. CC21 — K3
7. CC22 — K4

Panel button ID order is source-confirmed in `firmware/app/app.c`:

| Note ID | Button |
|---:|---|
| 0 | OCTDN |
| 1 | OCTUP |
| 2 | FX |
| 3 | SEL |
| 4 | ENV |
| 5 | LFO |
| 6 | EDIT |
| 7 | GLO |
| 8 | HOME |
| 9 | SAVE |
| 10 | ARP |
| 11 | SEQ |
| 12 | PLAY |
| 13 | REC |

Messages are sent to both USB and BLE by the current firmware send routines. This is source-level routing evidence only.

## Receiver compatibility requirements

- Keep STOCK MIDI/MIDI Learn generic and keep RemoteFM1's channel-16 key protocol separate.
- M55 hardware keys arrive already octave-shifted by firmware. A receiver must preserve the incoming pitch and must not apply its own octave transposition a second time.
- Pair Note Off with the exact input pitch and source/port ownership; velocity-zero Note On must be treated as Note Off by the receiver.
- Treat channel-15 panel Note Off as button release.
- Decode CC16–CC22 as signed relative-64 detents, not absolute CC values.
- Do not infer the physical key index for non-zero firmware octave offsets: firmware currently does not transmit the saved absolute octave-shift state at connection time. Correct sounding pitch and Note Off pairing are supported; exact virtual-key highlighting is not guaranteed in that case.
- Do not change the established order without a coordinated protocol revision.

## Firmware change policy

No firmware protocol change is required by PR #213. Before a future firmware change to this mapping:
1. update this contract and state the compatibility/version impact;
2. update the WebPlayer M55 decoder and its tests in its own workstream;
3. preserve RemoteFM1 and STOCK MIDI behavior;
4. run exact-head firmware and WebPlayer validation;
5. capture and archive raw USB-C MIDI logs from Android Chrome and a separate BLE log on physical FM-1 hardware;
6. obtain owner acceptance before any physical flash or release.

## Acceptance still required

Automated WebPlayer validation passed on exact head `a5e3c9645f5b333e625b7a54534bc96da5ed3b98` in Actions run [53227491248](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227491248). That proves the decoder/profile and standalone browser tests, not the physical FM-1 wire output.

Open physical checks:
- USB-C: capture raw channel-1 key notes for all key positions and octave shifts, channel-15 button press/release, and CC16–CC22 positive/negative detents.
- BLE: repeat independently; verify connect, disconnect, reconnect and message continuity.
- Confirm actual relative-64 direction and large-delta packet splitting from device captures.
- Confirm no stuck notes/buttons after disconnect or transport interruption.

## Evidence references

- WebPlayer audit: `docs/audits/FM1_M55_WEBPLAYER_MIDI_MAPPING_AUDIT_2027-01-02.md`, branch `webplayer/fm1-m55-controller-profile-2027-01-02`.
- WebPlayer PR: [#213](https://github.com/d5vnphr62h-lang/moog55/pull/213).
- Exact-head WebPlayer CI: [run 53227491248](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227491248).
- Native firmware source: `firmware/app/app.c` panel/key send routines.
- Encoder role enum: `tidelands/fm1-base/include/plat.h`, blob `4108af69869921d9e9138e7c2dea6e13af97d570`.

**No firmware MIDI source, DSP behavior, patch data, saved settings, firmware package or hardware state is changed by this contract document.**
