# M55 WebPlayer — standalone browser instrument

The WebPlayer is an independent browser instrument with its own JavaScript AudioWorklet DSP, UI, patch editor, transport, browser storage and MIDI integration.

It is a separate product from the physical FM-1 firmware. It may share declarative patch data, schemas, stable IDs and fixtures through `shared/`, but it must not import firmware implementation, depend on a firmware branch, or require firmware CI to pass for its own development and release.

## Runtime

- Browser DSP: `web/m55-worklet.js`
- Patch model and parameter controls: `web/model.js`
- Cabinet / Cable / Matrix UI: `web/cabinet.js` and `web/cabinet-layout.js`
- Browser UI and display: `web/ui.js`, `web/lcd.js`
- Transport: `web/transport.js`
- Audio and MIDI: `web/audio.js`, `web/fm1link.js`
- Standalone output: `dist/m55-pocket.html`

The WebPlayer owns its DSP and browser behaviour. Firmware parity is an optional compatibility test, never a substitute for WebPlayer tests. The current WebPlayer engine accepts up to 12 patch cables; this is a WebPlayer capability and must not be reduced to match a different runtime without an explicit product decision.

## Shared data

Shared patch and contract data are under `shared/`. The WebPlayer must consume that data through its own generator/compiler. No shared tool may import WebPlayer or firmware runtime code.

## Test boundary

Run `sh webplayer-test.sh` for WebPlayer-only unit and bundle checks. The dedicated browser CI must install Playwright and run the Chromium UI smoke test; skipping the browser test is not a release pass.

## Current known limitations

- Browser audio output is implemented through Web Audio / AudioWorklet. Microphone and audio-file input are not implemented in this M55 WebPlayer build; do not report input-ingress tests as passed.
- Browser storage save/reload for all eight user slots has been added to the Playwright smoke suite; it is not considered proven until the browser workflow completes successfully.
- The patch editor is not yet a fully free audio graph. The current render path contains fixed/normalled audio routing. The approved free-patching requirement remains a separate implementation and acceptance gate; do not mask it with hidden routes.
