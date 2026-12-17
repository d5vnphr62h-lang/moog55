# Firmware readiness en licentiecontrole — maintainer review

**Datum:** 2026-12-17  
**Bron:** Claude-branch `claude/firmware-readiness-licence-2026-12-17`, commit `b14882be6e13c38ce93eb5807d9dc238bb455330`  
**Status:** documentatiecontrole; geen firmwarebuild, targetbuild of hardwaretest door deze review uitgevoerd.

## 1. Samenvatting

Claude heeft twee documentbestanden aangeleverd op een afzonderlijke branch. De bevindingen zijn bruikbaar als firmware-readiness-inventarisatie. Ze zijn nu als documentatie vastgelegd op `main`; de oorspronkelijke branch en de open PR's zijn niet gewijzigd.

Belangrijkste conclusies:

- **MPL-2.0 blijft de gekozen licentie voor nieuwe, eigen M55-code**, in lijn met de licentiekoers die in PR #18 is voorgesteld.
- **De root-`LICENSE` blijft geblokkeerd.** De herkomst/rechten van de oorspronkelijke FM-1-webplayer en de daarvan afgeleide HTML/CSS zijn niet afdoende vastgesteld.
- **De firmware-hostsimulator is niet gebouwd.** De Claude-notitie vermeldt expliciet dat de buildpoging door een veiligheidscontrole werd tegengehouden en niet op een andere manier is herhaald.
- **Er is geen FM-1-firmware-artifact en geen fysieke hardwarevalidatie.**
- **Eerste System 55-module-integratie is samengevoegd in PR #37**: de 984-sommodule en 902-VCA zijn aangesloten op de C-renderroute; een afzonderlijke 911-contourprimitive bestaat nu in C en JS. Dit is nog geen volledige modulegraph: 911 is nog niet op de stemmen aangesloten en EG-A/EG-B-routing ontbreekt.

## 2. Firmwarebasis en contract — brongelezen, niet gebouwd

Claude rapporteert de volgende vastgepinde upstreamgegevens:

- `charlesvestal/fm1-base`: HEAD `fd959f2795cdd5a65d9ea2f7b1838d7a1acc3810`.
- De BSP-submodule is `hugelton/felucca-bsp`; de exacte submodule-SHA is in het rapport nog niet vastgesteld.
- De gerapporteerde app-interface bevat `app_init`, `app_render(int32_t *lr, uint32_t n, uint32_t master_q12)`, `app_panic`, UI-hooks en inputfuncties.
- Het gerapporteerde template gebruikt `APP_BLOCK 256u`; de uitvoer wordt als 24-bit audio in `int32_t` beschreven.
- De hostsimulatorinstructies zijn uit upstreamdocumentatie gelezen, maar de opdracht `tools/build.py template --host` en de daaropvolgende simulatorrun zijn **niet uitgevoerd**.

Deze gegevens zijn dus **broninspectie**, geen buildbewijs. De BSP-SHA, toolchainversie, buildomgeving, geheugenmarges, audio-ISR-gedrag en daadwerkelijke hostsimulatoruitvoer blijven open verificatiepunten. De 256-frameclaim mag niet worden veralgemeniseerd naar de officiële M-VAVE SDK; dat is een afzonderlijke firmwarebasis met een eigen contract.

## 3. Licentie — besluit en grenzen

### Besluit

Voor nieuwe, eigen M55-code blijft **MPL-2.0** de aangewezen projectlicentie. Dat sluit aan bij de in PR #18 vastgelegde beleidsrichting en bij de in Claude's rapport gelezen fm1-base-voorwaarden voor eigen applicatiebestanden.

### Hergebruik

- Behandel fm1-base en de BSP als afzonderlijke upstreamcomponenten met hun eigen licentie- en noticeverplichtingen; pin ook de BSP-submodule exact voordat een build reproduceerbaar wordt genoemd.
- RemoteFM1-code mag niet als één homogeen gelicentieerd pakket worden beschouwd. Alleen bestanden die de upstream-licentiedocumentatie expliciet onder MPL-2.0 plaatst, op een geschikte gepinde commit, komen voor MPL-hergebruik in aanmerking.
- GPL-3.0-only RemoteFM1-bestanden blijven buiten de MPL-core.
- Ableton Link blijft uitgesloten van de gekozen MPL-firmware-route.
- De licentiecompatibiliteitsopmerking over JieLi-binaire Bluetooth/Wi-Fi-bibliotheken is een belangrijke technische/juridische reden om GPL-linking niet te veronderstellen. Dit document doet geen zelfstandige juridische garantie over de voorwaarden van die binaries; controleer de exacte distributievoorwaarden vóór integratie.

### Root-LICENSE en SPDX

Er wordt **geen** root-`LICENSE` en geen SPDX-kop toegevoegd zolang de UI-provenance niet is opgelost. Dat is geen afwijzing van MPL-2.0 als projectkeuze; het is een blokkade op het claimen van rechten over code waarvan de herkomst nog niet is aangetoond.

## 4. Besluit over het oorspronkelijke UI-bestand

Ik vul geen auteurs- of toestemmingsverklaring namens de eigenaar in. De oorspronkelijke referentie staat zonder expliciete licentievermelding in de repository. De Claude-notitie meldt dat `web/index.html` en `web/style.css` daar letterlijk van zijn afgeleid.

**Gekozen veilige route: schrijf `web/index.html` en `web/style.css` opnieuw, onafhankelijk van de oorspronkelijke broncode.** Gebruik uitsluitend de functionele en visuele eisen als specificatie: FM-1-landscape-indeling, 27 toetsen, bedieningselementen, 240×240-display, bestaande DOM-contracten en de huidige M55-bediening. Kopieer geen broncode of unieke expressieve vormgeving uit het niet-gelicentieerde origineel.

De oorspronkelijke HTML in `reference/original/` blijft een historisch referentieartefact en wordt niet onder MPL-2.0 geplaatst of opnieuw gedistribueerd als onderdeel van de MPL-core. De herschreven UI moet apart worden getest op behoud van alle door `web/*.js` gebruikte IDs/classes, responsief gedrag en de bestaande 13 patches. Pas nadat de vervangende bestanden onafhankelijk zijn geschreven en gecontroleerd, kan hun eigen licentie/provenance worden vastgelegd. De root-`LICENSE` blijft tot dat moment uitgesteld.

## 5. Correctie op statusclaims

De volgende onderscheidingen moeten in alle projectstatussen behouden blijven:

| Onderwerp | Correcte status |
|---|---|
| fm1-base API en callbackcontract | In upstreambron gelezen |
| `APP_BLOCK 256` | In templatebron gelezen; niet via build bevestigd |
| fm1-base hostsimulator | Niet gebouwd |
| Firmware-artifact | Niet gebouwd / niet aangetoond |
| FM-1 hardware | Niet getest |
| MPL-2.0 voor eigen M55-code | Projectkeuze; root-LICENSE nog niet geplaatst |
| UI-provenance | Onopgelost; herschrijving gekozen |
| System 55 modulegraph vertical slice | Niet geïmplementeerd |

## 6. Relatie met bestaande PR's

- **PR #37** is samengevoegd naar `main` als commit `eb4a4ee69bcde05ec13d04092bf078d8e4eda178`: 984 mixer, 902 VCA en 911-contourprimitive met reviewfixes.
- **PR #41** is samengevoegd naar `main` als commit `1a475f30498592ddef7cb7785a8d27bf0a95cb9a`: MIDI-learn-safety, HTML escaping, safe MIDI output, optionele MIDI OUT voor virtuele toetsen en sequencer/arp, Note Channel en All Notes Off.
- **PR #42** is samengevoegd naar `main` als commit `9669ed8b2dbd95847d59b11cc019b4584d0ce7bc`: expliciete input/output-poortselectie, STOCK MIDI standaardprofiel, RemoteFM1 opt-in, V16 key-LED mirror en Android USB/BLE-testdocumentatie.
- **PR #38** blijft de historische Claude/maintainer-transportbranch en wordt niet rechtstreeks gemerged: ze bevat oudere UI-/DSP-snapshots en is achtergelopen. De relevante code en documentatie zijn gecontroleerd en overgezet naar PR #42; de latere post-merge hardening wordt in PR #43 aangeboden.
- **PR #43** (branch `fix/fm1-midi-note-routing-2026-12-17`) brengt aanvullende MIDI-safetyfixes over PR #42: FM-1-only MIDI OUT, captured output ID/channel per noot, testnoot met expliciete release, output reconnect cleanup en held-key LED-state routing. Deze PR moet eerst host-CI doorlopen voordat merge wordt overwogen.
- De oudere standalone-prototypes PR #26–#28 blijven gesloten als superseded; hun geschiedenis is behouden.
- PR #18/#19 blijven afzonderlijke licentie-/documentatievoorstellen; geen licentiewijziging is door PR #41/#42 gedaan.
- De bestaande GitHub Pages-workflow is ongewijzigd gebleven en de deployment na PR #42 is geslaagd. PR #43 verandert de Pages-URL niet; een eventuele merge publiceert via dezelfde bestaande target.

Er is geen firmware geflasht. De browser/MIDI-adapter is host-side code; dit is nog geen flashbare FM-1-firmware.

## 7. Aanbevolen technische volgorde

1. Onafhankelijke herschrijving van `web/index.html` en `web/style.css`, met behoud van het bestaande DOM-/UI-contract; daarna browserregressietests.
2. Integreer de 911-primitive in de productie-stemmen met twee onafhankelijke contourinstanties per stem: EG-A naar VCF_CUTOFF en EG-B naar VCA. Volg het compatibiliteits- en testplan in [911 EG-A/EG-B integration plan](911_EG_A_EG_B_INTEGRATION_PLAN.md). Houd oude patches standaard compatibel; voeg pas een schema-uitbreiding toe wanneer de C/JS-equivalentie en patchmigratie zijn getest. De huidige 911 is lineair en 911-geïnspireerd, geen historische RC-reproductie.
3. Maak een end-to-end modulegraph-vertical-slice waarin patch JSON, rendergraph, LCD en zichtbare kabels één bron van waarheid delen; behoud de bestaande 13 patches.
4. Voer de volledige repositorytest uit na integratie van de test-runnerfixes; leg de exacte omgeving en resultaten vast. Pas daarna de fm1-base hostsimulatorbuild uitvoeren in een expliciet toegestane, geïsoleerde buildomgeving; leg BSP-SHA en toolchain vast.
5. Bouw pas daarna een lege FM-1-app en vervolgens de M55-adapter; geen flash zonder aparte toestemming, stock-back-up en bewezen herstelpad.

**PR #37 is softwarematig samengevoegd, maar de fm1-base targetbuild, firmware-artifact, fysieke FM-1-test en luistervalidatie zijn niet uitgevoerd.**


## 8. Host CI status (2026-12-17)

- The repository workflow `.github/workflows/ci.yml` runs `sh tests/run_all.sh` on pushes to `main` and pull requests targeting `main`.
- PR #41 host CI passed on code head `67b8f9fd9bc5ffc28c2c71220b45b117bf803b1b`: standalone rebuild consistency and complete host test suite.
- PR #42 host CI passed on code head `f0e805d5a1ec838d6d41a3f957c2082b2445ae54`: standalone rebuild consistency and complete host test suite.
- PR #43 contains additional post-merge MIDI output routing hardening; its own latest Actions run must pass before merge.
- Pages deployment after PR #42 merge succeeded and continues to use the same project Pages target.

These are host-side C/JavaScript test results. They do not establish fm1-base target-build success, USB-C/BLE-MIDI compatibility on a physical FM-1, iOS Web MIDI support, or physical audio/MIDI operation.
