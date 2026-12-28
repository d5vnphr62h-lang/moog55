# Onafhankelijke technische audit — M55 Optie 2 (Gemini-review)

**Datum review:** 2026-12-23  
**Repository:** `d5vnphr62h-lang/moog55`  
**PR:** [Draft #134](https://github.com/d5vnphr62h-lang/moog55/pull/134)  
**Geaudite ontwerp-head volgens aangeleverde review:** `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`  
**Huidige PR-head bij verwerking:** `36dfe20c50b5e3abe4fa72f4b9c589149463b54d`  
**Base:** `main` op `1d26a9df839d86fc3f7d576098d504b62ca99c76`  
**Bron:** door de eigenaar aangeleverde onafhankelijke technische audit.

## 1. Samenvattend oordeel

De externe audit geeft **GO voor de Optie 2-ontwerparchitectuur en verdere validator-/C11-contractuitwerking**, maar **NO-GO voor vervanging van de DSP-audioweg en voor FM-1-hardwareclaims**.

Dat oordeel wordt overgenomen met één belangrijke fasering: de C11-validator mag als geïsoleerde, niet-runtime prototype worden voorbereid, maar de implementatie van een gedeeld C/JS-contract moet wachten totdat fan-in/summing, gain/headroom, voice/global-scope en kabelcapaciteit formeel zijn vastgelegd. Anders worden onbesliste productregels in code vastgezet.

De kernbeslissing blijft ongewijzigd:
- de gebruiker legt zelf de audiokabels;
- uitsluitend expliciete kabels bepalen de audioweg;
- een niet-aangesloten audio-ingang is stil;
- er is geen verborgen normalisatie, vaste route of fallback;
- alle 13 fabriekspatches blijven beschermd en worden later afzonderlijk gemigreerd.

## 2. Wat de audit bevestigt

1. De ontwerpdocumentatie maakt voldoende duidelijk dat de JS graph-validator een control-thread planner is, geen audio-rendergraph.
2. De 13 beschermde fabriekspatches bevatten geen volledige expliciete hoofd-audioroute door MIX → VCF → VCA → OUT.
3. De twee bestaande AUDIO-type patchkabels zijn oscillator-FM-modulatieverbindingen, niet de hoofd-audioweg.
4. De FM-1 targetbenchmark is een plan; zonder officiële targetbuild en metingen op echte AC791N/pi32v2-hardware blijft hardwarecapaciteit UNKNOWN / NO-GO.
5. De bestaande baseline-hashes zijn nuttig voor bronidentiteit, maar bewijzen op zichzelf geen klankbehoud na migratie.

## 3. Vier contracten die vóór de echte audio-rendergraph moeten worden vastgelegd

### C-01 — Fan-in en summing per ingang

Per inputpoort moet expliciet zijn of die:
- maximaal één kabel accepteert; of
- meerdere kabels accepteert en intern sommeert; of
- alleen summing via afzonderlijke mixerkanalen toestaat.

Voorgestelde veilige v1-regel: geen impliciete summing op gewone single-input-poorten. De 984 Mixer biedt expliciete afzonderlijke ingangen en is de bedoelde sommodule. Dit is een voorstel voor besluitvorming, geen reeds goedgekeurde implementatieregel.

### C-02 — Gain staging, headroom en clipping

Leg vast:
- waar kabelgain/amount wordt toegepast;
- hoe MIX.IN1–IN4 worden gesommeerd;
- of en waar de 984 Mixer level-controls toepast;
- interne headroom en gedrag bij overschrijding;
- finite-value/NaN/Inf-behandeling;
- eventuele saturatie/clipping en exacte C/JS-numerieke semantiek.

Geen automatische 1/N-normalisatie of `tanhf`-softclip invoeren zonder expliciete productbeslissing en meetbare klanktests.

### C-03 — Voice- en global-scope

Iedere module en poort krijgt een expliciete scope: per-voice of global. Definieer wat gebeurt bij een verbinding tussen verschillende scopes. Mogelijke beleidskeuzes zijn weigeren, expliciet sommeren of een aparte scope-converter; geen impliciete voice-0- of actieve-voices-keuze.

De eerste implementatie blijft gericht op de huidige 8-voice engine. Global modules mogen niet ongemerkt een tweede, monofone renderroute introduceren.

### C-04 — Kabelcapaciteit

De huidige engine noemt 12 kabels per patch. Een expliciete hoofd-audioweg met drie VCO's, noise, mixer, VCF, VCA en output gebruikt al 7 kabels, nog vóór extra CV/FM/PWM/LFO-verbindingen.

De audit stelt voor om 24 of 32 als ontwerpoptie te onderzoeken. Dit is geen goedgekeurde limiet. Kies pas na:
- exacte definitie van globale versus per-voice kabeltelling;
- `sizeof`-metingen van patchdata en graph-workspace;
- worst-case RAM/CPU-benchmark op host en later target;
- expliciete bovengrens voor UI, patchschema en C11-arrays.

## 4. Graph-algoritme en determinisme

### G-01 — Module-level cycle detection

De huidige planner maakt een modulegraph door poortedges op moduleniveau samen te voegen. Dit is conservatief en eenvoudig voor v1, maar kan cycli afwijzen die op poort-/subblockniveau geen echte verwerkingscyclus vormen wanneer een module meerdere onafhankelijke signaalpaden heeft.

Besluit vereist:
- **v1-optie:** module-level cycle detection, met expliciete documentatie dat dit bewust conservatief is; of
- **latere optie:** poort-/subblockgraph met expliciete interne afhankelijkheden per module.

Voor de eerste veilige implementatie kan module-level acceptabel zijn, mits de beperking zichtbaar is in foutmelding en patch-editor. De architectuur mag niet suggereren dat alle poorttopologieën worden ondersteund.

### G-02 — Parallelle kabels

Code-inspectie van `web/m55-graph.js` toont:
- duplicate detection op exacte `src:dst`-paren;
- adjacency deduplicatie op modulepaar.

Daarom kunnen twee kabels tussen dezelfde modules naar verschillende bestemmingspoorten worden geaccepteerd zonder dat de topologische indegree dubbel wordt verhoogd. De bestaande tests bevatten dit specifieke positieve geval nog niet. Voeg een regressietest toe voor bijvoorbeeld `VCO1.OUT → MIX.IN1` én `VCO1.OUT → MIX.IN2`.

### G-03 — C/JS tie-breaker

De huidige JS-planner sorteert module-namen lexicografisch. Voor een C11-tegenhanger moet dezelfde ordering expliciet zijn. Aanbevolen contract: vaste numerieke module-ID's, oplopend als tie-breaker, identiek toegepast in JS en C. Gebruik geen impliciete object-key-volgorde of locale-afhankelijke sortering.

## 5. C11-validator/planner: voorgesteld contract

Voor de toekomstige C11-tegenhanger:
- expliciete integer `enum m55_graph_err_t`;
- minimaal foutklassen voor null pointer, registry, onbekende poort, richting, signaaltype, duplicate, self-loop, cycle, capacity, fan-in en scope mismatch;
- caller-owned `m55_graph_workspace_t` met vaste arrays;
- geen `malloc`/heapallocatie;
- geen sortering of graph-planning in de audio callback;
- identieke foutsemantiek en tie-breaking als JS;
- gedeelde fixturedata voor C- en JS-tests.

De enumwaarden en structlayout worden pas definitief na het port-/modulecontract; dit document is een checklist, geen API-freeze.

## 6. Aanvullende tests vóór integratie

Voeg aan de bestaande negen JS-tests toe:

1. Parallelle kabels tussen dezelfde modules, verschillende poorten: accepteren.
2. Fan-in: verboden op single-input; toegestaan op expliciet multi-input mixerkanalen volgens contract.
3. Lege graph: validator accepteert; na DSP-integratie aantoonbaar stilte en geen crash.
4. Bypassroute VCO → VCA → OUT: mixer en filter worden niet aangeroepen.
5. Deterministische tie-breaking bij omgekeerde kabelvolgorde in de inputarray.
6. Gedeelde C/JS-fixtures met identieke foutcodes en modulevolgorde.
7. Null/ongeldige opties en malformed inputs.
8. Exacte kabelcapaciteitsgrens en grens + 1.
9. Scope mismatch en cross-scope-beleid.
10. Gain/headroom/clipping en non-finite grensgevallen.

Tests 3 en 4 vereisen de daadwerkelijke DSP-rendergraph; ze kunnen niet door de huidige abstracte validator worden bewezen.

## 7. Migratiebewijs voor de 13 beschermde fabriekspatches

Voor iedere preset (slots 1–13) is minimaal nodig:
1. vaste MIDI-eventsequence (note-on, sustain/hold, note-off; vaste sample rate 48 kHz);
2. oude-engine- versus gemigreerde-engine-render onder dezelfde commit/buildconfiguratie;
3. RMS, peak, DC-offset, maxAbsDiff en rmsDiff;
4. vergelijking van volledige sampletraces of een reproduceerbaar equivalent;
5. controle dat slotnummer, naam, alle parameters en de bestaande 16 CV/FM-kabels behouden blijven;
6. expliciete kabeldelta die alleen de benodigde audioweg toevoegt;
7. reviewbare migratiefixture naast de onaangeroerde originele preset.

Een hash van een render is een identificator, geen zelfstandig bewijs van perceptuele gelijkwaardigheid. De droge DSP-baseline en eventuele post-FX/output-baseline moeten apart worden benoemd.

### Hashcorrectie bij de aangeleverde audit

De aangeleverde review noemt voor slot 7 een bronhash die afwijkt van de repository-baseline. Rechtstreekse GitHub-fetch van `main:patches/07-jarre-modular-fx.json` bevestigt de Git blob-SHA:

`2595f26387dfe3890d0a7f06246d065eded4be7a`

Dit is ook de waarde in `docs/architecture/FACTORY_PRESET_BASELINE.md`. De afwijkende hash in de aangeleverde review is dus een typefout in die review, niet in de repository-baseline.

## 8. FM-1 realtime Go/No-Go

De externe audit bevestigt de bestaande benchmarkaanpak. Minimaal targetbewijs:
- officiële AC791N/pi32v2 SDK-build met exact vastgelegde toolchain en linkerconfiguratie;
- 8 voices en maximale goedgekeurde graph;
- 48 kHz en ondersteunde blockgroottes 128/256/480;
- callbackbudget als percentage van de werkelijk beschikbare deadline;
- gemiddelde, p95, p99 en maximum;
- nul deadline misses, underruns en queue drops in minimaal 30 minuten soak;
- linker map, stack/heap high-water marks en bewijs van nul heapallocaties in de audio callback.

De 70%-deadlinegrens blijft een streefcriterium uit het bestaande plan; de echte beschikbare targetdeadline moet gemeten worden. x86- en WASM-resultaten zijn geen hardwarebewijs.

## 9. Geprioriteerde vervolgvolgorde

| Prioriteit | Actie | Gate |
|---|---|---|
| P0 | Fan-in, gain/headroom, scope en capaciteit formeel besluiten | Geen rendererimplementatie vóór akkoord |
| P0 | Canoniek port-/modulecontract en numerieke module-ID-volgorde | Eén bron voor C, JS en UI |
| P1 | JS-validator uitbreiden met fan-in, scope, opties, capaciteit en parallelle-kabeltests | Alle graph-contracttests groen |
| P1 | Strict C11 validator/planner met caller-owned workspace | Geen heap; gedeelde fixtures |
| P2 | C/JS-parity op validatie-uitkomsten en topologische volgorde | Identieke resultaten |
| P3 | Echte audio-rendergraph en expliciete mixer/filter/VCA/output-routing | Lege patch stil; bypass- en mixroutes bewezen |
| P4 | Offline migrator en tracevergelijking voor alle 13 fabriekspatches | Per slot acceptatiebewijs |
| P5 | FM-1 SDK-build en fysieke targetmetingen | Target Go/No-Go |

## 10. Governance

- PR #134 blijft Draft en unmerged.
- Geen wijziging aan `main`.
- Geen merge, firmwareflash of deployment.
- PR #125, #128 en #129 blijven onaangeroerd.
- `dsp-c/` blijft bevroren als v0.3.1-referentie.
- De 13 fabriekspatches blijven ongewijzigd tot expliciete migratiereview.
- Deze audit wordt als externe review vastgelegd; aanbevelingen zijn niet automatisch eigenaar-goedgekeurde productbesluiten.
