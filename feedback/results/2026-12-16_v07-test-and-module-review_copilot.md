# Rapport: v0.7-test- en moduledekking
Datum: 2026-12-16 · Door: Copilot · Versie: `65ac3959ce7e582b82a41b660150004cf527f6bb`

## Samenvatting

De v0.7-webspeler en `engine-c/` zijn een duidelijke stap vooruit; ik heb de volledige `sh tests/run_all.sh` uitgevoerd.
De web-, patch-, transport- en `engine-c/`-controles slagen; de testscript toont nog bekende defecten in de ongewijzigde `dsp-c/`-referentie.
De System 55-modulefeiten zijn nog niet onafhankelijk geverifieerd; het 240×240 diagram toont alleen modules die in de huidige patch actief zijn.

## Bevindingen

| # | Ernst | 🟢/🔵 | Wat | Bewijs | Voorstel |
|---|---|---|---|---|---|
| 1 | Hoog | 🔵 | De technische documentatie zelf meldt dat de historische aantallen en modulespecificaties (o.a. 911/902/904, 921-familie en 960) zijn overgenomen uit een eerdere audit en niet onafhankelijk gecontroleerd. | `docs/SYSTEM55_GAP.md` en `feedback/inbox/2026-12-15_system55-audit_andere-ai.md`. De genoemde primaire PDF-URL's konden in deze sessie niet worden opgehaald; dus ik bevestig de claims niet. | Voor uitbreiding: controleer de primaire brochure/modulebeschrijving en leg per module URL plus exacte passage vast. Tot die tijd label aantallen en historische details als onbevestigd. |
| 2 | Middel | 🔵 | Het model bevat 15 moduletypen, maar `lcd.js` tekent `activeModules(...)` voor de huidige patch, niet de volledige modulecatalogus. Ook zijn `911*` en `921LF` nadrukkelijk benaderingen/labels, geen volledige hardwaremodule-emulaties. | `web/model.js` (`MODULES`, `MODULE_ORDER`, `activeModules`) en `web/lcd.js` (`diagram`). | Behoud het patchdiagram als actieve signaalroute. Voeg voor het volledige assortiment een aparte, gepagineerde modulecatalogus/detailweergave toe; 240×240 is te klein om alle namen, poorten en kabels tegelijk leesbaar te tonen. |
| 3 | Middel | 🔵 | De huidige `903A`-node is uitsluitend `NOISE.OUT` (white/pink noise); random control voltage is niet aanwezig. `911*` heeft één gedeelde ADSR-contour per stem; dit is niet de gedocumenteerde historische contour. | `web/model.js` (`NOISE`, `EG`, parameterpagina's), `web/m55-worklet.js` en de beperkingen in `HANDOVER.md`. Historische beschrijvingen blijven onbevestigd. | Na bronverificatie: maak 903A-audio- en random-CV-uitgangen expliciet en modelleer 911-contoursemantiek los van ADSR. Voeg pas meerdere onafhankelijke envelope/VCA-instanties toe als het gedeelde patch-/engine-schema die ondersteunt. |
| 4 | Middel | 🟢 | De regressies van de oude `dsp-c/`-referentie blijven zichtbaar: 4 filtercombinaties satureren; de demonstratie steelt een vastgehouden stem; de C++-header faalt in C++17. De nieuwe `engine-c/`-tak passeert juist de sanitizer- en C++17-controles, heeft 0 verzadigende combinaties en blijft binnen de parity-tolerantie met calibratie uit en aan. | `sh tests/run_all.sh` — uitgevoerd op host, exitcode 0. Uitvoer vermeldt expliciet de bovenstaande referentiediagnostiek en `engine-c/`-resultaten. | Houd `dsp-c/` als referentie zoals afgesproken; richt verdere firmwarewerkzaamheden op `engine-c/` en registreer afwijkingen met parity-tests. |
| 5 | Middel | 🟢 | De interactieve UI-smoketest is overgeslagen: Playwright ontbreekt. De suite bewijst dus geen Safari/iPhone-gedrag of echte FM-1-koppeling. | `sh tests/run_all.sh`: `playwright ontbreekt: overgeslagen`; geen mobiel of hardware gebruikt. | Installeer/activeer de bestaande optionele Playwright-setup voor UI-smoke wanneer beschikbaar; voer iPhone en hardware apart uit en noteer die in `feedback/TEST_MATRIX.md`. |

## Wat ik NIET heb kunnen testen

- Geen primaire Moog-PDF of externe historische bron kunnen ophalen; de historische moduleclaims zijn daarom niet geverifieerd.
- Geen iPhone/Safari, Android-toestel, GarageBand, BLE/USB-MIDI, fysieke FM-1 of firmwarebuild getest.
- Geen headless UI-test uitgevoerd doordat Playwright niet beschikbaar was.
- Geen audio-bel luistertest uitgevoerd; tests meten numerieke eigenschappen en routingsgedrag.

## Voorgestelde wijzigingen

- Geen bestaande Claude-broncode gewijzigd in dit rapport.
- Eerst broncontrole en modulecatalogus/detailweergave plannen; daarna één module per verticale slice toevoegen met patchdata, DSP, LCD-weergave en tests in dezelfde diff.
- Houd het standaard patchdiagram beperkt tot werkelijk actieve modules en kabels; toon de volledige modulecatalogus via pagina's in plaats van onleesbare miniatuurblokken.

## Testresultaat na wijziging (`sh tests/run_all.sh`, samenvatting)

Geen codewijziging gedaan; alleen de test- en code-inspectie hierboven. De runner eindigde met exitcode 0. JS-gedrag (10 tests), patchvalidatie (13 patches/6 checks), transport (9 tests), FM-1 MIDI-decoder (4 tests), `engine-c` regressie, sanitizers, C++17-header en parity slaagden. `dsp-c/`-diagnostiek en ontbrekende UI-smoketest staan bij bevindingen 4–5.
