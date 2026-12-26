# Mobile FM-1 validation — 26 Dec 2026

## Confirmed device profile

The physical FM-1 used in the mobile tests is running official V16 firmware, installed through Firmware Hub on iPhone. The separate RemoteFM1 app prompted to install its custom firmware; the owner consistently selected “Not now”. No RemoteFM1 firmware installation or flash was performed.

## Android observations

- The M55 Pocket webplayer opens in Chrome.
- The FM-1 is recognized over USB-MIDI and can be selected in the webplayer's MIDI settings.
- Virtual webplayer keys produce sound through the FM-1 speaker.
- Physical FM-1 keys cause webplayer audio, while the FM-1's own V16 sound is also audible.
- Physical FM-1 knobs have not been observed to control webplayer parameters.
- Webplayer knobs have not been observed to control the stock V16 firmware.
- Selecting the webplayer's “REMOTE FM1” protocol option did not materially change the above behavior.
- After repeated protocol/MIDI routing changes and a power cycle, mixed audio and audible crackling were observed. This is a transport/routing stability symptom; it does not by itself prove duplicate Note On processing inside M55.

## iPhone observations

- The webplayer opens in Safari and Chrome.
- The tested iOS browsers report Web MIDI unavailable.
- This is a browser/platform constraint for the tested route, not evidence of a protocol failure.

## Engineering interpretation

Keep these profiles separate:

1. **Stock FM-1 V16 MIDI:** ordinary MIDI note/controller behavior. Physical controller messages must be captured/learned from the actual V16 device. Do not assume the RemoteFM1 panel map applies to V16.
2. **RemoteFM1 custom firmware:** a separate protocol/session profile requiring compatible firmware and a successful HELLO_R / ACK handshake.
3. **M55 Pocket host:** a browser-based synthesizer and MIDI host. A UI selection of “REMOTE FM1” is only a requested mode; it is not proof of device firmware identity or an active protocol session.

The current implementation already has a stock MIDI-learn facility in `web/fm1link.js`. This is the appropriate investigation path for V16 controls. Do not alter the V16 firmware or flash RemoteFM1 as part of this work.

## Test classification

| Area | Status |
|---|---|
| Android browser loads webplayer | User-observed working |
| Android USB-MIDI device recognition | User-observed working |
| Virtual keys -> FM-1 audio | User-observed working |
| Physical keys -> host MIDI/audio | User-observed working, mixed with V16 audio |
| V16 physical encoder/button mapping | Not yet captured / unverified |
| RemoteFM1 custom-firmware handshake on user's device | Not tested; custom firmware not installed |
| iPhone browser loads webplayer | User-observed working |
| iPhone native Web MIDI | Unavailable in tested Safari/Chrome route |
| Browser-mocked RemoteFM1 CI | Software-CI proven on the previously recorded candidate commit; not hardware proof |

## Guardrails

- No firmware installation or flash without explicit owner approval.
- No merge to `main`, no deployment, and no license changes without explicit approval.
- Keep M55-specific implementation in this repository. Do not copy it into FM Tune, Roland S-760, or fm1-interop-specs.
- Continue software-only M55 engine and webplayer tests. Treat physical V16 controller validation as a separate hardware-dependent item.
