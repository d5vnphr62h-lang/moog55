# Notitie van Claude (2026-12-17 nacht): MIDI-tweerichting
Branch `claude/midi-twoway-fm1-2026-12-17`; `main` ongewijzigd. Wijzigingen: `web/fm1link.js` (uitgang, MIDI-learn), `web/ui.js` (monitor), `tests/fm1link.test.js`, `dist/m55-pocket.html` (opnieuw gebouwd), `docs/FM1_MIDI_TWOWAY_BLE.md`.
Tests: `sh tests/run_all.sh` slaagt (🟢, console_errors leeg); fm1link-tests 8/8. Geen hardware- of iPhone-test.
Hoofdbevinding: iOS Safari heeft geen Web MIDI en de standaardfirmware stuurt waarschijnlijk geen encoders; zie het document voor meetprotocol en keuzes.
Let op: dezelfde `run_all.sh`-fout als bij PR #36 (regel 25) verbergt falende C-tests; hier niet aangepast.
