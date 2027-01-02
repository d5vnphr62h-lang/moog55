# ADR-XXX: M55 Validator Framework als releasekritische kernvoorziening

- **Status:** Voorgesteld (Control Room → integratiebranch; nog niet verplicht op main)
- **Datum:** 2 januari 2027

## Context

Firmware, WebPlayer en patchbibliotheek (factory bank, Inspired by-presets en song-patches) raken steeds nauwer verweven. Een patch kan geldige JSON zijn, maar toch semantisch verkeerd gerouteerd zijn of anders reageren in de firmware dan in de WebPlayer.

## Besluit

Het M55 Validator Framework wordt verheven tot een releasekritische kernvoorziening met vijf controlelagen. De reproduceerbare JS/Tier P-validator (PR #237) vormt de integratiebasis; de experimentele C-validator blijft expliciet gescheiden totdat alle aborts/crashes zijn opgelost zonder assertions te verzwakken.

## 1. De vijf lagen en eigenaarschap

| Laag | Scope | Primair eigenaar | Blokkerend op main (na acceptatie)? |
|---|---|---|---|
| 1. Schema | JSON-structuur (schemaVersion: 1), verplichte velden, LCD-lengte, waardebereiken | Patch Library / Tooling | Ja (ERROR) |
| 2. Patchsemantiek | Modules, kabels (SRC_MAP/DST_MAP), max. kabelcount, CV-routing | DSP / Firmware-architectuur | Ja (ERROR) |
| 3. Muzikale structuur | 16-staps patterns, Moog 960-configuratie, BPM, timing, song-arrangementen | Sound Design / Patch Library | Gemengd (ERROR + WARN) |
| 4. Runtime-pariteit | Gelijke patchbetekenis en gedrag tussen firmware (dsp-c/) en WebPlayer (web/model.js) | Firmware + WebPlayer | Ja (ERROR) |
| 5. Release-integriteit | Factory bank, migraties, persistentie, pakketinhoud en daadwerkelijke CI-aanroep | Release / CI | Ja (ERROR) |

## 2. Severity-contract: ERROR vs. WARN vs. INFO

- **ERROR (blokkerend):** Technisch ongeldige staat, gebroken contract of pariteitsverschil. Mag niet ongemerkt door de release-gate.
- **WARN (niet-blokkerend):** Muzikaal of structureel ongebruikelijk, maar technisch uitvoerbaar. Mag experimentele patches nooit automatisch afkeuren.
- **INFO (loggen):** Metadata, statistieken of suggesties (bijv. legacy-notitie of optimalisatietip).

### Concrete regels per laag

#### Laag 1 — Schema

- **ERROR:** Ontbrekend schemaVersion: 1, ontbrekende verplichte velden (patchName, macros, patterns, engine), macros.length !== 4 of macro buiten [0.0, 1.0], patternsCount !== 16 of onjuiste patterns-lengte, ongeldige JSON/types, patchName langer dan het LCD-limiet (15 tekens in contract).
- **WARN:** Ontbrekend optioneel veld zoals linkedRef of macroLabels niet beschrijvend.

#### Laag 2 — Patchsemantiek

- **ERROR:** Onbekende module/source/destination buiten SRC_MAP/DST_MAP, meer dan 12 patchkabels, zelf-referentiële of fysiek ongeldige verbinding, Moog 960 geconfigureerd zonder vereiste CV-/gate-routing.
- **WARN:** Ongebruikte module of losse kabel zonder hoorbaar effect, dubbele/overlappende modulatie op dezelfde bestemming.

#### Laag 3 — Muzikale structuur

- **ERROR:** Ongeldige step-index (buiten 1–16), gate niet 0/1, MIDI-note buiten toegestaan bereik, accent buiten [0.0, 1.0], corrupte sceneChain-verwijzing naar een niet-bestaande patchName.
- **WARN:** Alle 16 gates op 0 (stille patch), extreme BPM-waarden, ongebruikelijke stemvoering of extreme detune/drive-instellingen (bewuste artistieke keuze mogelijk).

#### Laag 4 — Runtime-pariteit

- **ERROR:** Verschil tussen model.validate() (headless JS) en C-contract/DSP-interpretatie voor hetzelfde patchbestand, afwijkende macro-mapping of defaultwaarden tussen firmware en WebPlayer.
- **WARN:** Kleine floating-point afrondingsverschillen binnen vastgestelde tolerantie.

#### Laag 5 — Release-integriteit

- **ERROR:** Dubbele patchName-ID's in de factory bank, gebroken migratie van oudere schemaVersion, release-script (tests/run_all.sh) roept de validator niet daadwerkelijk aan of slikt exit-codes in.
- **WARN:** Ongebruikte experimentele/draft-patches buiten de factory bank.

## 3. Promotie- en acceptatievoorwaarden naar main

1. **Integratiebasis:** Tier P / JS-validator uit PR #237 blijft reproduceerbaar groen.
2. **Batchdekking:** Alle patchkandidaten uit PR #228 en PR #232 worden door de validator gehaald.
3. **C-validator:** Alle aborts/crashes zijn onderzocht en opgelost zonder assertions af te zwakken (pas daarna eventuele promotie naar verplichte gate).
4. **Pariteit:** Aantoonbare firmware/WebPlayer-pariteit op de relevante patchcontracten (headless, los van WebKit/DOM-smoke).
5. **Echte gate-koppeling:** De release-gate roept de validator aantoonbaar aan en propageert ERROR-exitcodes.
6. **Documentatie:** Blokkerende regels (ERROR) en waarschuwingen (WARN/INFO) staan expliciet vastgelegd.

## Governance

PR #237, #228 en #232 worden niet automatisch gemerged. Promotie naar main blijft een afzonderlijk, controleerbaar besluit na het afvinken van alle zes voorwaarden.

---

**Control Room handover:** Deze ADR is opgeslagen als voorgesteld architectuurbesluit. De concrete schema- en grenswaarden moeten bij implementatie nog tegen de actuele firmware- en WebPlayer-contracten worden geverifieerd; deze vastlegging wijzigt geen code, patchdata, PR-status of main.
