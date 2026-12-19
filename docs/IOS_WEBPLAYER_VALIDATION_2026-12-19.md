# iPhone Safari / FM-1 webplayer validation protocol

**Status:** NOT RUN — manual physical-device validation remains pending.  
**Target implementation:** `feat/webplayer-firmware-parity-2026-12-19`, commit `8993577a1cd38c785f8fd4d538d44735916b65ca` (or later reviewed commit).  
**Purpose:** verify the ordinary iPhone browser audio path independently of Web MIDI.

> Desktop Playwright results are not physical iPhone results. Do not mark any device test PASS until it has been run on the actual device.

## Record the test environment

- Device model:
- iOS version:
- Browser and version:
- Test date/time:
- Deployed URL (HTTPS):
- Git commit / build:
- Tester:

## A. Safari — audio-only route

Safari is expected to report Web Audio and AudioWorklet support on a supported iOS release. Web MIDI is optional and is expected to be unavailable in Safari; that must not block local playback.

| ID | Test | Expected result | Result |
|---|---|---|---|
| IOS-01 | Open the HTTPS webplayer in Safari, rotate to landscape and start it with one deliberate tap. | Start succeeds; `A.ctx.state === 'running'`; `A.ready === true`; no autoplay or MIDI permission dependency. | NOT RUN |
| IOS-02 | Inspect `A.capabilities()` in the Web Inspector, if available. | `audioContext: true`, `audioWorklet: true`; `webMidi` may be false. No user-agent inference. | NOT RUN |
| IOS-03 | Use the complete virtual keybed from F3/MIDI 53 through G5/MIDI 79. | Exactly 27 playable keys (16 white + 11 black); Note Off releases each note; no stuck notes. | NOT RUN |
| IOS-04 | With Web MIDI unavailable, play notes and use local encoders/buttons, patch editing, sequencer and arpeggiator. | Local audio and controls remain usable. MIDI absence is informational only; no MIDI prompt is required. | NOT RUN |
| IOS-05 | Rotate between landscape and portrait; check the screen, keybed, controls and safe-area edges. | Essential controls remain reachable; no key or button is clipped behind a notch/home indicator. Orientation lock is not required. | NOT RUN |
| IOS-06 | Start playback, send Safari to the background, then return and tap the page/keybed once. Repeat with screen lock/unlock or an audio interruption if practical. | Notes are released while hidden. The next real gesture resumes audio; the display reports `AUDIO RESUMED`; no duplicate worklet or stuck note appears. | NOT RUN |
| IOS-07 | Edit and save a user patch, reload the page, then load it again. | Local patch persistence survives reload and the loaded patch matches the saved values. | NOT RUN |
| IOS-08 | Run the player continuously for at least five minutes with notes, patch changes and transport activity. | No unexplained audio dropout, runaway note, repeated start or visible console error. | NOT RUN |

### Safari failure-path check

The automated Chromium test already verifies the missing-AudioWorklet message and that the engine is not left half-ready. On the iPhone, record the capability values and any displayed compatibility message if either `audioContext` or `audioWorklet` is false. Do not work around a failed capability probe by claiming audio support.

## B. Optional iOS browser with Web MIDI

Run this section only if the selected browser actually reports `webMidi: true`. Do not treat Safari's lack of Web MIDI as a failure of the audio-only route.

| ID | Test | Expected result | Result |
|---|---|---|---|
| MIDI-01 | Connect the FM-1 over USB-C, then separately over BLE-MIDI. | Browser exposes the expected MIDI ports; connection failures are reported without stopping local audio. | NOT RUN |
| MIDI-02 | Test Note On/Off, CC, pitch bend and disconnect/reconnect. | Correct selected port/channel is used; Note Off returns to the original route; no automatic echo or implicit broadcast. | NOT RUN |
| MIDI-03 | Test stock FM-1 V16 and RemoteFM1 as separate profiles. | No undocumented stock V16 controls are inferred from RemoteFM1. Unknown stock messages require capture/learn evidence. | NOT RUN |

## C. Physical FM-1 checks (separate from iPhone Safari)

- Verify all 27 physical keys and the F3–G5 note mapping.
- Verify encoder/button events and the 240×240 display feedback.
- Verify USB and BLE MIDI routing independently.
- Record firmware version and transport used.
- Do not flash or change firmware as part of this checklist without explicit owner approval.

## Result reporting

For each row, use only: **PASS**, **FAIL**, **BLOCKED** or **NOT RUN**. Include observed behavior, console errors and screenshots/logs where available. If a test cannot be performed, leave it NOT RUN rather than inferring a pass from desktop CI.

**Current overall physical-device status: NOT RUN.** The automated desktop Chromium suite passed; no physical iPhone/Safari or FM-1 device validation is claimed.
