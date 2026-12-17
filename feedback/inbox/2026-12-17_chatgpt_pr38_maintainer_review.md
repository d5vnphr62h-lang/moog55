# Maintainer review — PR #38 transport takeover

**Date:** 2026-12-17  
**Implementation branch:** `feature/fm1-transport-maintainer-rebase-2026-12-17`  
**Status:** source changes and isolated MIDI tests prepared; GitHub Actions and physical hardware validation still required.

## Scope retained

- Stock FM-1 MIDI and RemoteFM1 panel protocol are separate profiles. Stock MIDI is the default.
- One explicitly selected MIDI input and one explicitly selected MIDI output. No automatic USB/BLE failover or merged input streams.
- USB/BLE labels are hints from port names, not a transport identity guarantee.
- Explicit output routing; TEST-NOOT and V16 key LED messages are FM-1-only.
- No WebUSB, SysEx screen/LED protocol, firmware flashing, or licence changes.

## Maintainer changes on top of Claude's implementation

1. Rebased the transport work onto current `main`, preserving the merged 911/902/984 engine work and the existing MIDI NOTE OUT code already on main.
2. Added an input-loss callback. Switching or disconnecting the selected input releases held external MIDI notes in the M55 engine and releases any mirrored key LEDs.
3. Added selected-output reconnect recovery. When the selected FM-1 output returns, the UI sends All Notes Off on the configured Note Channel and clears the 27 key LEDs if LED mirroring is enabled.
4. MIDI-learn now stores the selected ABS/REL/REL64 encoder mode at learn time.
5. Added a configurable Note Channel for outgoing virtual keyboard and sequencer/arpeggiator notes. The setting is separate from the Effect Channel used for V16 key LEDs. Virtual notes are sent only when MIDI NOTE OUT is explicitly enabled and a recognized FM-1 output is selected. Incoming physical notes are not echoed back.
6. Preserved mainline UI changes rather than replacing them with the older UI snapshot from the original PR branch.
7. Regenerated `dist/m55-pocket.html` from current `web/` sources.

## Local verification performed

- FM1LINK unit suite: 9 test groups passed in an isolated JavaScript harness.
- Web MIDI integration test: passed in the same isolated harness.
- Updated `fm1link.js` and `ui.js`: syntax parsing passed.
- The current mainline `tests/run_all.sh` includes the FM1LINK unit and integration tests and retains the 911 / 902 / 984 engine validation steps.
- These local checks are not a substitute for GitHub Actions, a real browser, Android USB/BLE tests, or physical FM-1 hardware tests.

## Remaining verification

- Confirm GitHub Actions rebuilds the standalone player with no diff, then runs the full host suite.
- Check browser behavior in desktop Chrome/Edge and Android Chrome.
- On the owner's stock V16 unit, capture physical key output and verify the configured Voice MIDI channel and Effect Channel separately.
- Test USB and BLE independently, then together; verify reconnect, no duplicate events, and no stuck notes/LEDs.
- Test the exact iOS runtime separately. iOS Safari has no Web MIDI; do not infer Chrome-on-iOS support from its brand.

## Evidence boundary

The manufacturer's manual describes standard USB-MIDI and BLE-MIDI, FM-1 MIDI note input/output, and V16 release-note information describes keyboard LED control using notes 0–26 on Effect Ch. No stock V16 encoder/button/MASTER output has been demonstrated. RemoteFM1's channel/CC panel map is not evidence of stock V16 behavior.

No firmware was flashed. No licence was changed.