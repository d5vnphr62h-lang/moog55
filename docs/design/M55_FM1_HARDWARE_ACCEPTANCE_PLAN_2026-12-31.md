# FM-1 hardware acceptance plan — 31 December 2026

## Status and safety boundary

This document defines the physical acceptance procedure for the M55 firmware candidate after GPT-2, GPT-8, GPT-9, GPT-3 and GPT-7. It is a test plan, not authorization to flash, install, deploy or release firmware.

**Do not flash as part of this test plan.** Before any later installation, the owner must explicitly approve it, confirm the physical device identity is `FM-1_1200`, make and verify a full-flash backup, and confirm the FM-1 Transporter recovery route. The static FM1Kit package/recovery audit is not a substitute for an individual device backup or a physical recovery test.

Current candidate package evidence:
- Package: `m55pocket.fwsc`
- Size: 617,092 bytes
- Firmware SHA-256: `03d9133ff5ebeb49f2e1a8c427b8513a690a8bc0e5647f6b96f9b6ecda6a569f`
- Artifact ZIP SHA-256: `f9e76138edf148bb0fd1ae7e4af308e585427a6860a4759c23ba7285f1996f1b`
- FM1Kit 0.8.0 static package/recovery result: `passes=true`, worst finding `note`.

## Test stages

### H0 — preflight, no write operations

Record before connecting or installing anything:
- Physical model/identity as reported by the device.
- Current firmware version and bootloader/Felucca version.
- Whether a full-flash backup already exists, its storage location, and its SHA-256.
- Cable type and connection path (USB-C direct or hub).
- Battery/power state.
- Phone/browser versions used for WebPlayer tests.

Stop if device identity is not confirmed, backup is absent/unverified, the recovery route is unavailable, or the owner has not explicitly approved a flash. H0 itself must not write to device storage.

### H1 — boot and display

After a separately approved installation only:
- Confirm normal boot and stable HOME entry.
- Confirm the 240×240 active display area is fully used; no clipped bottom/top band.
- Confirm preset number/name and module labels are readable.
- Confirm all 12 selectable module boxes and the FX/reverb parameter-bar stops are visible and not clipped.
- Confirm the 27-key input remains responsive while HOME is displayed.

Record a photo of the physical screen and note any clipping, flicker, stale frame or redraw delay.

### H2 — SELECT and ALGORITHM controls

Verify against the approved GPT-7 contract:
- SELECT traverses 25 stops, forward and reverse, including wraparound.
- ALGORITHM jumps to the first box of the next module type.
- Box cursor is visually distinct from parameter-bar cursor.
- On a box, K1 right/positive sets ON and K1 left/negative sets OFF; repeating the same direction is idempotent.
- K2–K4 do not alter the module when the box cursor is selected.
- On a parameter bar, K1–K4 adjust the four displayed values.
- VCF, VCA, EG-A/B, KBD and MIX indicate ALWAYS ON and ignore box K1.

For each failure, record the module, cursor stop, knob direction, expected result and observed result.

### H3 — patch integrity and persistence

Use a disposable user slot, never overwrite a factory slot:
1. Load a known factory patch and record its name.
2. Toggle a supported module OFF then ON; confirm the sound/parameter state returns.
3. Save a separate test copy to a user slot.
4. Toggle a supported module OFF and save; reload the test copy.
5. Confirm OFF state is preserved after reload.
6. Toggle ON after reload and confirm the documented factory-value/1.0 fallback.
7. Reload the original factory patch and confirm it is unchanged.

Test at least one VCO, NOISE, LFO and FX. Do not edit or overwrite the six approved sequencer patterns.

### H4 — oscilloscope and HOME layout

The host screenshots identified a layout collision between the lower module row and the seven live scope traces. This remains an open visual defect and is not accepted by host-CI success alone.

On the device, inspect:
- All module boxes and labels remain identifiable.
- Patch cables do not obscure module labels or the selected cursor.
- V1/V2/V3/MIX/VCF/VCA/OUT traces are distinguishable.
- Scope redraw does not visibly starve encoder input or audio.
- The selected parameter bar remains readable and does not overlap scope traces.
- No persistent stale or frozen waveform appears while notes are held and released.

Capture at least three photos: a dense patch, a sparse patch, and a patch with active audio. Record whether the scope is readable at normal viewing distance.

### H5 — audio stability and CPU

Use the same patch and input sequence for each run. Test:
- Idle, no notes.
- One held note.
- Polyphonic chord if poly mode is enabled on the candidate.
- Active VCO/PW modulation.
- FX drive/delay/reverb enabled.
- Sustained notes and repeated note-on/off sequences for at least 5 minutes per case.

Record displayed CPU percentage, XRUN counter before/after, audible clicks/dropouts, latency, heat and any UI freeze. Repeat each case at least twice. Host performance results are not a substitute for this target measurement.

### H6 — USB/BLE MIDI

Test one transport at a time, then both if the host setup supports it:
- USB MIDI note-on/note-off and panel controls.
- BLE MIDI connect/disconnect and reconnect.
- Overlapping note ownership from local keys and external MIDI.
- Panic/release behavior after disconnect.
- No duplicate notes, stuck notes or feedback loop.

Record device/host, transport, connection sequence, note sequence and any stuck or duplicated notes. Do not infer DAW compatibility from basic MIDI note tests.

### H7 — WebPlayer mobile checks

Use the same factory patch and compare the WebPlayer with the physical FM-1:
- HOME patch view and module selection.
- Cable View add/remove and amount adjustment.
- Patch Matrix compatibility and rejection of invalid routes.
- 32 factory patches, INIT and eight user slots.
- USB-C MIDI path where supported.
- BLE MIDI path where supported.
- Audio input permission, start/stop, monitoring and bypass.
- Orientation and viewport fit in landscape.

Record browser name/version, phone OS, connection path and audio dropouts. iOS Safari does not provide Web MIDI; do not mark direct Web MIDI as supported there. Test BLE/USB routes separately from browser audio.

## Result recording template

For every test case record:
- Test ID:
- Date/time:
- Device identity / firmware version:
- Host and connection:
- Patch / preset:
- Steps:
- Expected:
- Observed:
- CPU before/peak/after:
- XRUN before/after:
- Audio artifacts:
- Photo or video reference:
- PASS / FAIL / BLOCKED:
- Notes:

## Acceptance and stop conditions

A stage is PASS only when its observable criteria are met and evidence is recorded. Any stuck note, unexpected preset write, display corruption, repeated XRUN increase, thermal/power instability or loss of recovery confidence is an immediate STOP; return to a known safe state and do not continue to the next stage.

The overall hardware gate remains **PENDING** until H0–H7 are individually recorded. Host simulator tests, target compilation, package checksums and FM1Kit static recovery audit do not satisfy physical acceptance.

## Known scope exclusions

- VCF bypass remains a separate engine change; VCF is currently ALWAYS ON.
- HOME layout overlap remains open and needs a dedicated visual/layout fix after hardware inspection.
- No physical installation, runtime CPU measurement, XRUN measurement, USB/BLE device test or mobile browser test is claimed by this document.
