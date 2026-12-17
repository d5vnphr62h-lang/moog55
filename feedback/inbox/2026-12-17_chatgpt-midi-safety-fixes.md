# ChatGPT — MIDI safety fixes and verification (2026-12-17)

Branch: `claude/midi-twoway-fm1-2026-12-17`; PR #38. These changes address the three review points raised on PR #38.

## Changes committed
- `web/fm1link.js`
  - `learn()` accepts only canonical encoder/button targets from the explicit whitelist; arbitrary prompt text is rejected.
  - Persisted encoder mode, encoder names and learned mappings are validated before use.
  - MIDI input/output port names, event log lines and send errors are HTML-escaped before they can be interpolated into the monitor's `innerHTML`.
  - MIDI-learn accepts the `Uint8Array` payload used by the Web MIDI API, not only ordinary JavaScript arrays.
  - `noteOn`, `noteOff` and `cc` accept an explicit `onlyFm1` routing flag.
- `web/ui.js`
  - TEST-NOOT sends both Note On and Note Off with `onlyFm1=true`; it cannot broadcast to unrelated MIDI outputs.
  - MIDI-learn prompt passes its target through the whitelist-enforcing API.
- `tests/fm1link.test.js`
  - Added assertions for invalid learn targets, Web MIDI `Uint8Array` payloads, HTML escaping and FM-1-only output routing.
- `tests/fm1link.integration.test.js` (new)
  - Covers Web MIDI permission success/denial/unavailable, initial input/output enumeration, `statechange` refresh, typed-array input learn and test-note routing.
- `tests/run_all.sh`
  - Runs the new integration test.
- `dist/m55-pocket.html`
  - Synchronized the inline FM1LINK and UI script bodies with the updated web sources.

## Verification actually performed
- Executed the eight existing `fm1link.test.js` cases in an isolated JavaScript harness with a mocked `require`/assert layer: 8 passed.
- Executed `fm1link.integration.test.js` in the same isolated harness with mocked Web MIDI input/output maps: passed.
- Parsed the updated `fm1link.js`, `ui.js` and unit-test source as JavaScript: passed.
- Additional smoke checks covered Uint8Array MIDI-learn, invalid-target rejection, HTML escaping, FM-1-only Note On routing and initial output-port enumeration.

## Not yet verified
- The repository-wide `sh tests/run_all.sh` was not executed in a shell/build environment during this pass.
- No real browser, Android/iOS device, physical FM-1, USB-C cable or BLE connection was tested.
- This is not evidence that stock FM-1 firmware V16 accepts the outgoing notes/CC.
- PR #38 remains draft. Do not merge until the full repository test runner is executed and the branch's mergeability is rechecked against current `main`.
