# Instructies voor GitHub Copilot — M55 Pocket
Lees eerst `COPILOT_TAKEN.md` (taken T1–T6 met acceptatiecriteria), daarna `FEEDBACK_AAN_ALLE_AIS.md` en `ROADMAP.md`.

- Schrijf documentatie, commit-berichten en PR-teksten in het **Nederlands**.
- Eén databron: `patches/*.json` → `web/model.js`. Geen decoratieve kabels. De 27 toetsen blijven pianotoetsen, geen menu's. Horizontale FM-1-layout blijft.
- `dsp-c/` nooit wijzigen. Nieuwe C-code komt in `engine-c/`; elke JS↔C-afwijking krijgt een naam, een vlag en een parityscenario.
- Test altijd met `sh tests/run_all.sh` (nodig: gcc, g++, node; Playwright is optioneel). Plak de uitvoer in de PR. Markeer 🟢 (gedraaid) / 🔵 (gelezen) / ⬜ (niet gedaan); schrijf nooit PASS voor iets dat je niet draaide.
- Geen firmware flashen, geen flashinstructies als bewezen, geen hardwarebeweringen zonder test op een echte FM-1.
- Geen verzonnen bronnen of API's: bij de FM-1 SDK altijd bestand + regelnummer.
- Een branch en een PR per taak (`copilot/<taak-id>`).
