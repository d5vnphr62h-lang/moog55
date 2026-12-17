# ChatGPT transport investigation and implementation — PR #38

**Date:** 2026-12-17  
**Branch:** `claude/midi-twoway-fm1-2026-12-17`  
**Status:** merged to `main` through PR #42 and follow-up PR #38; host validation and Pages deployment passed; physical hardware verification pending.

## Evidence review

1. M-VAVE's official product page lists stock FM-1 V16 (2026-10-21) and advertises USB Type-C, BLE-MIDI and 3.5 mm MIDI IN.
2. The retrieved M-VAVE user manual describes USB as a standard USB-MIDI device, BLE-MIDI connectivity, incoming notes/pitch-bend/CC/DX7 voice-bank SysEx and outgoing Note On/Off from the physical keyboard, arpeggiator and sequencer. The PDF copy is not firmware-version stamped, so this is general FM-1 documentation, not a V16-specific wire-protocol guarantee.
3. The manufacturer documentation reviewed does not specify outgoing MIDI events for the physical encoders, MASTER potentiometer or function buttons. The working hypothesis is that stock firmware does not expose all panel controls as MIDI; a raw capture from the owner's V16 is required before deciding. MIDI-learn can map observed messages but cannot create missing panel events.
4. M-VAVE's public `fm1_open` source is the separate FM1 Open V14 firmware line. It is not source for proprietary stock V16 and cannot prove V16 behavior.
5. The existing channel-16 key / channel-15 button / CC16–22 encoder / CC7+39 MASTER map is confirmed in RemoteFM1's `proto/rfm1.h`. That is a separate custom firmware protocol. RemoteFM1 supports USB-MIDI SysEx and BLE-MIDI SysEx; vendor bulk is a separate USB interface for high-throughput screen data. None of these RemoteFM1 panel/SysEx assumptions is applied to stock V16.
6. The standard BLE-MIDI GATT service and characteristic UUIDs are known from the BLE-MIDI specification and Android MIDI service source. The actual service advertisement from the owner's FM-1 has not been captured.
7. Web MIDI is available in supported secure browser contexts with permission; Safari on iOS does not expose Web MIDI. Chrome iOS must be checked at runtime and must not be assumed equivalent to desktop/Android Chrome. A native iOS CoreMIDI bridge is the robust fallback candidate, not an existing feature.

## Integrated implementation (PR #41, #42 and #38)

- Added explicit input and output port selection to `FM1LINK`.
- Stock MIDI is the default decoder profile. The RemoteFM1 channel-16 key / channel-15 button / CC16–22 encoder map is opt-in only.
- Stock V16 MIDI-learn encoders default to absolute CC via a separate `learnMode`; RemoteFM1 keeps its own relative/absolute mode.
- Optional MIDI NOTE OUT routes virtual keyboard/sequencer notes to the selected FM-1 on the configured Note Ch; Note Off is pinned to the same output ID and channel as Note On.
- Only the selected input is bound to the decoder; changing selection detaches the prior input.
- The selected port IDs are persisted. On disconnect, the adapter detaches the input but retains the ID and rebinds only if that same port returns; it never silently fails over to another transport.
- One selected input prevents duplicate panel events if the same FM-1 is simultaneously exposed over USB and BLE. The UI does not merge both inputs.
- The selected output is now the default MIDI destination. Broadcast requires an explicit `send(bytes, 'all')`.
- TEST-NOOT is restricted to the selected FM-1 output, uses the configured Note Ch, and releases on monitor close or output change.
- Port labels may show `USB?` or `BLE?` only as name-derived hints; Web MIDI has no standardized reliable transport-type field.
- The stock V16 keyboard-LED mirror uses documented Note On/Off notes 0–26 on Effect Ch, off by default and disabled under RemoteFM1. No RemoteFM1 SysEx, WebUSB, function-button LED or screen-tile implementation was added.
- The standalone `dist/m55-pocket.html` was rebuilt from the current source files.

## Regression tests and verification

- Unit tests cover selected-output default behavior and explicit broadcast.
- Integration tests cover MIDI permission denial, missing Web MIDI, port enumeration, explicit selection, statechange refresh, switching input, disconnect without silent fallback, selected BLE output and no duplicate USB+BLE send.
- HTML injection regressions remain covered by hostile port names and the learn-target whitelist.
- GitHub Actions run #113 (`50181836277`) passed on the final PR #38 diff and run #114 (`50182021823`) passed on the merge commit:
  - standalone bundle regeneration and exact diff check: pass;
  - complete `sh tests/run_all.sh`: pass;
  - FM1LINK unit and integration tests: pass;
  - C-engine regressions, 911 tests, sanitizers, C++17 header and parity checks: pass;
  - optional headless Chromium UI smoke: skipped because Playwright is not installed on the runner.

- GitHub Pages deployment run #33 (`50182021777`) completed successfully. The optional Playwright UI smoke test remains skipped because Playwright is not installed on the runner.

## Open hardware checks

On stock V16, capture raw MIDI separately over USB and BLE for a physical key, each encoder, MASTER and every function button. Establish the actual note channel, duplicate behavior, latency and reconnect behavior. Verify which incoming notes/CC the FM-1 itself acts on, and test that the selected output does not create unwanted double monitoring.

On iPhone, test Safari and the exact installed browser runtime separately. If `navigator.requestMIDIAccess` is absent, use a native CoreMIDI bridge rather than claiming Web MIDI support.

No firmware was flashed, no license was changed and no physical hardware behavior is claimed.
