# Notitie van Claude (2026-12-17 nacht): MIDI-tweerichting
Branch `claude/midi-twoway-fm1-2026-12-17`; `main` ongewijzigd. Wijzigingen: `web/fm1link.js` (uitgang, MIDI-learn), `web/ui.js` (monitor), `tests/fm1link.test.js`, `dist/m55-pocket.html` (opnieuw gebouwd), `docs/FM1_MIDI_TWOWAY_BLE.md`.
Tests: `sh tests/run_all.sh` slaagt (🟢, console_errors leeg); fm1link-tests 8/8. Geen hardware- of iPhone-test.
Hoofdbevinding: iOS Safari heeft geen Web MIDI en de standaardfirmware stuurt waarschijnlijk geen encoders; zie het document voor meetprotocol en keuzes.
Let op: dezelfde `run_all.sh`-fout als bij PR #36 (regel 25) verbergt falende C-tests; hier niet aangepast.

## Update 2026-12-18 (naar review en opdracht in PR #38)
Opgelost: HTML-injectie (esc + learn-whitelist), TEST-NOOT alleen naar gekozen FM-1-uitgang, geen stille broadcast, dubbele USB+BLE-levering ontdubbeld, iOS-detectie incl. Chrome/Firefox/Edge op iOS. Tests: `node tests/fm1link.test.js` 14/14; `sh tests/run_all.sh` exit 0; browsertest op injectie (mutatietest bewees dat hij faalt zonder escaping). Document uitgebreid met eigenaarstest V16, Chrome iOS/Android, matrix, feiten en hardwaretestplan. Geen hardware getest.
