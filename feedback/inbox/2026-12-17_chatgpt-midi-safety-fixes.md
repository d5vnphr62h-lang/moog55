# ChatGPT — MIDI safety fixes and maintainer takeover (2026-12-17)

Branch: `feature/fm1-transport-rebased-mainline-2026-12-17`; successor snapshot for PR #38. The original PR branch is being kept intact until this mainline-based snapshot passes GitHub Actions.

## Changes committed

- `web/fm1link.js`
  - STOCK MIDI is the default profile; RemoteFM1 panel decoding is explicit opt-in.
  - One selected MIDI input and one selected MIDI output; no automatic USB/BLE failover or merged input streams.
  - MIDI-learn targets, saved mappings, encoder order, profiles and ABS/REL/REL64 modes are validated.
  - Stock MIDI-learn uses a separate `learnMode`; RemoteFM1 uses its decoder `mode`. Learned encoder entries retain the selected mode.
  - MIDI port names, event logs and send errors are HTML-escaped.
  - MIDI-learn accepts Web MIDI `Uint8Array` payloads.
  - Output supports selected-port Note On/Off, CC, V16 key LED notes and All Notes Off.
  - Selected input loss is surfaced to the UI; selected output reconnect is surfaced for cleanup.
- `web/ui.js`
  - Explicit IN/OUT selectors, STOCK/REMOTE profile selector, key-LED mirror and MIDI NOTE OUT toggle.
  - MIDI NOTE OUT is off by default, only available for a selected FM-1 output, and sends virtual keyboard plus sequencer/arpeggiator notes on the separately configured Note Channel.
  - Physical input notes are not echoed back to the same FM-1.
  - Held external notes are released on input switch/disconnect. Output reconnect sends All Notes Off and clears mirrored LEDs.
  - TEST-NOOT is pinned to the same selected output for Note On and Note Off, and is released on page hide or output selection change.
- `tests/fm1link.test.js` and `tests/fm1link.integration.test.js`
  - Cover stock-vs-Remote profile behavior, learned encoder modes, explicit input/output selection, safe output routing, HTML escaping, permission failures, typed-array messages, input loss and output reconnect.
- `docs/FM1_MIDI_TWOWAY_BLE.md` and `docs/FM1_VS_M55_MAPPING.md`
  - Document stock V16 versus RemoteFM1, transport limitations, note/Effect channel separation and the hardware test plan.
- `dist/m55-pocket.html`
  - Regenerated from current mainline web sources and the updated MIDI transport/UI sources.

## Verification actually performed

- FM1LINK unit suite: 9 test groups passed in an isolated JavaScript harness.
- Web MIDI integration test: passed in the same isolated harness.
- `fm1link.js` and `ui.js` syntax parsing: passed.
- The current mainline `tests/run_all.sh` includes the FM1LINK unit and integration tests and retains the 911/902/984 engine validation steps.
- Standalone bundle was rebuilt from the builder's source recipe; final reproducibility check is pending GitHub Actions.

## Not yet verified

- GitHub Actions full host suite on the final rebased PR #38 head.
- Real browser behavior on desktop Chrome/Edge and Android Chrome.
- Physical stock-V16 USB-C and BLE-MIDI, including exact Note Channel and Effect Channel settings.
- iOS browser runtime support. iOS Safari has no Web MIDI; do not infer Chrome-on-iOS support from its brand.
- No stock V16 encoder/button/MASTER output has been demonstrated. RemoteFM1 mapping is not evidence of stock V16 behavior.

No firmware was flashed. No licence was changed. Do not merge until the final Actions run succeeds and the PR is rechecked against current `main`.
