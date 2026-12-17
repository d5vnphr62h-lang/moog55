# Claude — gerichte reviewopdracht voor de volgende System 55 vertical slice

Datum: 2026-12-17  
Doel: onafhankelijke technische review van de eerstvolgende concrete implementatiestap. ChatGPT blijft eigenaar van de implementatie en integratie.

## Context en vaste randvoorwaarden

- Project: M55 Pocket / M-VAVE FM-1 / Moog System 55.
- De bestaande FM-1-layout blijft behouden: landscape, 240×240 LCD, zeven encoder-detent-ingangen plus MASTER, 27 muzikale toetsen F3–G5 en de bestaande functietoetsen.
- Alle 13 bestaande patches blijven behouden en moeten regressietesten blijven doorstaan.
- `dsp-c/` v0.3.1 blijft bevroren. Nieuwe portable DSP-ontwikkeling gebeurt in `engine-c/`.
- De webplayer gebruikt `web/m55-worklet.js`; de C-engine is de firmwaregerichte portable kern. De twee implementaties moeten waar mogelijk dezelfde signaal- en envelopesemantiek hebben.
- Geen firmwareflash, geen licentiewijzigingen en geen PR-merge.
- Geen nieuwe FM-1-interface of algemene architectuurherziening.

## Opdracht 1 — review PR #26–#28 als integratiebasis

Bekijk de actuele PR-diffs en de actuele `main`-bestanden. Review afzonderlijk:

1. PR #26: 911-contourgenerator.
2. PR #27: 984 vierkanaalsmixer.
3. PR #28: 902-VCA en de compositietest.

Lever per PR:
- concrete correctheid-/randgevallen in C11;
- sample-rate- en timinggedrag;
- trigger-, gate-, retrigger- en release-semantiek;
- finite-value- en parameterclamping;
- realtimeveiligheid (geen allocaties, locks, I/O of onbegrensde loops in render);
- tests die ontbreken;
- expliciet advies: behouden, aanpassen of afwijzen.

## Opdracht 2 — ontwerpcontrole voor de geïntegreerde vertical slice

Beoordeel het bestaande ontwerp in `web/m55-worklet.js`, `web/model.js`, `engine-c/m55_dsp.c` en `engine-c/m55_dsp.h`.

De volgende slice moet aantoonbaar deze signaalketen ondersteunen:

`950 Keyboard/Gate → 921 VCO → 984 Mixer → 904A Ladder Filter → 902 VCA → Output`

Met twee onafhankelijk bestuurbare 911-contouren:
- EG-A voor filter-CV;
- EG-B voor VCA-amplitude;
- onafhankelijke parameters, gate/retrigger en status per envelope;
- patchkabels moeten de echte DSP-route veranderen en exact overeenkomen met wat de LCD tekent.

Controleer vooral of de bestaande enkele `EG1`-bron, de ADSR-velden en de huidige `VCA`-modulatie dit toelaten zonder oude patches te breken. Geef een minimaal compatibel data-/eventcontract en benoem waar de JS- en C-implementaties uit elkaar dreigen te lopen.

## Opdracht 3 — firmware-readiness

Controleer de C-engine voor:
- C11-portabiliteit en headercompatibiliteit;
- SPSC queue-contract en eventverwerking;
- vaste geheugengrenzen en callbackveiligheid;
- sample-accurate eventverwerking;
- STOP/PANIC, gate-release en voice stealing;
- mogelijke libm-/CPU-kosten voor de FM-1 SoC.

Maak onderscheid tussen broncode-inspectie, host-build/test en echte FM-1-hardwarevalidatie. Claim geen hardwarecompatibiliteit op basis van broncode alleen.

## Verwachte output

Maak één reviewdocument met:
1. Executive summary (maximaal 10 bullets).
2. Bevindingen met pad, functie/symbool en ernst P0–P3.
3. Concrete correcties met minimale scope.
4. Acceptatietestmatrix voor JS, C en later fysieke FM-1.
5. Open vragen die ChatGPT vóór implementatie moet oplossen.

## Grenzen

- Wijzig geen bestanden, branches, commits, PR's of licenties.
- Schrijf geen tweede webplayer en bouw geen alternatieve interface.
- Implementeer geen parallelle engine.
- Geen brede architectuurherziening.
- Rapporteer alleen controleerbare bevindingen; label vermoedens expliciet.
- Plaats de review als tekst in je antwoord aan de gebruiker; geen repo-write.

De relevante bronbestanden staan in de repository. Begin bij de actuele `main` en de volledige diffs van PR #26, #27 en #28.

## Aanvulling 2026-12-17 — PR #36 is nu beschikbaar

Review ook de draft PR:
https://github.com/d5vnphr62h-lang/moog55/pull/36

Branch: `feature/system55-911-integration`.

Deze PR extraheert de 984 vierkanaals-som en 902 gain law als herbruikbare C11-modules en gebruikt overeenkomstige scalar helpers in de AudioWorklet. De bestaande gainkalibratie (`/3` na de mixer), VCA-modulatievolgorde en exponentiële respons zijn bewust behouden.

Controleer specifiek:
- Of de 984-module semantisch overeenkomt met de huidige drie VCO-levels plus 903A-noise input.
- Of de oude en nieuwe renderpaden wiskundig equivalent zijn voor normale, eindige inputwaarden.
- Of de 902-helper de oude lineaire/exponentiële gainwet exact behoudt, inclusief velocity, modulation en gain ceiling.
- Of C/JS parity-, regression- en sanitizer buildcommando's alle nieuwe C-modulebestanden correct linken.
- Of de nieuwe unit tests de juiste randgevallen dekken.
- Of de module-API's geschikt zijn voor de latere FM-1-adapter zonder heapallocaties of verborgen toestand.

De GitHub-repository heeft voor deze PR momenteel geen workflow runs gerapporteerd. De tests zijn toegevoegd maar nog niet lokaal uitgevoerd; markeer ze dus als niet-gevalideerd.

Geef daarnaast een concreet, minimaal voorstel voor de volgende stap: twee onafhankelijke 911-contourgeneratoren per voice (EG-A voor 904A-filter-CV en EG-B voor 902-VCA), met behoud van legacy patchcompatibiliteit. Schrijf zelf geen code of repositorybestanden.


## Aanvulling 2026-12-17 — 911-module toegevoegd aan PR #36

PR #36 bevat nu ook de eerste concrete 911-contourimplementatie:
- `engine-c/modules/m55_911.h/.c`: Delay, Attack, Decay, Sustain en Release;
- gate-rising start, gate-falling release, trigger-rising retrigger zolang gate hoog blijft;
- caller-owned state, zodat twee instanties onafhankelijk kunnen werken;
- overeenkomstige JavaScript-implementatie in `web/m55-worklet.js`;
- C- en JS-unit tests plus build-/sanitizer-scriptintegratie.

Review deze nieuwe implementatie expliciet op:
1. exact gedrag bij gate/trigger-overgangen, retrigger tijdens delay/attack/decay/release en note-off vóór einde van delay;
2. timing- en sample-rate-gedrag, inclusief zero-time segmenten, NaN/Inf en state-herinitialisatie;
3. C/JS numerieke equivalentie en mogelijke grensverschillen bij segmentovergangen;
4. of de API geschikt is voor twee onafhankelijke 911-instanties per voice;
5. ontbrekende tests en mogelijke defects in de nieuwe unit tests.

Belangrijke scopegrens: de 911-module is op dit moment nog niet aangesloten op de productieve voice-rendering. Er zijn dus nog geen EG-A/EG-B voice-state, geen EG-A → 904A CV-route en geen EG-B → 902 VCA-route. Beoordeel dit als een modulefundament, niet als afgeronde System 55 envelope-integratie. Geef een concreet minimaal integratiecontract dat legacy patchdata en de 13 bestaande patches intact houdt.

De nieuwe moduletests zijn toegevoegd maar niet uitgevoerd; er zijn geen GitHub Actions-runs voor de actuele branch-head. Verifieer dit niet door te veronderstellen dat de tests slagen. Blijf feedback-only: geen repositorywijzigingen, commits, branches of PR-acties.
