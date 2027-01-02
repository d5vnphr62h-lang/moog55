# Gemini-instructies voor M55 Pocket

Dit bestand is het startpunt voor Gemini-sessies in deze repository. De eigenaar spreekt Nederlands; schrijf documentatie, commitberichten en pull-requestteksten in het Nederlands.

## Lees eerst

1. `README.md`
2. `HANDOVER.md`
3. `FEEDBACK_AAN_ALLE_AIS.md`
4. `ROADMAP.md`
5. `COPILOT_TAKEN.md` voor de afgesproken projecttaken en acceptatiecriteria

Controleer ook bestaande issues, pull requests en recente commits voordat je werk begint. Claude, Copilot en Gemini werken in dezelfde repository: bouw voort op bestaand werk, vermijd overlappende branches en benoem duidelijk welke bestanden je aanpast.

## Projectregels

- De 27 pianotoetsen blijven toetsen: F3–G5, MIDI 53–79. Gebruik ze nooit als menu.
- Houd de FM-1-layout horizontaal en het schermmodel op 240×240.
- `patches/*.json` en `web/model.js` blijven de bron voor patchdata, engineverbindingen en wat het patchdiagram toont. Voeg geen decoratieve kabels of tweede, handmatig onderhouden patchbron toe.
- `dsp-c/` is de ongewijzigde referentie-engine: pas die niet aan. Nieuwe C-enginecode hoort in `engine-c/`.
- Benoem afwijkingen tussen C en JavaScript met een naam, een vlag en een parityscenario. Verruim bestaande toleranties niet om een fout te verbergen.
- Markeer bewijs zoals het project voorschrijft: 🟢 uitgevoerd, 🔵 alleen gelezen, ⬜ niet gedaan. Vermeld het exacte commando en resultaat; schrijf geen PASS voor niet-uitgevoerde tests.
- Presenteer historische modules als reconstructies of benaderingen totdat betrouwbare primaire bronnen zijn gecontroleerd. Citeer alleen bronnen die je daadwerkelijk hebt geopend.
- Geen claims over iPhone, Android, GarageBand, BLE/USB-MIDI, de fysieke FM-1, firmware, herstel of SoC-prestaties zonder test op het betreffende doelapparaat.
- Flash geen firmware en voeg geen flashinstructies, firmwarebinaries of niet-geverifieerde installatieclaims toe.
- Verwijder geen bestaande tests, patches of UI-functies om een taak groen te laten lijken.
- Voeg geen dependencies toe zonder noodzaak en zonder de projectprocedure voor dependency- en securitychecks te volgen.

## Werkwijze

- Eén taak per branch, met een beschrijvende naam zoals `gemini/<taak>`. Werk niet rechtstreeks op `main` en maak geen commit namens een andere contributor.
- Houd wijzigingen klein en voeg gerichte tests toe die zonder de wijziging falen.
- Voer voor codewijzigingen `sh tests/run_all.sh` uit. Als een controle ontbreekt of wordt overgeslagen, noteer dat expliciet.
- Gebruik een PR met samenvatting, gewijzigde paden, testcommando's en resultaten, plus wat niet getest is. Laat hardware- en historische claims duidelijk buiten de bewezen resultaten.
- Als een taak botst met bestaand werk of een niet-besliste ontwerpkeuze vereist, pauzeer en vraag de eigenaar in plaats van aannames te coderen.

## Geplande UI-richting

De eigenaar heeft gekozen voor afzonderlijke modulefamiliepagina's, elk met een eigen compact patchdiagram, in plaats van alle modules tegelijk op het kleine scherm te proppen. Behandel dit als een ontwerpkeuze voor de volgende UI-taak, niet als toestemming om historische modulemodellen of DSP-functies te verzinnen.

Bij implementatie: behoud het bestaande diagram van actieve patchverbindingen; gebruik modulefamiliepagina's voor navigatie en detail; haal module- en kabeldata uit de bestaande modelbron; maak poorten/kabels alleen zichtbaar als ze een echte werkende verbinding voorstellen. Voeg eerst scherm-/bedieningsgedrag en tests toe, en breid modules daarna afzonderlijk met gedocumenteerde semantiek uit.

## Samenwerking en feedback

Leg bevindingen vast onder `feedback/results/` volgens `feedback/TEMPLATE.md`. Gebruik aparte PR's voor implementatie en reviewdocumentatie. Beschrijf herkomst en eigenaarschap eerlijk: een bestaande Claude- of Copilot-wijziging blijft aan die contributor toegeschreven; vermeld precies wat Gemini toevoegt.
