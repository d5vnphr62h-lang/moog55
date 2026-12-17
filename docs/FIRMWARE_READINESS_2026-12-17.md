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
- De System 55-modulegraph-slice (prioriteit A uit PR #30) is niet geïmplementeerd.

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

PR #18 en #19 blijven open; hun documentatie is niet automatisch onderdeel van `main`. PR #20–#35 zijn afzonderlijke voorstellen/werkbranches en zijn niet door deze documentatiecommit samengevoegd. PR #30 blijft de inhoudelijke opdracht voor de webplayer-vertical-slice, maar de daarin opgenomen oude instructie om uitsluitend op een feature branch te werken is ingehaald door de latere expliciete opdracht van de eigenaar om geselecteerde, veilige documentatie rechtstreeks op `main` vast te leggen.

Er is geen PR gemerged, geen bestaande branch herschreven en geen firmware geflasht.

## 7. Aanbevolen technische volgorde

1. Onafhankelijke herschrijving van `web/index.html` en `web/style.css`, met behoud van het bestaande DOM-/UI-contract; daarna browserregressietests.
2. Werkelijke System 55-webplayer vertical slice: patch JSON, rendergraph, LCD en kabelweergave moeten één bron van waarheid delen.
3. Pas daarna de fm1-base hostsimulatorbuild uitvoeren in een expliciet toegestane, geïsoleerde buildomgeving; leg BSP-SHA en toolchain vast.
4. Bouw pas daarna een lege FM-1-app en vervolgens de M55-adapter; geen flash zonder aparte toestemming, stock-back-up en bewezen herstelpad.

**Geen build- of hardwaretestresultaat wordt geclaimd in dit rapport.**
