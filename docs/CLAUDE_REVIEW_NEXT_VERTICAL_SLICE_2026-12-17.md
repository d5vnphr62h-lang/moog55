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
