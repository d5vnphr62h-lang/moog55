# Gemini-review triage voor M55 Pocket-firmware

**Datum:** 2026-12-17  
**Bron:** door de eigenaar aangeleverd rapport *M55 Pocket — Onafhankelijke Technische Review & Handoff-Rapport door Gemini*, 17 december 2026, 16:33 CET.  
**Repository-baseline:** `main` op `c3022e439960c034402b286f2f839b9f153a6062`.  
**Scope van deze wijziging:** documentatie en firmware-triage. Geen productiecode, DSP, patches, licenties of firmware-image gewijzigd.

## 1. Verificatiegrens van Gemini's rapport

Gemini meldt expliciet dat het geen live GitHub-toegang, shell, Node.js/C-compiler, browseromgeving of push-toegang had. De review is gebaseerd op het aangeleverde testbestand en de overdrachtsdocumenten.

Daarom geldt:

- De bevindingen over de inline prototypeklassen zijn bruikbare reviewbevindingen over dat prototype.
- De bevindingen zijn **niet** automatisch bewijs dat de huidige productiecode dezelfde fouten bevat.
- De featurematrix van Gemini is hoofdzakelijk `UNVERIFIED`; dit is geen nieuwe broncode-audit.
- Alle genoemde historische testresultaten blijven historisch totdat ze opnieuw zijn uitgevoerd.
- Gemini heeft geen repositorywijzigingen aangebracht.

## 2. Wat uit Gemini's review direct bruikbaar is

De volgende punten nemen we over als technische eisen voor de volgende implementatie- en testfase:

1. **STOP/PANIC moet deterministisch veilig zijn.** Een stopactie moet geplande events annuleren, actieve noten vrijgeven en alle relevante gates laag zetten. Handmatige STOP, sequencer-STOP en PANIC moeten expliciet gedefinieerde semantiek hebben.
2. **All-SKIP mag geen vastzittende gate veroorzaken.** De sequencer moet begrensd blijven en eindigen in een eenduidige veilige toestand.
3. **962-configuratie moet semantisch worden gevalideerd.** Alleen controleren of een rij-ID bestaat is onvoldoende wanneer een 24-staps keten wordt geconfigureerd.
4. **961 moet tijdgedrag modelleren.** Een pulsbreedte of schakeltijd als configuratiegetal teruggeven is geen implementatie van die timing. Event-/switchgedrag en eventuele hysterese moeten worden gespecificeerd en getest.
5. **Numerieke invoer moet expliciet worden gevalideerd.** Controleer datatype en eindigheid vóór bereikcontroles; behandel ontbrekende waarden, `NaN`, `Infinity` en `-Infinity` expliciet.
6. **Tests moeten echte productie-exports aanroepen.** Een test met inline referentieklassen is een gedragsschets of acceptatiespecificatie, geen regressietest van de repository-engine.
7. **Bewijsstatus moet per test worden vermeld.** Exact commando, toolchain/versies, uitvoer en PASS/FAIL/NOT TESTED zijn vereist.

Deze eisen gelden voor de JS/modelimplementatie én, waar relevant, voor de latere C-firmware-implementatie. De Node.js-tests zelf bewijzen geen firmwaregedrag.

## 3. Firmware-impact en prioriteit

De Gemini-review concentreert zich op 960/961/962 en de browser-/modeltest. Voor de firmware zijn de volgende gevolgen relevant:

| Prioriteit | Firmware-werk | Acceptatiebewijs |
|---|---|---|
| P0 | Definieer gedeelde STOP/PANIC- en gate-/note-release-semantiek vóór C-transport | Hosttests voor C-transport zodra dat bestaat; geen achterblijvende events/noten |
| P0 | Leg 960/962/961-datamodel en validatieregels vast | Schema- en grenswaardetests; ongeldige configuraties worden afgewezen |
| P0 | Houd productiecode en referentieprototypes gescheiden | Tests importeren de echte modules; test faalt als productie-export ontbreekt |
| P1 | Ontwerp 961-pulsduur en hysterese als tijdgedrag dat in de audio-/control-clock uitvoerbaar is | Deterministische tests zonder afhankelijkheid van wall-clock timers |
| P1 | Definieer 962 24-staps rij-/destination-keten en rollover | Tests voor geldige ketens, ongeldige ketens, rollover, stop en restart |
| P1 | Voeg regressietests toe voor alle 13 patches en behoud provenance | Alle bestaande patches laden en blijven betekenisvol; geen stille migratie |
| P2 | Port sequencer-/modulelogica naar C nadat JS-semantiek vastligt | C-hosttests plus parity/contracttests waar dezelfde semantiek wordt gedeeld |

**Belangrijk:** de Node.js-prototypetest mag niet als firmwaretest worden opgenomen of gerapporteerd. De firmware-acceptatietests moeten de C-implementatie testen die daadwerkelijk in de SDK-adapter wordt gebouwd.

## 4. Correcte firmware-enginebasis in de huidige repository

De huidige repository heeft een belangrijke scheiding die in oudere overdrachtsdocumenten niet overal consistent is:

- `dsp-c/` is de ongewijzigde C11-referentie v0.3.1.
- `engine-c/` is de nieuwere M55 C-engine v2, bedoeld als basis voor de FM-1-firmware.
- `engine-c/README.md` documenteert D1/D2, D5, D6 en JS-extra's, inclusief ABI-wijzigingen.
- `ROADMAP.md` B1–B3 beschrijft de voortgang van `engine-c/`.
- De firmware-roadmap `docs/FIRMWARE_ROADMAP.md` bevat oudere formuleringen die `dsp-c/` als enginebasis noemen. Die tekst moet worden bijgewerkt om de huidige architectuur correct weer te geven.

**Besluit voor vervolgwerk:** bouw niet verder op `dsp-c/` alsof dit de actuele firmware-engine is. Behandel `dsp-c/` als referentie; gebruik `engine-c/` als kandidaat-engine voor firmware-integratie. Wijzig geen van beide in deze documentatie-PR.

## 5. Firmware-integratie: wat eerst bewezen moet worden

De repositorydocumenten noemen de officiële M-VAVE SDK `m-vave/fm1_open`, de FM-1-emulator en RemoteFM1. De huidige status is documentair/onderzoeksmatig; er is in deze review geen SDK-build of hardwaretest uitgevoerd.

Volgorde:

1. **SDK-bron en buildketen vastleggen.** Controleer SDK-versie/commit, toolchain, buildinstructies, linker-/memoryconfiguratie en exacte licentievoorwaarden.
2. **C-engine host-build valideren.** Voer de bestaande `engine-c`-tests uit en registreer compiler, flags, sanitizers en resultaten.
3. **Realtime-geschiktheid auditen.** Geen heapallocaties, blokkeringen of onveilige locks in de audio-callback; bepaal worst-case werk voor 44,1 kHz/128 frames. Hostmetingen zijn geen SoC-bewijs.
4. **SDK-adapter als afzonderlijke laag ontwerpen.** Audio callback, control-task, toets-/encoder-/knopinput, display-output en interne opslag mogen geen SDK-specifieke aannames in de M55-core introduceren.
5. **WASM/emulator vóór hardware.** Een geslaagde WASM-build of emulatorrun is nuttige tussenvalidatie, maar geen bewijs van een echte FM-1-target-build.
6. **Target-build en herstelgate.** Geen flashpoging voordat stock-back-up, herstelpakket en herstelprocedure aantoonbaar beschikbaar en getest zijn.

## 6. Licentie- en provenancewaarschuwingen

Gemini onderschrijft dat licentiegrenzen en oorspronkelijke player-HTML-provenance bewaakt moeten blijven. De huidige repository bevat echter nog een expliciete licentiebeslissing als open eigenaarspunt in `docs/OVERDRACHT_2026-12-17_LICENTIE.md`.

Daarom:

- Voeg geen `LICENSE`-bestand toe en verander geen projectlicentie zonder besluit van de eigenaar.
- Kopieer geen GPL-3.0-only RemoteFM1-onderdelen in een anders gelicentieerde core.
- Behoud headers en notices van alle overgenomen bestanden.
- Controleer de licentie van SDK-appcode, binaire SDK-engine en eventuele linking-exceptions afzonderlijk; neem niet aan dat één licentietabel alle componenten dekt.
- Behoud `reference/original/fm1-system55-webplayer.original.html` als provenance-referentie totdat de herkomst is opgehelderd.
- Geen gearchiveerde v0.8-UI-code importeren op basis van deze review.

## 7. Correcties die in bestaande documentatie nodig zijn

De volgende documentatiepunten zijn vastgesteld bij het lezen van de huidige `main`-branch:

- `README.md`, `HANDOVER.md` en `ROADMAP.md` beschrijven `engine-c/` als firmwaregerichte C-engine en `dsp-c/` als bevroren referentie.
- `engine-c/README.md` bevestigt die scheiding en noemt nog ontbrekende libm-vervangers, C-transport, SDK-integratie en SoC-metingen.
- `docs/FIRMWARE_ROADMAP.md` bevat oudere tekst die `dsp-c/m55_dsp.c` als enginebasis noemt en spreekt over portering van JS-extra's die inmiddels in `engine-c/` staan. Deze roadmap is dus niet volledig synchroon met `ROADMAP.md` en `engine-c/README.md`.
- `docs/FIRMWARE_FEASIBILITY.md` meldt dat SDK-build en hardware nog niet zijn uitgevoerd.
- `docs/REMOTEFM1_REUSE.md` meldt dat FM1VST `fm1core.h` en de ABI-adapter nog gelezen/ontworpen moeten worden; RemoteFM1-hardwaregedrag is niet getest.

Aanbevolen documentatieactie in een volgende kleine PR: herzie `docs/FIRMWARE_ROADMAP.md` zodat deze expliciet verwijst naar `engine-c/`, de bevroren status van `dsp-c/`, de huidige B4–B7-taken uit `ROADMAP.md`, en de open SDK/licentie-/herstelvoorwaarden. Geen implementatieclaim toevoegen zonder nieuwe test.

## 8. Niet overnemen als bewezen feit

De volgende onderdelen uit Gemini's rapport blijven onbevestigd in de live code:

- Dat de huidige productie-implementatie van `step()` dezelfde STOP- of all-SKIP-fouten bevat als het inline prototype.
- Dat de huidige productievalidator dezelfde 962- of NaN-gaten bevat.
- Dat de huidige productie-961-converter geen timing/hysterese heeft.
- Dat alle featurematrixstatussen uit Gemini's rapport overeenkomen met de actuele repository.
- Dat historische testresultaten nog reproduceerbaar zijn.

Deze punten vereisen inspectie van de actuele bestanden en/of uitvoering van de relevante tests.

## 9. Werkafspraken voor Claude, Gemini en ChatGPT

- Houd firmwarewerk als hoofdspoor.
- Maak kleine, reviewbare PR's; geen brede refactor.
- Laat Claude's parallelle wijzigingen ongemoeid totdat de branchstatus en diffs zijn vergeleken.
- Voeg Gemini's rapport toe als onafhankelijke reviewbron, niet als gezaghebbende broncode-audit.
- Geen wijzigingen aan `dsp-c/`, `engine-c/`, de 13 patches of licenties zonder aparte opdracht en passende tests.
- Geen PR merge, branch verwijderen of firmware flashen zonder expliciete toestemming van de eigenaar.
- Rapporteer in het Nederlands met exacte paden, commits, commando's en bewijsstatus.

## 10. Status van deze bijdrage

Dit document legt Gemini's bruikbare reviewpunten en hun firmware-impact vast. Het is geen codefix, geen testresultaat en geen firmwarebuild.

**Uitgevoerd:** live `main`-branch en relevante documentatie gelezen; Gemini-rapport getrieerd; aparte documentatiebranch aangemaakt.

**Niet uitgevoerd:** Node.js-tests, C-tests, WASM-build, SDK-build, emulatorrun, hardwaretest, flash/hersteltest.

**Volgende voorgestelde stap:** synchroniseer `docs/FIRMWARE_ROADMAP.md` met de actuele `engine-c/`-architectuur in een afzonderlijke documentatie-PR, nadat Claude's parallelle wijzigingen zijn vergeleken.
