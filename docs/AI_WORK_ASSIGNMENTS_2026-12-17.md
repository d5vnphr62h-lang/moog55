# AI-werkverdeling — M55 Pocket / Moog System 55

**Datum:** 2026-12-17  
**Doel:** één gedeeld instrument bouwen: een bespeelbare System 55-webplayer en een daarop aansluitende, zelfstandige FM-1-firmware. De webplayer is ontwikkel-/testhost; firmware voor de fysieke M-VAVE FM-1 is het uiteindelijke hardwaredoel.

Dit document is de actuele taakverdeling. Het vervangt oudere, conflicterende suggesties over parallelle herimplementaties. Het verleent geen toestemming voor merges, firmwareflash, licentiewijzigingen of builds die expliciet door een veiligheidsgrens worden geblokkeerd.

## 1. Eigenaar / ChatGPT — integratie en implementatie

ChatGPT is technisch coördinator en eigenaar van de samenhangende implementatie. Geen losse parallelle syntheseprojecten.

### Primaire taak: webplayer
1. Werk verder in de bestaande `web/`-app; geen herstart of generieke nieuwe synthesizer-UI.
2. Behoud de herkenbare FM-1 landscape-interface, het 240×240 LCD, de 27 speeltoetsen F3–G5, bestaande encoder-/knopbediening en alle 13 bestaande patches.
3. Maak de System 55-moduleketen daadwerkelijk hoorbaar en patchgestuurd: 950 Keyboard/Gate → 921 VCO → 984 Mixer → 904A Ladder Filter → 902 VCA → audio output, met twee onafhankelijke 911-contouren en 903A-noise.
4. Houd AUDIO, CV, GATE en TRIGGER als expliciete signaaldomeinen. Een getekende kabel moet een echte DSP-verbinding voorstellen; geen decoratieve patchbay.
5. Behoud bestaande transport-/MIDI-functionaliteit en test note-on/off, STOP/PANIC, voice release, patchwissels, encoderbediening en disconnect-gedrag.
6. Los de UI-provenance op via onafhankelijke herschrijving van `web/index.html` en `web/style.css`, met behoud van het bestaande DOM-contract. Geen auteursverklaring namens de eigenaar invullen en geen code uit een bron met onduidelijke rechten kopiëren.

### Parallelle taak: firmware
1. Behandel `engine-c/` als kandidaat voor de gedeelde portable DSP-kern; `dsp-c/` v0.3.1 blijft bevroren.
2. Houd web-, host- en FM-1-adapters gescheiden van de gedeelde DSP-kern.
3. Bewaak realtime-eisen: geen allocatie, locks, I/O of onbegrensde bewerkingen in de audio-callback; vaste geheugenlimieten; correcte eventqueue en sample-accurate events.
4. Werk firmwarevoorbereiding en hostonafhankelijke tests parallel uit, maar claim geen targetbuild of hardwarewerking zonder bewijs.
5. Geen firmwareflash zonder expliciete toestemming, bewezen herstelprocedure en stock-back-up.

### Werkregels
- Inspecteer eerst de bestaande main en relevante PR's; integreer bewust, kopieer geen prototypes blind.
- Voer beschikbare tests uit en rapporteer exact welke tests wel/niet zijn uitgevoerd.
- Commit alleen afgebakende, gecontroleerde wijzigingen. Geen PR's mergen zonder expliciete toestemming van de eigenaar.
- Geen root-LICENSE, SPDX-headers of licentiewijziging zolang provenance/compatibiliteit niet is opgelost.
- Geen omzeiling van een geblokkeerde firmwarebuild. Vraag toestemming voor de exacte buildactie en directory.

## 2. Claude — onafhankelijke implementatiereview en gerichte engineering

Claude werkt vanaf de actuele GitHub-main en beoordeelt concrete commits/branches van de hoofdimplementatie. Claude bouwt niet een tweede webplayer en start geen alternatieve architectuur.

### Opdracht A — review van de System 55-vertical-slice
- Controleer de modulegraph en signaalroutering tegen de hierboven beschreven signaalketen.
- Controleer of patchdata, DSP-routing, LCD-moduleweergave en kabelweergave dezelfde bron van waarheid gebruiken.
- Controleer de twee onafhankelijke 911-instanties, gate/trigger-semantiek, VCO-pitch/FM/sync, mixer-headroom, filterstabiliteit en VCA-envelope.
- Controleer dat alle 13 patches, 27 speeltoetsen en FM-1-bedieningen intact blijven.
- Geef reproduceerbare bevindingen met bestand/pad, functie, ernst, testgeval en voorgestelde minimale correctie.

### Opdracht B — firmware-review
- Controleer de C-engine API/ABI en de adaptergrenzen voor fm1-base.
- Verifieer upstream-contracten uitsluitend aan de gepinde bronversies; noteer exacte BSP-submodule-SHA, toolchain en onopgeloste aannames.
- Beoordeel callbackveiligheid, geheugen, eventqueue, outputformaat en haalbare teststrategie.
- Scheid broninspectie, hostsim-build, targetbuild en fysieke hardwaretest expliciet.

### Claude-output
- Lever een compacte review met bevindingen en prioriteit; voeg waar nuttig een testvoorstel toe.
- Wijzig geen licenties, flash geen hardware en merge geen PR.
- Vermijd een algemene overdrachtsbrief of duplicaat van bestaande statusdocumenten.
- Als Claude code aanpast, alleen een kleine, afgebakende fix op een aparte branch met tests en een duidelijke diff; geen brede herimplementatie. De hoofdimplementatie en integratie blijven bij ChatGPT.

## 3. Gemini — onafhankelijke audit, geen codeproductie

Gemini krijgt uitsluitend afgebakende onderzoek- en reviewvragen. De gebruiker geeft Gemini de opdracht via een plakdocument/prompt. Gemini schrijft niet in de repository, maakt geen commits/PR's en wijzigt geen code, patches, licenties of projectbestanden.

### Gemini-taak 1 — audit van PR #26–#28
Beoordeel de bestaande geïsoleerde prototypes voor 911-envelope, 984-mixer en 902-VCA/keten:
- C11-correctheid, randgevallen, finite-value handling en numerieke stabiliteit.
- Trigger versus gate, onafhankelijke envelope-instanties en voice-/polyfoniegedrag.
- Realtime-geschiktheid: vaste looptijd, geen allocatie/locks/I/O in processing.
- Testdekking en ontbrekende acceptatietests.
- Geef per prototype: behouden / aanpassen / afwijzen, met exacte technische onderbouwing. Niet zelf een vervangende implementatie schrijven.

### Gemini-taak 2 — gerichte RemoteFM1-broncontrole
- Lees uitsluitend de expliciet relevante RemoteFM1-bronindex en gepinde bronbestanden die de repository noemt.
- Verifieer MIDI-berichtmapping voor 27 toetsen, knoppen, encoder-relative modes, MASTER en eventuele LED/schermfeedback.
- Onderscheid gedocumenteerd protocol van aannames en van daadwerkelijk op fysieke hardware geobserveerd gedrag.
- Controleer per relevant bestand de upstream-licentievermelding en hergebruikgrenzen; geen algemene licentieconclusie zonder bestandsniveau-bewijs.
- Houd de RemoteFM1/AUv3/host-bridge-laag gescheiden van de eigen M55-modulaire DSP-engine.

### Gemini-output
- Lever alleen een auditrapport/tekst aan de gebruiker of als voorgestelde feedbacktekst.
- Geen code, bestanden, commits, branches, PR's, merges of licentiewijzigingen.
- Geen nieuwe architectuur voorstellen die de bestaande M55 Pocket-richting of FM-1-hardwarebeperkingen negeert.

## 4. Gedeelde acceptatiecriteria

- Webplayer blijft de bestaande FM-1-layout tonen en is bruikbaar in landscape.
- Exact 27 toetsen blijven altijd noten spelen; toetsen worden niet hergebruikt als menunavigatie.
- Alle 13 bestaande patches blijven selecteerbaar en laden zonder regressie.
- Een zichtbare patchkabel correspondeert met een echte, gevalideerde DSP-route.
- STOP/PANIC beëindigt actieve noten en transport veilig; gate-release en voice-stealing zijn getest.
- De C-kern en JS-engine worden op overeengekomen scenario's vergeleken met meetbare toleranties.
- Firmwareclaims worden gelabeld als brongelezen, hostsim-getest, targetgebouwd of fysiek getest; deze statussen zijn niet onderling uitwisselbaar.
- Geen merge of flash zonder expliciete toestemming van de eigenaar.

## 5. Huidige status bij aanvang

- PR #26–#28 zijn losse prototypes en niet geïntegreerd in de hoofdengine.
- PR #30 beschrijft de System 55-vertical-slice, maar implementeert die niet.
- De firmwarebasis en callbackcontracten zijn gedeeltelijk brongelezen; hostsim-build en fysieke FM-1-test zijn niet aangetoond.
- UI-provenance is nog niet opgelost; onafhankelijke herschrijving van de twee UI-bestanden is de gekozen route.
- De gekozen licentiekoers voor nieuwe eigen M55-code is MPL-2.0, maar de root-LICENSE wordt niet geplaatst voordat provenance en hergebruikgrenzen zijn vastgesteld.

**Kort samengevat:** ChatGPT integreert en bouwt. Claude reviewt concrete implementaties en firmware-readiness. Gemini doet onafhankelijke, afgebakende audits en levert alleen feedback; Gemini schrijft niets in de repository.


## 4. Maintainer status update — 2026-12-17

### ChatGPT integration work
- Consolidated PR #36 and its 911 review-fix PR #37; merged the combined change to `main` as `eb4a4ee69bcde05ec13d04092bf078d8e4eda178`.
- Closed the duplicate/older standalone module proposals #26–#28 and the superseded PR #36. Their history remains available; unique ideas not included in the integrated patch model are documented in the closure comments.
- Added the compatibility-safe next-step design at `docs/911_EG_A_EG_B_INTEGRATION_PLAN.md`.
- Added GitHub Actions host validation at `.github/workflows/ci.yml`; main and PR #38 host-suite runs completed successfully.
- Merged PR #41/#42 for MIDI hardening and USB/BLE transport, stock/RemoteFM1 profile separation, MIDI OUT and V16 key-LED mirror.
- Merged PR #38 follow-up (`dc410c21a74fced3dcdfbd163a9a785ea0651e5e`) for absolute stock MIDI-learn defaults and profile-safe key-LED output. Host CI and GitHub Pages deployment passed; physical FM-1 validation remains open.

### Claude transport assignment — superseded
- The original USB-C/BLE-MIDI investigation requested from Claude in PR #38 was taken over by ChatGPT and is now integrated through PR #42 and PR #38.
- Claude should not duplicate or modify the merged transport files. A separate independent review may be requested later; hardware testing remains outstanding.

### Gemini boundary
- Audit and feedback only. No implementation branches, code edits, commits, PRs, merges or license changes.

### Maintainer constraints
- No firmware flash without explicit owner approval, stock backup and proven recovery route.
- No root `LICENSE` or SPDX headers until original UI provenance is resolved and the replacement UI is independently authored.
- No claim of physical USB/BLE, iOS Web MIDI or FM-1 compatibility without real-device verification.
