# Ontwerp: volledig vrij patchbare audioweg

**Status:** eigenaar heeft gekozen voor volledig vrije patching; ontwerpbesluit vastgelegd; geïsoleerde JS graph-validator/prototype toegevoegd; daadwerkelijke DSP-audio-integratie nog niet gestart  
**Datum:** 2026-12-23  
**Basis:** `main` op `1d26a9d`  
**Besluit:** geen genormaliseerde/verborgen standaardverbindingen. Alle audiowegen bestaan uitsluitend uit expliciete patchkabels.

## 1. Besluit en consequenties

De eigenaar kiest voor optie 2: de audioweg wordt volledig vrij patchbaar. De software mag dus niet stilzwijgend VCO's met de mixer, mixer met het filter of filter met de VCA verbinden.

- Een audio-ingang zonder kabel ontvangt geen signaal.
- Een audio-uitgang zonder verdere verbinding levert geen signaal aan de volgende module.
- Er is geen fallback-route, geen automatische normalisatie en geen onzichtbare standaardkabel.
- De actieve patch bepaalt de volledige signaalweg.
- Een patch die geluid moet produceren, bevat alle benodigde audiokabels expliciet in zijn patchdata.
- De gebruiker kan een andere volgorde en vertakking maken voor zover de aanwezige modulepoorten en signaalregels dat toestaan.

Dit is een bewuste ontwerpkeuze voor een modulaire synthesizer. Het voorkomt dat het kabinet een vrije patchomgeving lijkt, terwijl de engine in werkelijkheid een vaste interne audioweg blijft gebruiken.

**Gevolg voor bestaande patches:** de 13 beschermde fabriekspatches moeten een gecontroleerde migratie krijgen. Hun bestaande parameterwaarden en muzikale bedoeling blijven behouden; de benodigde audiokabels worden expliciet toegevoegd. Er mag geen stille automatische migratie in de renderlus plaatsvinden.

## 2. Huidige technische basis

Broninspectie van `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c`, `web/m55-worklet.js` en `web/model.js` laat het volgende zien:

- De engine heeft maximaal 8 stemmen en momenteel maximaal 12 kabels per patch.
- De C- en JS-engine ondersteunen al AUDIO-, CV-, GATE- en TRIGGER-kabeltypen, maar de audio-kabelbestemmingen zijn momenteel grotendeels modulatie-ingangen (zoals oscillator-FM, VCF-cutoff en VCA-gain).
- De bestaande audioproductie is intern vastgelegd: oscillator-/ruisbronnen worden gemengd, daarna door het filter en de VCA geleid.
- De 984-mixer, 904A-filter en 902-VCA zijn zichtbaar in het model, maar hebben nog geen volledige, vrij patchbare audio-ingangen en -uitgangen.
- De UI-modelregistratie en enginevalidatie gebruiken gedeelde bron-/bestemmingsidentiteiten; die moeten samen worden uitgebreid.
- C en JS hebben niet op alle punten dezelfde bestemmingstabel: de webversie bevat al PWM-bestemmingen die in de C-engine via PR #125 worden toegevoegd.

De huidige vaste audioweg is dus een engine-eigenschap en geen gevolg van de patchkabels die de gebruiker op het scherm ziet.

## 3. Doelarchitectuur: expliciete audiopoorten

### 3.1 Modulepoorten

Nieuwe audio-endpoints worden toegevoegd zonder bestaande numerieke bron-/bestemmings-ID's te hernummeren. Bestaande opgeslagen patch-ID's moeten stabiel blijven.

| Module | Audio-uitgangen | Audio-ingangen |
|---|---|---|
| 921B VCO 1, 2, 3 | afzonderlijke oscillatoruitgang per VCO | geen in deze fase |
| 903A Noise | ruisuitgang | geen in deze fase |
| 984 Mixer | MIX.OUT | MIX.IN1–IN4 (of een equivalent vastgelegd aantal kanalen) |
| 904A VCF | VCF.OUT | VCF.IN |
| 902 VCA | VCA.OUT | VCA.IN |
| Output | — | OUT.IN |

De exacte endpoint-ID's en het aantal mixerkanalen worden in de implementatiefase als append-only enums en één gedeelde poortregistratie vastgelegd. De tabel hierboven is het functionele contract, geen reeds bestaande code.

### 3.2 Geen verborgen normalisatie

De volgende routes zijn voorbeelden van expliciete patchkabels die een gebruiker of preset moet opslaan:

`VCO1.OUT -> MIX.IN1`  
`VCO2.OUT -> MIX.IN2`  
`VCO3.OUT -> MIX.IN3`  
`NOISE.OUT -> MIX.IN4`  
`MIX.OUT -> VCF.IN`  
`VCF.OUT -> VCA.IN`  
`VCA.OUT -> OUT.IN`

Deze verbindingen zijn voorbeelden, geen automatische defaults. Een patch kan bijvoorbeeld VCO1 rechtstreeks naar VCA.IN sturen en daarmee mixer en filter overslaan, of meerdere bronnen op verschillende mixerkanalen aansluiten.

Een module zonder inkomende audiokabel krijgt geen impliciet signaal. De UI mag geen fictieve kabel tekenen en de engine mag geen verborgen verbinding uitvoeren.

### 3.3 Mixgedrag en niveaus

- Meerdere kabels naar eenzelfde audio-ingang worden alleen toegestaan als de poortdefinitie expliciet summing toestaat.
- Mixerkanalen zijn afzonderlijke ingangen met eigen niveauregeling; de bestaande oscillator-levels mogen niet ongemerkt een tweede, verborgen mixer vormen.
- Elke kabel bewaart signaaltype en amount/gain.
- Interne sommen en module-uitgangen krijgen expliciete headroom-, finite-value- en clippingregels. De gekozen grenzen moeten uit tests en gain-staging volgen; ze worden niet op basis van een willekeurige constante gekozen.
- Na iedere module geldt dezelfde afgesproken numerieke behandeling in C en JS.

### 3.4 Polyfonie en signaalverwerking

De huidige engine is achtstemmig en heeft stemgebonden oscillator-, filter- en VCA-toestand. De eerste implementatie houdt de audio-patchgraph daarom per stem, zodat noten niet onbedoeld in één globale audiostroom worden samengevoegd en de bestaande polyfone voice ownership intact blijft.

De architectuur moet de mogelijkheid openlaten voor later expliciet globale/monofone modules, maar mag die niet stilzwijgend introduceren. De scope van iedere poort (per voice of global) wordt onderdeel van de poortdefinitie en van de tests.

### 3.5 Topologie en feedback

De eerste veilige implementatiefase gebruikt een gevalideerde acyclische audiograph:
- De patchvalidator bouwt of valideert de topologische verwerkingsvolgorde wanneer een patch wordt geactiveerd, niet in de sample-renderlus.
- Directe cycli worden afgewezen met een begrijpelijke foutmelding.
- De audio-thread sorteert niet dynamisch en alloceert geen geheugen.
- Er wordt geen verborgen één-samplevertraging toegevoegd om een ongeldige cyclus toch te laten werken.

Echte feedback wordt een afzonderlijke latere functie met een expliciete delay/feedbackmodule of expliciet vertraagde verbinding, eigen gain-limieten, stabiliteitstests en C/JS-pariteit. Daarmee kan feedback bewust worden gepatcht in plaats van per ongeluk door een cyclus te ontstaan.

## 4. Patchdata en migratie van de fabriekspatches

### 4.1 Beschermde slots

De bestaande 13 fabriekspatches blijven beschermd:
- hun slotnummers en namen blijven behouden;
- de bestaande parameterwaarden worden niet stilzwijgend herschreven;
- gebruikers kunnen de fabriekssloten niet overschrijven;
- omzetting gebeurt als gecontroleerde, reviewbare patchdata-migratie.

### 4.2 Migratieprocedure

1. Leg voor elk van de 13 patches de huidige JSON/patchdata, parameters, kabels, buildidentiteit en referentie-uitvoer vast.
2. Maak een afzonderlijke migratiefixture per patch; verander de originele bestanden niet in-place tijdens de analyse.
3. Voeg uitsluitend expliciete AUDIO-kabels toe die nodig zijn om de oorspronkelijke bedoelde signaalweg te reproduceren.
4. Behoud alle bestaande CV/GATE/TRIGGER-kabels en parameterwaarden, tenzij een afzonderlijk onderbouwde compatibiliteitscorrectie nodig blijkt.
5. Render oud en gemigreerd met dezelfde sample rate, eventreeks, patchparameters en enginecommit.
6. Vergelijk sample-traces en samenvattende metrics. Verschillen buiten vooraf vastgelegde toleranties blokkeren de migratie.
7. Leg per patch de oude en nieuwe fixture, hash, kabeldelta, testresultaat en reviewer vast.
8. Neem de gemigreerde patchdata pas op in de beschermde fabriekspatchset na expliciete review. Geen merge of flash als onderdeel van deze ontwerpfase.

### 4.3 Versiebeheer en achterwaartse compatibiliteit

Patchdata krijgt een expliciete schema-/formatversie. De loader mag een oud patchformaat niet interpreteren alsof het al een volledig vrije audiograph bevat.

Een migrator zet oude fabrieksdata één keer om naar een nieuw, expliciet patchformaat. Het resultaat wordt opgeslagen en geversioneerd; de audio-thread voert nooit migratielogica uit. Onbekende versies, ontbrekende endpoints, dubbele/conflicterende kabels en ongeldige signaaltypen worden veilig geweigerd of als onbruikbare patch gemarkeerd, niet stilzwijgend gerepareerd.

## 5. C/JavaScript-pariteit en runtime-eisen

C is de firmware-/hostreferentie; de JavaScript AudioWorklet moet dezelfde patchsemantiek uitvoeren.

- Eén gedeeld, gedocumenteerd endpointcontract met append-only IDs.
- Dezelfde signaaltypecompatibiliteit, summing, gain, clipping en feedbackregels.
- Dezelfde per-voice/global scope van iedere modulepoort.
- Dezelfde patchvalidatie en foutcondities.
- Geen heapallocatie, sortering of dynamische graph-opbouw in de audio callback.
- Patchvalidatie en topologische planning gebeuren bij patchwissel buiten de realtime renderlus.
- Standalone `dist/m55-pocket.html` wordt na iedere relevante webbronwijziging opnieuw gebouwd en op drift gecontroleerd.
- Bestaande patch-/cablemodeltests blijven verplicht.

## 6. Geordende uitvoering

| Fase | Werk | Acceptatiebewijs |
|---|---|---|
| 0 | Afhankelijkheden vaststellen; PR #125 PWM C/JS parity beoordelen en de integratiebasis kiezen | Exacte commitbasis; C en JS endpoint-ID's afgestemd |
| 1 | Baseline vastleggen voor alle 13 beschermde patches | Patchfixtures, hashes, rendertraces en enginecommit per patch |
| 2 | Patchschema vNext en append-only audio-endpoints ontwerpen | Schema-contract, poortregister en migratietests |
| 3 | C-engine: audio-ingangen/-uitgangen en expliciete graph-rendering | C-contracttests, graph-validatie, sanitizer-tests |
| 4 | JS AudioWorklet: dezelfde graph-semantiek | JS-contracttests en C/JS parity op vaste fixtures |
| 5 | Migratie van de 13 fabriekspatches | Per patch tracevergelijking binnen vooraf vastgelegde toleranties |
| 6 | Kabinet, patch-editor en 240×240-bediening | Alleen echte engine-endpoints zichtbaar; kabels bewerken, verwijderen en valideren |
| 7 | RAM-, CPU- en realtime-audit | `sizeof`-metingen, worst-case kabel/voice benchmark, target-budget en audio-thread audit |
| 8 | Afzonderlijke hardwarevalidatie | FM-1 testlog; geen hosttest als vervanging voor hardwarebewijs |

**Afhankelijkheid PR #125:** de C-engine op de gekozen integratiebasis moet dezelfde PWM-bestemmingen bevatten als JS. De PR #125/#128/#129-status moet vóór implementatie opnieuw op exact commitniveau worden gecontroleerd. Dit ontwerp wijzigt die PR's niet en veronderstelt niet dat ze gemerged zijn.

## 7. Verplichte testmatrix

### Patchgraph en poorten
1. Een patch zonder audioverbindingen produceert geen oscillator-/noise-audio aan OUT.
2. Een volledig expliciete VCO → MIX → VCF → VCA → OUT-route produceert audio.
3. VCO → VCA → OUT omzeilt MIX en VCF aantoonbaar.
4. NOISE → VCA → OUT omzeilt VCF aantoonbaar.
5. Meerdere mixerkanalen sommeren volgens de gespecificeerde gainregels.
6. Onbekende endpoint-ID's, ongeldige signaaltypen, ongeldige poortscope en overcapaciteit worden geweigerd.
7. Directe cycli worden afgewezen; een toekomstige expliciete delay/feedbackmodule wordt afzonderlijk getest.
8. Patchwissel tijdens actieve noten veroorzaakt geen stale graph, use-after-free, audio-threadallocatie of stuck note.

### Numeriek en realtime
9. C en JS leveren binnen de vooraf bepaalde tolerantie dezelfde trace voor iedere fixture.
10. Alle sommen en module-uitgangen blijven finite bij grenswaarden en ongeldige invoer.
11. Worst-case CPU wordt gemeten bij 8 stemmen en maximale toegestane audiokabels.
12. RAM wordt gemeten op basis van de werkelijke `m55_patch_t`, patch queue, graph-planning buffers en voice-state; geen ongefundeerde aanname dat 24 kabels binnen budget passen.
13. ASan/UBSan en relevante concurrency-tests slagen; de audio-thread blijft heapvrij.

### Fabriekspatches
14. Alle 13 beschermde patches worden expliciet gemigreerd.
15. Oude versus nieuwe traces worden per patch vergeleken met vastgelegde testinput.
16. Patchnamen, slots, parameters, presetselectie en schrijfbeveiliging blijven intact.
17. Een migratie die niet aan de acceptatiecriteria voldoet, wordt niet opgenomen.

## 8. Buiten scope van de eerste implementatie

- Nieuwe historische modules die nog niet in de engine bestaan, waaronder 904B, 914, 911A, 961 en 962.
- Een tweede oscillatorbank, extra VCA's of extra filters.
- Impliciete of automatische feedback.
- Een globale/monofone routingmodus naast de huidige polyfone voice-architectuur.
- Hardwareflash, firmwaredeployment, factory-slot overschrijving of licentiewijzigingen.

Deze modules kunnen later als afzonderlijke uitbreidingen worden toegevoegd, met eigen modulecontracten en paritytests.

## 9. Governance en stopcriteria

- De PR bevat inmiddels een geïsoleerde JS graph-validator/planner en tests; de DSP-engine en de daadwerkelijke audio-renderweg zijn nog niet gewijzigd.
- Geen merge, geen wijziging aan `main`, geen firmwareflash en geen deployment.
- PR #125, #128 en #129 blijven onaangeroerd.
- De beschermde fabriekspatches blijven onaangeroerd totdat de migratie expliciet is gereviewd.
- `dsp-c/` blijft bevroren als v0.3.1-referentie.
- Als de RAM-/CPU-budgetten of C/JS-pariteit niet aantoonbaar gehaald worden, stopt de implementatie vóór hardwarewerk.
- Alle acceptatieclaims moeten verwijzen naar exacte commits, testcommando's en resultaten.

## 10. Besluitlog

**2026-12-23 — Eigenaar kiest optie 2: volledig vrij patchen.**  
De eerder voorgestelde genormaliseerde standaardverbindingen zijn afgewezen. De 13 beschermde fabriekspatches worden gecontroleerd omgezet naar expliciete audiokabels. Een patch zonder kabels krijgt geen verborgen standaardgeluidsweg.


## 11. Externe technische audit — 2026-12-23

De onafhankelijke Gemini-review is vastgelegd in
`docs/audits/GEMINI_OPTION2_TECHNICAL_AUDIT_2026-12-23.md`.

Het oordeel is GO voor de Optie 2-architectuur en verdere contractuitwerking, maar NO-GO voor DSP-vervanging en hardwareclaims. Vóór de echte renderer worden vier contracten expliciet bevroren:

1. fan-in/summing per inputpoort;
2. gain staging, headroom en clipping;
3. per-voice versus global scope;
4. kabelcapaciteit en de tel-/geheugenregels.

Aanvullend:
- module-level cycle detection is voor v1 een mogelijke conservatieve keuze, maar moet als beperking in het foutcontract staan;
- parallelle kabels tussen dezelfde modules naar verschillende poorten zijn toegestaan en krijgen een expliciete regressietest;
- C en JS gebruiken dezelfde numerieke module-ID tie-breaker;
- C11-planning gebruikt caller-owned workspace en geen heap;
- alle 13 fabriekspatches vereisen per-slot trace-/metricbewijs vóór migratieacceptatie;
- fysieke FM-1-go vereist een officiële targetbuild en targetmetingen.

Dit zijn auditbevindingen en aanbevelingen. De genoemde productregels zijn nog geen eigenaar-goedgekeurde implementatiebesluiten. De echte DSP-rendergraph blijft buiten scope totdat de P0-contracten zijn vastgesteld.


## 12. Owner-approved patchgraph contract v1.1 — 2026-12-23

The owner-approved, normative validator/planner contract is now maintained in
`docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`. It supersedes the earlier
"not yet owner-approved" wording in the external-audit summary above for the
following decisions:

- per-destination `maxFanIn` / `allowSumming` with `ERR_FANIN_LIMIT`;
- mandatory `maxCables`, frozen at `M55_MAX_CABLES = 12` per complete patch;
- topology-only planned edges with original `cableIndex`; disabled edges omitted,
  zero-amount edges retained;
- explicit PER_VOICE/GLOBAL scope and registry-declared `VOICE_SUM`;
- structured invalid-options handling;
- numeric uint16 `moduleId` tie-breaking in Kahn's algorithm;
- shared JSON fixtures for JavaScript and C11, with DSP integration tests kept separate.

The implementation is in progress on this Draft PR branch. The JS validator,
shared fixture suite and C11 planner are not yet claimed as passing until the
corresponding local/CI test results are recorded. The planner remains separate
from the actual DSP render path.


## 13. Production PatchGraph runtime integration proposal — 2026-12-23

The next implementation layer is specified in
`docs/architecture/PATCHGRAPH_RUNTIME_INTEGRATION_PROPOSAL_2026-12-23.md`.
This is a proposal only: it records the current fixed-path source findings, typed
endpoint adapter, per-voice/global scope, control-thread graph compilation,
immutable plan ownership, explicit mixer-channel semantics, factory migration
strategy and required production render gates. Its R-01 through R-05 choices
remain proposals pending owner approval. No production DSP source or factory
preset was changed by this documentation step.
