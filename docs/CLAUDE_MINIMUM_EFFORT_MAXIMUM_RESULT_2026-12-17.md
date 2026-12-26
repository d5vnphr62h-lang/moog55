# Claude-werkbrief — M55 Pocket: minimale inspanning, maximaal aantoonbaar resultaat

**Datum:** 2026-12-17  
**Basis:** `main` op `c3022e439960c034402b286f2f839b9f153a6062`  
**Doel:** één gerichte implementatieslag die de bestaande webplayer dichter bij een echte Moog System 55 brengt en tegelijk een realistische firmware-route voorbereidt.  
**Taal eigenaar:** Nederlands.

## 0. Lees dit eerst — opdracht in één zin

**Maak geen nieuwe generieke synthesizer en begin niet met flashbare firmware. Verifieer eerst de bestaande code en bouw één echte, hoorbare, patchgestuurde System-55-modulaire signaalketen in de bestaande FM-1-webplayer; lever daarna een concreet, klein firmware-proof-of-build plan met bewijs.**

De eigenaar wil een werkende Moog System 55-implementatie, niet alleen een FM-1-achtige interface, een verzameling losstaande modules of een klankbron met Moog-label.

## 1. Huidige stand — gecontroleerd op main

- Laatste main: `c3022e439960c034402b286f2f839b9f153a6062`. Werk op deze branch als basis; controleer eerst of main intussen veranderd is.
- Webplayer: `dist/m55-pocket.html` en `web/`; v0.7, FM-1-geïnspireerde bediening, 27 speeltoetsen F3–G5, 240×240 LCD, 13 JSON-patches, browseraudio, ARP, eigen 16×16-patternsequencer en aparte 960-modus. De UI kan in headless Chromium worden getest.
- De FM-1-achtige bediening is niet hetzelfde als echte FM-1-firmware. Zeven encoder-detent-ingangen plus aparte MASTER, twaalf functietoetsen, 27 toetsen. Web MIDI/FM-1-invoer is niet op fysieke hardware geverifieerd; terugkoppeling naar LEDs/LCD is niet bewezen. iPhone Safari biedt geen Web MIDI.
- De huidige browser-DSP is een vaste syntharchitectuur met VCO1–3, ruis, mixer, filter, envelope, VCA, LFO en kabel/CV-modellering. Het modulaire diagram en de kabeldata zijn nuttig, maar dit is nog geen volledige instantiegebaseerde System 55-patchgraph.
- De fidelity-notitie zegt expliciet dat er niets naast een echte System 55 is beluisterd. De huidige envelope is ADSR-achtig (`911*`), niet de historische 911-contour. De huidige 904A is een digitale 4-pole ladderbenadering, geen gevalideerde circuitreconstructie. De 921-bank, 904B/914 en diverse modules ontbreken of zijn slechts gedeeltelijk gemodelleerd.
- `engine-c/` is een C11 DSP-engine met 8 stemmen, D5/D6, extra JS-functies en host-pariteit. Het is géén FM-1-app, géén SDK-build en géén flashbaar firmware-image. De `libm`-vervanging, C-transport, patchtabellen, target-adapter, SoC-timing en hardwaretest zijn niet af.
- `dsp-c/` v0.3.1 is de bevroren referentie: niet wijzigen.
- PR #16 bevat een aparte experimentele modulegraph, maar is niet geïntegreerd in de productie-webplayer en heeft bekende hiaten: allocaties per sample, 904A-placeholder en onvolledige module-/portsemantiek. Gebruik het als onderzoeksmateriaal, niet als bewezen implementatie.
- PR #26–#28 bevatten losse 911-, 984- en 902-prototypes. Ze zijn niet in de hoofdengine/patchschema geïntegreerd. PR #28 en #29 tonen momenteel merge-conflicten/mergeability false; niet forceren.
- PR #29 documenteert serieuze problemen in de door Gemini geleverde C11-enginekandidaat: allocatie/leak in renderpad, niet-atomische SPSC-indexen, sample-offsets genegeerd, graph niet gebruikt voor renderen en polyfonie/pitch-routing onjuist. Niet als firmwarebasis gebruiken vóór reparatie en regressietests.

## 2. Wat is nu wél een firmware?

**Antwoord: nog geen firmware die klaar is om op de FM-1 te flashen.**

Er is C-DSP-broncode, maar nog geen bewezen minimale FM-1-app die:
1. tegen een exacte, vastgepinde SDK/toolchain bouwt;
2. de juiste FM-1 audio-callback, input en display-API gebruikt;
3. de bestaande M55-patches en engine integreert;
4. binnen RAM/flash/CPU- en realtimegrenzen blijft;
5. in emulator/target build wordt gevalideerd;
6. pas daarna op fysieke hardware getest wordt.

Er zijn twee verschillende firmware-routes in de documentatie: de officiële M-VAVE SDK en `fm1-base`. Meng hun API's, audio-blockgroottes of licenties niet. De eerder gelezen `fm1-base`-template had `APP_BLOCK 256u`; oudere SDK-notities noemen 128 frames. Verifieer de actuele gekozen SDK-bron rechtstreeks voordat je code schrijft. Geen veronderstelde callbackgrootte.

**Geen firmware flashen.** Eerst stock-back-up, herstelprocedure en een reproduceerbaar target-build-/recoverybewijs. Geen hardwareclaims op basis van host- of browserresultaten.

## 3. Prioriteit A — één echte System 55 vertical slice in de webplayer

Werk in de bestaande `web/`-architectuur; vervang de UI niet. Kies één end-to-end patch en maak de signaalroute werkelijk modulegebaseerd.

### Vereiste keten

Implementeer en documenteer ten minste:

`950 Keyboard/Gate → 921 VCO → 984 Mixer → 904A Ladder Filter → 902 VCA → Output`

Met daarnaast:
- onafhankelijke 911-contouren voor filter en amplitude (niet één gedeelde ADSR);
- 903A noise als afzonderlijke bron naar 984;
- minimaal twee onafhankelijke VCO-instanties die tegelijk hoorbaar zijn en afzonderlijk te patchen zijn;
- 921LF alleen als expliciet gemodelleerde low-frequency toepassing van de 921, niet als historische aparte LFO-module;
- echte audio-, CV-, gate- en trigger-portsemantiek; signaaltype en schaal moeten per port zijn gedefinieerd;
- de getekende kabels, patch JSON, engine graph en LCD moeten exact dezelfde verbindingen beschrijven.

De eerste slice mag beperkt zijn tot deze modules. Markeer ontbrekende modules als ontbrekend; simuleer geen ongeïmplementeerde modules alsof ze echt werken.

### Acceptatie

1. Eén patch JSON bouwt zowel de graph als de LCD-weergave; geen dubbele hardcoded routings.
2. Een kabel toevoegen, verwijderen, ompolen of attenueren verandert de daadwerkelijke audio-uitgang overeenkomstig.
3. Twee VCO's leveren gelijktijdige, afzonderlijk instelbare signalen; meerdere toetsen werken werkelijk polyfoon.
4. EG-filter en EG-amplitude zijn onafhankelijke 911-instanties.
5. De 984 ontvangt meerdere onafhankelijke ingangen; 903A-ruis kan afzonderlijk worden gemengd.
6. 904A is 4-polig in het audiopad; geen 1-pole placeholder. Documenteer wat gemeten/afgeleid/gemodelleerd is en welke historische gegevens ontbreken.
7. 902 is een echte gain-control-stage in de keten.
8. Tests bewijzen dat elke getekende kabel effect heeft en dat niet-aangesloten kabels geen effect hebben.
9. Geen heapallocatie per sample/audioframe. Geen onbeheerde state of niet-deterministische UI/engine-splitsing.
10. De bestaande 13 patches blijven intact en laden nog steeds. Geen stille wijziging van patchidentiteit, herkomst of historische claims.
11. `sh tests/run_all.sh` plus nieuwe graph-/moduletests slagen. Rapporteer exacte commando's en resultaten.

Als volledige graph-implementatie in één sessie te groot is: lever de kleinste bovenstaande verticale slice volledig werkend, en beschrijf de volgende module als concrete vervolgtaak. Lever geen los modulepakket zonder werkende integratie.

## 4. Prioriteit B — werkelijke System 55-fideliteit

Gebruik de 1974-modulecatalogus en de bestaande documentatie als eisenlijst, maar verifieer modulefeiten en circuitclaims tegen primaire handleidingen/schema's waar beschikbaar. Scheid:
- **historisch bevestigd**;
- **digitale benadering**;
- **nog niet geïmplementeerd**;
- **niet geverifieerd**.

Maak geen marketingclaims als "authentieke System 55-emulatie" zolang de 921-bank, 911-contour, 904A-respons, 984/902-semantiek en relevante patchroutes niet voldoende gevalideerd zijn. Geef per module testbare criteria: frequentiebereik, tracking, waveform/spectrum, filterrespons/resonantie, contourstappen/timing, gain/overdrive, CV-schaal en trigger/gategedrag.

## 5. Prioriteit C — firmware readiness proof, niet meteen firmware schrijven

Na of parallel aan de browser-slice: lever alleen een kleine technische feasibility-commit/rapport:
- kies één firmwarebasis (officiële SDK óf fm1-base) en motiveer met bronverwijzingen;
- pin exacte upstream HEAD, submodule SHA, toolchainversie en hashes;
- bewijs licentie/provenance van elk hergebruikt bestand; houd GPL-only code buiten MPL-core tenzij eigenaar vooraf anders beslist;
- bouw een minimale lege FM-1-app volgens de actuele upstream-template, zonder M55-DSP;
- bouw host/browser target indien ondersteund en daarna een echte firmware-artifact als de toolchain beschikbaar is;
- rapporteer de callback/blockgrootte, geheugenlimieten, audio-ISR-regels, display/input-API's en opslagmechaniek met bronpad + regelverwijzing;
- geen BLE/USB/MIDI/flash-/recoveryclaims zonder targetbewijs.

Als de buildomgeving niet beschikbaar is, lever dan een reproduceerbaar buildscript en exact blokkerend bewijs; verzin geen geslaagde build.

## 6. Niet doen

- Niet mergen, rebasen of sluiten van bestaande PR's zonder expliciete toestemming van de eigenaar.
- Niet op `main` werken; werk op deze branch en lever één overzichtelijke PR.
- Niet `dsp-c/`, de 13 bestaande patches, of de FM-1-layout/27 toetsen herschrijven.
- Geen generieke synth als vervanging voor de System 55.
- Geen extra effecten/ARP/GUI-versiering vóór de modulaire signaalroute correct is.
- Geen GPL RemoteFM1-code, Ableton Link of proprietary SDK-binaries overnemen zonder licentiecontrole.
- Geen root LICENSE/relicensebesluit nemen.
- Geen firmware flashen.
- Geen "werkt op iPhone/FM-1" zeggen zonder echte test.

## 7. Werkwijze met minimaal contextverbruik

1. Lees dit document en `README.md`, `ROADMAP.md`, `docs/SYSTEM55_GAP.md`, `docs/SYSTEM55_FIDELITY.md`, `docs/FM1_VS_M55_MAPPING.md`.
2. Controleer `main` en open PR's op nieuwe commits. Neem geen oude SHA's blind over.
3. Inspecteer `web/model.js`, `web/m55-worklet.js`, `web/lcd.js`, `patches/*.json`, tests en PR #16/#26–#29. Schrijf eerst een korte gap-analyse van maximaal 10 punten.
4. Implementeer Prioriteit A; voer tests uit en voeg regressietests toe.
5. Werk uitsluitend op deze branch. Eén PR met concrete code, tests en bijgewerkte statusdocumentatie.
6. Laat de eigenaar de PR beoordelen; merge niet zelf.

## 8. Vereist eindresultaat

Lever in de PR-beschrijving:
- wat nu daadwerkelijk werkt;
- welke System 55-modules en signaaltypen echt in de rendergraph zitten;
- testcommando's en volledige uitslagen;
- screenshots van de webplayer (desktop en mobiele viewport);
- bekende beperkingen en welke modules nog ontbreken;
- firmware readiness als één van: **niet begonnen / skeleton gebouwd / emulator gevalideerd / target-artifact gebouwd / fysieke hardware getest**;
- lijst van gewijzigde bestanden en licentieherkomst;
- één concrete eerstvolgende stap.

**Definitie van succes:** de bestaande FM-1-webplayer speelt minstens één echte, patchgestuurde System 55-achtige modulaire signaalketen af, waarvan de zichtbare kabels overeenkomen met de hoorbare engine. Firmware wordt pas als gereed beschouwd wanneer de afzonderlijke targetcriteria bewezen zijn.
