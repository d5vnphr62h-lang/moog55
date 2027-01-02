# CR-M55-MIDI — endpoint identity and USB/BLE ownership follow-up

**Date:** 2027-01-02  
**Decision reference:** `CR-DEC-M55-MIDI-001`  
**Repository:** `d5vnphr62h-lang/moog55`  
**Audit branch:** `audit/m55-usb-ble-hardware-acceptance-2027-01-02`  
**Pre-change audit HEAD:** `04b318e456cdac9b16329ee2e13ec581b08f405c`  
**Audited firmware baseline:** PR #239, `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`  
**Scope:** source-level endpoint identity and ownership audit only. No firmware source, test, PR #239 or hardware state changed.

## Finding

**Same-class endpoint identity is not represented in the reviewed M55 app-level ownership key.**

In `firmware/app/app.c` at the audited candidate SHA:

- `midi_source_base(PORT_USB)` always returns `0`.
- `midi_source_base(PORT_BLE)` returns `16` or `32` according to `plat_midi_in_from() & TO_BLE_DEV` (BLE host/device direction).
- `midi_source_base(PORT_TRS)` returns `OWNER_TRS_BASE` (`48`).
- The incoming MIDI path combines this base with the MIDI channel to form the owner token.
- The owner bitmap is therefore transport/direction + channel based, not keyed by a concrete USB endpoint ID, BLE peer ID or connection generation.

Consequences:

1. USB and BLE sources are distinct in the app-level model, so the existing USB/BLE same-pitch fixture exercises two different tokens.
2. Two independent USB input endpoints would map to the same USB token range if the platform can expose them concurrently.
3. Two independent BLE peers in the same BLE direction would map to the same BLE token range if the platform can expose them concurrently.
4. The reviewed app-level API does not expose a per-endpoint identity to this mapping. Whether the pinned platform supports multiple concurrent endpoints of either class is **NOT-OBSERVED** in this audit.

**Disposition:** do not claim arbitrary same-class endpoint isolation. The existing source supports a narrower claim: distinct ownership for the represented transport/direction + channel tokens. A stronger endpoint-level claim requires either proof that the platform permits at most one active endpoint per represented class/direction, or a platform-provided stable endpoint/connection identity carried into the owner token.

## Existing host-test evidence boundary

`firmware/app/tests/panic_ownership_harness.c` includes the real `app.c` and tests source-token overlap and cleanup:

- USB-like token `0` and BLE-like token `16` can hold the same pitch; releasing one leaves the other owner active.
- DUO tests exercise USB/BLE different-pitch ownership and BLE-range cleanup while preserving the USB-range owner.
- Back-to-back USB/BLE cleanup tests verify both ranges are released in sequence.

These are app-level host fixtures using explicit source-token values and the actual ownership functions. They do **not** establish multiple endpoint identity within one source class, actual platform endpoint multiplicity, USB device enumeration, BLE peer concurrency, or physical disconnect timing.

The earlier exact-head CI evidence cited in PR #244 belongs to PR #239 HEAD `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`; no new test command or CI run was executed for this documentation follow-up.

## USB enumeration

The app monitors `plat_midi_out_link()` as a USB link-generation/epoch value and releases USB owner tokens when the generation changes. The source comment explicitly treats this as a reconnect boundary, not an immediate physical-detach signal.

BLE host/device link snapshots are monitored separately. BLE lifecycle code does not, at app level, call a USB MIDI teardown API. This is not evidence that the underlying platform or physical USB enumeration remains stable through BLE activation, disconnect or reconnect.

Therefore:
- USB enumeration through BLE lifecycle: **NOT-RUN**.
- Immediate USB physical detach detection: **NOT-OBSERVED**.
- USB port continuity and actual MIDI traffic across BLE transitions: **NOT-RUN**.

## Required follow-up evidence

1. Firmware/platform owner: identify the pinned `plat_midi_in` endpoint model and confirm whether multiple USB endpoints or multiple BLE peers can be active concurrently. Supply the platform source/API contract or a trace.
2. If multiplicity is impossible by design, record that as an explicit platform invariant and test the single-endpoint lifecycle.
3. If multiplicity is supported, add stable endpoint/connection identity to the source key and tests before claiming same-class endpoint isolation. Do not silently widen token ranges or alter the owner model without coordinated review.
4. Hardware acceptance remains gated by explicit owner authorization. H01–H15 remain **NOT-RUN**; no flash is authorized by this report.

## Control Room handoff

This follow-up is for `CR-M55-MIDI` and must be reviewed under `CR-DEC-M55-MIDI-001`.

- Control Room action plan: [MOOG_CONTROL_ROOM_ACTION_PLAN_2027-01-02.md](https://github.com/d5vnphr62h-lang/moog55/blob/audit/control-room-action-plan-2027-01-02/docs/audit/MOOG_CONTROL_ROOM_ACTION_PLAN_2027-01-02.md)
- Central intake: [issue #245](https://github.com/d5vnphr62h-lang/moog55/issues/245)
- Source audit: [PR #244](https://github.com/d5vnphr62h-lang/moog55/pull/244)

**Status:** source finding documented; endpoint multiplicity **NOT-OBSERVED**; physical USB/BLE acceptance **BLOCKED**. PR #239 remains Draft/HOLD and unchanged.
