# M55 Patch Hardware Acceptance Checklist

**Date:** 2027-01-02  
**Purpose:** repeatable manual device checks after host-side patch validation.  
**Safety:** this checklist does not authorize firmware flashing or persistent writes.

## A. Before loading a new patch

- [ ] Record repository branch, commit SHA, firmware version and patch JSON filename.
- [ ] Confirm the patch passed canonical JSON validation and the native host preflight (tools/m55_patch_preflight.sh).
- [ ] Confirm cable count is within the approved budget: existing/base cables plus no more than four additional cables. Do not assume M55_MAX_CABLES == 12 provides four spare slots.
- [ ] Confirm each enabled cable has a tested exact (src, dst, sig_type) tuple; schema compatibility alone is insufficient.
- [ ] Confirm no GATE or non-SYNC TRIGGER route has been enabled without separately approved implementation and tests.
- [ ] Confirm patch name, factory/user slot and expected persistence behaviour.
- [ ] Do not flash a new firmware image as part of a patch-only test.

## B. Basic FM-1 smoke test

| Check | Expected / observation | Result |
|---|---|---|
| Device boots | Normal boot; no reset loop | ☐ Pass ☐ Fail |
| Display | Full 240×240 canvas, readable labels | ☐ Pass ☐ Fail |
| Patch identity | Correct name and intended slot | ☐ Pass ☐ Fail |
| Audio output | Stable output; no unexpected silence or clipping | ☐ Pass ☐ Fail |
| CPU / timing | No audible dropouts or watchdog/reset | ☐ Pass ☐ Fail |
| Physical keyboard | Note On/Off and release behave correctly | ☐ Pass ☐ Fail |
| USB MIDI | Device enumerates; input/output work | ☐ Pass ☐ Fail |
| BLE MIDI | Device advertises/connects; input/output work | ☐ Pass ☐ Fail |
| Controls | Existing panel controls retain original assignments | ☐ Pass ☐ Fail |
| Persistence | SAVE/reload only if explicitly part of the test plan | ☐ Pass ☐ Fail |

## C. Patch-specific route checks

For every newly added cable, record one row. Repeat for each route; do not generalize a passing route to other tuples.

| Field | Record |
|---|---|
| Source enum | |
| Destination enum | |
| Signal type | |
| Amount / polarity | |
| Baseline patch output | |
| Routed patch output | |
| Intended destination changed? | |
| Unrelated destinations unchanged? | |
| Stability / clipping / noise | |
| Result and evidence | |

Required comparisons:
- [ ] Baseline patch rendered with cable disabled/absent.
- [ ] Candidate patch rendered with exactly one new cable enabled.
- [ ] Intended destination demonstrably changes.
- [ ] Unrelated destinations remain within expected tolerance.
- [ ] Amount endpoints and polarity checked where meaningful.
- [ ] Cable removal returns to baseline behaviour.
- [ ] No stuck notes, gates or retrigger events after stop/panic.

For a feedback route:
- [ ] Explicit delay semantics documented (sample, block, or other).
- [ ] Cycle/feedback safety is proven by implementation and test.
- [ ] Worst-case stability checked over a sustained run.
- [ ] No claim of one-block delay unless a dedicated one-block delay node/path is implemented.

## D. Arrangement / live override checks

Only execute controls that have an approved mapping in the tested firmware build.

- [ ] Section queue and transition behaviour.
- [ ] HOLD behaviour and release semantics.
- [ ] Bus mute state and recovery.
- [ ] LiveTrim range, polarity, clamp and reset behaviour.
- [ ] Override precedence versus patch/section values.
- [ ] MIDI clock / PPQN source identified; do not assume external MIDI Clock sync exists.
- [ ] Stop/panic clears owned notes and transient overrides as specified.

## E. Evidence record

- Firmware version:
- Firmware SHA-256 (if a firmware image was built):
- Repository commit:
- Patch filename / SHA-256:
- FM-1 hardware identity:
- Test date:
- Sample rate / block size:
- USB MIDI host:
- BLE MIDI host:
- Observed CPU/timing:
- Tester notes:
- Failures / reproduction steps:

## Acceptance boundary

Host tests prove only the code paths they execute. A green host run is not proof of PI32v2 timing, physical audio quality, USB/BLE interoperability, flash persistence or hardware stability. Firmware flashing, persistent SAVE operations and release remain separate owner-approved actions.
