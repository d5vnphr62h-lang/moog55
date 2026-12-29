# Claude note (night of 2026-12-17): bidirectional MIDI
Branch `claude/midi-twoway-fm1-2026-12-17`; `main` unchanged. Changes: `web/fm1link.js` (output, MIDI learn), `web/ui.js` (monitor), `tests/fm1link.test.js`, `dist/m55-pocket.html` (rebuilt), `docs/FM1_MIDI_TWOWAY_BLE.md`.
Tests: `sh tests/run_all.sh` passes (🟢, console_errors empty); fm1link tests 8/8. No hardware or iPhone test.
Main finding: iOS Safari has no Web MIDI and the stock firmware probably does not transmit encoders; see the document for the measurement protocol and options.
Note: the same `run_all.sh` failure as in PR #36 (line 25) hides failing C tests; not changed here.
