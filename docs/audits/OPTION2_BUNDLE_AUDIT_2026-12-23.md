# Onafhankelijke audit — M55 optie 2 auditpakket

**Datum:** 2026-12-23  
**Repository:** `d5vnphr62h-lang/moog55`  
**PR:** [#134](https://github.com/d5vnphr62h-lang/moog55/pull/134)  
**Geaudite branch-head:** `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`  
**Base:** `main` op `1d26a9df839d86fc3f7d576098d504b62ca99c76`  
**Bronpakket:** door de gebruiker geüploade `M55_Option2_Gemini_Audit(1).zip`

## 1. Oordeel in het kort

**Voorlopig oordeel: bruikbaar ontwerp- en prototypepakket; nog niet geschikt als implementatiecontract voor de echte audio-rendergraph.**

De ZIP is structureel intact. De drie meegeleverde codebestanden zijn byte-identiek aan de bijbehorende bestanden op de geaudite PR-head (Git blob-SHA's hieronder). De negen graph-tests slagen lokaal. De GitHub-hostvalidatie op dezelfde PR-head is eveneens geslaagd.

De kernbeslissing — de gebruiker legt zelf de audiokabels en die kabels bepalen de echte audioweg; geen verborgen default- of normalisatiepad — is helder beschreven. De huidige code implementeert die audioweg echter nog niet. Ze valideert en sorteert alleen een abstracte modulegraph.

**Geen merge, main-wijziging, firmwareflash of hardwaredeployment is uitgevoerd.** Alleen deze auditdocumentatie en feitelijke statuscorrecties worden op de bestaande Draft-branch vastgelegd.

## 2. Integriteit en overeenstemming met de repository

ZIP-integriteitstest: PASS.

De volgende bestanden uit de ZIP zijn exact gelijk aan de PR-head; de berekende Git blob-SHA komt overeen met GitHub:

| ZIP-bestand | Git blob-SHA | Resultaat |
|---|---|---|
| `src/web/m55-graph.js` | `124fdc26a25f8b6196482fdfb46743eb562cbefe` | Exacte match |
| `src/tests/graph.test.js` | `9ce9a10f07c6e7d06d48cbd17c5e2b24b417defd` | Exacte match |
| `src/tests/preset_baseline.js` | `ee8f34b43ca4fad4990f5a095eacbd3b937226b9` | Exacte match |

### Pakketfout — presetbronhash slot 7

In de ZIP staat voor slot 7 / Modular FX:

`2595f26387dfe3890d0a7f06246d065eded4be7a`

De repository-baseline bevat:

`2595f26387dfe3890d7a06246d065eded4be7a`

De ZIP-waarde is dus foutief overgenomen. De repositorywaarde is de te gebruiken referentie. Dit is een documentatiefout in het aangeleverde pakket; het bronbestand in de PR-baseline is niet gewijzigd.

## 3. Uitgevoerde controles

### 3.1 Graph-validator

Commando:

`node src/tests/graph.test.js`

Resultaat: **9/9 tests geslaagd**.

De tests dekken:
- expliciete AUDIO-route en deterministische modulevolgorde;
- onafhankelijke CV- en GATE-edges;
- onbekende bron/bestemming;
- ongeldige richting;
- onjuist signaaltype;
- dubbele kabel en same-module-loop;
- gerichte cyclus;
- ingestelde capaciteit;
- ongeldige/dubbele poortregistratie.

Aanvullende handmatige probes reproduceerden de tekortkomingen in §4.

### 3.2 GitHub Actions

Voor exact PR-head `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`:

- Host validation run `51197764376`: **SUCCESS**.
- Job `C / JavaScript host tests`: alle stappen succesvol, waaronder standalone bundle rebuild/verificatie en de volledige hosttestsuite.
- Artifact `m55-protected-preset-baseline` is aangemaakt.
- Pages run `51197764370`: build success; deploy skipped omdat de run vanuit een pull request kwam.

Dit is host-/CI-bewijs. Het is geen bewijs van een fysieke FM-1-targetbuild of realtime werking.

## 4. Bevindingen — graph-validator

### G-01 — Fan-in/summing wordt niet gevalideerd

**Ernst: hoog — blokkade vóór gebruik als patchcontract.**

De ontwerpdocumentatie zegt dat meerdere kabels naar één audio-ingang alleen mogen wanneer de poortdefinitie summing expliciet toestaat. De huidige port registry bevat alleen `id`, `module`, `direction` en `signalType`. Er is geen `maxFanIn`, `allowSumming` of gelijkwaardige poortregel.

Reproductie met twee verschillende AUDIO-bronnen naar dezelfde MIX-input levert `ok: true` op. De validator accepteert dus fan-in zonder dat de bestemming daarvoor toestemming heeft gegeven.

**Vereiste vervolgstap:** voeg expliciete fan-in-/summingmetadata toe aan het canonieke poortcontract en valideer die per bestemming. Voeg positieve en negatieve tests toe, inclusief de mixerkanalen.

### G-02 — Capaciteit is standaard onbeperkt

**Ernst: hoog — blokkade vóór runtime-integratie.**

`maxCables` krijgt standaard `Infinity`. Een caller die de optie vergeet, krijgt dus geen kabelcapaciteitscontrole. Een probe met 40 unieke, geldige kabels werd zonder `maxCables` geaccepteerd.

De huidige capaciteitstest bewijst niet dat de limiet correct werkt rond de grens: de test geeft `maxCables: 24` op met slechts één kabel. Er is geen test met exact 24 en 25 unieke kabels.

**Vereiste vervolgstap:** laat de caller de capaciteit verplicht aanleveren zodra het definitieve patchcontract bekend is; test 0, exact maximum en maximum + 1. Leg uit of de limiet globaal, per voice of per patch geldt. Kies geen limiet zonder RAM/CPU-budgetbewijs.

### G-03 — Plannerresultaat laat kabelmetadata vallen

**Ernst: hoog zodra het resultaat als uitvoerplan wordt gebruikt.**

De functie retourneert voor iedere kabel alleen `src`, `dst` en `signalType`. Velden zoals `amount`/gain, enable-status en eventuele kabelidentiteit verdwijnen.

Dat is acceptabel als dit resultaat uitsluitend een topologische afhankelijkheidslijst is. Het is niet veilig als een volgende implementatiestap dit object als de volledige kabelset of renderinstructie gebruikt.

**Vereiste vervolgstap:** documenteer het resultaat expliciet als uitsluitend topology-plan, of behoud een stabiele verwijzing/index naar de originele kabeldata. De DSP-runtime moet gain/amount en eventuele enable-semantiek uit de oorspronkelijke patchdata behouden.

### G-04 — Voice-/module-scope ontbreekt in het registrycontract

**Ernst: hoog voor de geplande per-voice architectuur.**

Het ontwerp vereist expliciete scope (per voice of global), maar de huidige registry heeft geen scopeveld. De planner kan dus nog niet bewijzen dat een verbinding binnen de bedoelde voice-/globale grenzen blijft.

**Vereiste vervolgstap:** voeg scope toe aan de canonieke port/moduledefinitie en leg vast hoe een globale module met meerdere voicegraphs wordt gepland. Test cross-scope-verbindingen en isolatie tussen stemmen.

### G-05 — Ongeldige opties kunnen een exception veroorzaken

**Ernst: laag/middel.**

`validateAndPlan(registry, cables, null)` veroorzaakt een `TypeError` bij het lezen van `options.maxCables`. De API retourneert in andere foutgevallen een gestructureerd foutobject.

**Vereiste vervolgstap:** valideer dat options een object is of normaliseer null naar een lege optiestructuur; voeg een test toe.

### G-06 — Deterministische sortering is nog geen C/JS-contract

**Ernst: middel.**

JavaScript `.sort()` gebruikt stringvolgorde; een toekomstige C-implementatie zal waarschijnlijk `strcmp` of numerieke module-ID's gebruiken. Voor de huidige ASCII-modulebenamingen kan dat gelijk uitpakken, maar de contractuele gelijkheid is niet vastgelegd.

**Vereiste vervolgstap:** gebruik bij voorkeur canonieke numerieke module-ID's/ordening, of beperk en documenteer module-ID's als ASCII en definieer bytegewijze sortering voor beide talen. Voeg een cross-language fixture toe.

### G-07 — Graph-testmatrix is nog niet volledig

**Ernst: middel.**

De negen tests zijn nuttig, maar testen nog niet:
- fan-in toegestaan versus verboden;
- fan-outbeleid;
- exact maximum en maximum + 1 kabels;
- null/ongeldige options;
- cable amount/gain en disabled/zero-amount semantiek;
- scope (per voice/global);
- lege graph met expliciet bewijs dat de toekomstige DSP-uitgang stil blijft;
- echte bypassroute (bijvoorbeeld VCO → VCA → OUT zonder MIX/VCF).

De laatste twee vereisen uiteindelijk DSP-integratietests; de huidige validator kan die nog niet bewijzen.

## 5. Bevindingen — factory preset baseline

### P-01 — CI-artifact is een momentopname, nog geen golden regression gate

**Ernst: hoog voor latere presetmigratie.**

`tests/preset_baseline.js` maakt hashes en metrics en uploadt het JSON-rapport als artifact. Het script:
- controleert dat er 13 JSON-bestanden zijn;
- valideert iedere patch afzonderlijk;
- rendert de huidige patches en registreert bron-/renderhashes;
- stopt bij non-finite output.

Het vergelijkt de bronhashes echter niet met de 13 goedgekeurde Git blob-SHA's en vergelijkt renderhashes niet met een eerder goedgekeurde golden baseline. Het genereert dus een reproduceerbare momentopname, maar detecteert niet zelfstandig dat een fabriekspatch sinds de goedgekeurde baseline gewijzigd is.

De bestaande `tests/patches.test.js` controleert onder meer 13 patches en unieke IDs, maar vervangt geen vergelijking met de vastgelegde bronhashes.

**Vereiste vervolgstap:** leg de artifact-output van de geslaagde run ter review vast. Na expliciete goedkeuring moeten de 13 bronhashes en gekozen renderbaseline worden gepind; voeg een test toe die elke onverwachte wijziging blokkeert. Bewaar migratiefixtures afzonderlijk van de originele factory JSON's.

### P-02 — Baseline is bewust droge DSP, niet de volledige outputketen

**Ernst: informatief; scope moet behouden blijven.**

De runner rendert de engine-uitvoer vóór de afzonderlijke FX/outputketen. FX-configuratie wordt gerapporteerd maar niet als volledige post-FX audio-uitvoer gevalideerd. De documentatie vermeldt dit correct.

Gebruik deze hashes daarom alleen als dry-DSP-referentie. Voor presetbehoud zijn later ook post-FX/output- en waar mogelijk luister-/hardwarevalidaties nodig.

### P-03 — Statusregel in de repositorydocumentatie was verouderd

De baseline-documentatie zei dat renderfingerprints nog op de CI-run wachtten. De relevante host-run is intussen geslaagd en het artifact is aangemaakt. De status is in deze auditcommit gecorrigeerd naar “artifact gegenereerd; inhoud nog niet als golden baseline goedgekeurd”.

## 6. Bevindingen — architectuur en implementatiestatus

1. De keuze voor volledig expliciete audioverbindingen is consistent beschreven: geen verborgen default-route, geen automatische normalisatie, unpatched input betekent geen signaal.
2. De 13 factory slots blijven beschermd; favorieten zijn alleen UI-snelkeuzes.
3. De twee bestaande AUDIO-type kabels in de presetdata zijn oscillator-FM-modulatie, niet de hoofd-audioweg.
4. De huidige `web/m55-graph.js` is uitsluitend een control-thread validator/planner. Hij is niet gekoppeld aan de AudioWorklet of C-engine.
5. Er is geen C graph-validator, C/JS-parity, dynamische audio-rendergraph of presetmigratie in deze PR.
6. De FM-1-performancebijlage is een testplan. Er is geen SDK-targetbuild, linker-map of fysieke FM-1 realtime-meting.

**Daarom is de juiste status:** ontwerpbesluit vastgelegd + JS graph-prototype + geslaagde host-CI; daadwerkelijke vrije audioweg nog niet geïmplementeerd; hardwarecapaciteit onbekend.

## 7. Geprioriteerde vervolgacties

1. Definieer het canonieke port-/modulecontract: numerieke IDs, signal type, direction, per-voice/global scope, fan-in/summing, fan-out en capacities.
2. Herzie de JS-validator op G-01 t/m G-06; houd de output expliciet als topology-plan of behoud de originele kabelmetadata.
3. Breid tests uit met de ontbrekende gevallen uit G-07.
4. Implementeer daarna een strict C11-validator/planner in `engine-c/` met caller-owned workspace; wijzig de bevroren `dsp-c/`-referentie niet.
5. Voer identieke C/JS fixtures uit en vergelijk foutcodes en exacte modulevolgorde.
6. Bouw pas daarna de echte C- en JS-audiograph; test lege patch = stilte en bypassroutes.
7. Pin de factory baseline na review en migreer de 13 presets uitsluitend via aparte fixtures en tracevergelijking.
8. Voer daarna de FM-1 SDK-build en fysieke targetbenchmark uit.

## 8. Governance en scope

Deze audit is documentatie en broncode-inspectie/testuitvoering op de bestaande Draft-branch. Geen enginecode, factory preset, `main`, PR #125/#128/#129, licentie of hardware is gewijzigd. PR #134 blijft Draft en unmerged. `dsp-c/` blijft bevroren als v0.3.1-referentie.


## 9. Owner decision and implementation follow-up — contract v1.1

On 2026-12-23 the owner approved the normative contract in
`docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`. This closes the architectural
decision gaps G-01 through G-07. It does not retroactively change the findings
about the earlier prototype revision.

| Finding | Owner-approved resolution |
|---|---|
| G-01 fan-in | Per-input `maxFanIn` (default 1) and `allowSumming` (default false); reject with `ERR_FANIN_LIMIT`. |
| G-02 capacity | Mandatory integer `maxCables` in 0..12; fixed `M55_MAX_CABLES = 12`, per patch across all voices. |
| G-03 metadata | Topology-only edge with original `cableIndex`; disabled omitted, zero amount/gain retained. |
| G-04 scope | Explicit PER_VOICE/GLOBAL scope; PER_VOICE→GLOBAL only at a registry-declared VOICE_SUM input. |
| G-05 options | Invalid/null/undefined JS options return `ERR_INVALID_OPTIONS`; C NULL options map to the same error. |
| G-06 ordering | Numeric uint16 `moduleId` min-selection in Kahn's algorithm; no string comparator. |
| G-07 tests | Shared JSON fixture source for JS and C11; empty-output and bypass are separate DSP integration gates. |

Implementation work is on this Draft PR branch. The current patchgraph code and
tests must be evaluated against the exact PR head and CI run before any PASS
claim. The DSP integration tests, actual render graph, factory-preset migration,
and hardware validation remain out of scope for this validator implementation.
