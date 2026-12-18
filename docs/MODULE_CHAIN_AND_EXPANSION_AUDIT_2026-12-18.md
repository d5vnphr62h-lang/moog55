# Moduleketen-audit en uitbreidingsvoorstel — 2026-12-18

## Status en bewijsgrenzen

Deze audit is uitgevoerd op de repository-branch `main` na merge van PR #45. De broncode is gelezen; de bestaande host-tests zijn de huidige testbasis. Dit document claimt geen luistertest, FM-1-targetbuild of fysieke hardwaretest.

## 1. Werkelijke DSP-moduleketen

| Module / functie | Huidige implementatie | Productieroute | Status |
|---|---|---|---|
| 921 / 921B VCO | Drie oscillatorcores in `engine-c/m55_dsp.c`; waveform, PWM, FM en pitchmodulatie | Ja, oscillator-output wordt naar de mixer gevoerd | In de engine geïntegreerd, maar nog geen zelfstandige 921-module/driver-bank |
| 903A noise | White/pink noise-generator in C-engine | Ja, als vierde input van 984 | Geïntegreerd als bron |
| 984 mixer | `modules/m55_984.c` | Ja, VCO1–3 plus noise worden via `m55_984_process_sample` opgeteld | Geïntegreerd |
| 904A LPF | Vierpolige ladderkernel achter `engine-c/modules/m55_904a.h/.c` (`m55_904a_init/process`) | Ja, na de 984 en vóór de 902 | Afzonderlijke module-API in production C; browser-equivalent blijft inline |
| 911 EG | `modules/m55_911.c/.h`, met onafhankelijke EG-A- en EG-B-state per stem | Ja, opt-in dual mode in C en browser AudioWorklet; schema 1 blijft legacy ADSR | Geïntegreerd in host-renderroutes; FM-1 editor en volledige trigger-/legato-verificatie blijven open |
| 902 VCA | `modules/m55_902.c` | Ja, `m55_902_gain()` wordt na de filter gebruikt | Geïntegreerd |
| FX | Web Audio buiten C-DSP | Alleen in webplayer | Niet firmware-ready |
| 904B / 914 / 911A / 961 / 962 | Niet aanwezig als werkende C-modules | Nee | Ontbreekt |

### Huidige hoorbare hoofdroute

`3 × 921B-achtige VCO + 903A noise → 984 summing → 904A-achtige 4-pole LPF → 902 gain stage → output`

Per stem blijven twee modi beschikbaar: legacy schema-1 patches gebruiken één ADSR-state; opt-in schema-2 dual mode gebruikt onafhankelijke EG-A- en EG-B-state. EG-A stuurt de 904A cutoff-contour; EG-B stuurt de 902 amplitude-contour. De C- en AudioWorklet-renderroutes roepen de 911-inspired primitive aan.

### Belangrijke nuance

De 984 en 902 zijn afzonderlijke C-helperfuncties die door de renderroute worden aangeroepen. De 904A-kernel is uit de engine gehaald en wordt via de expliciete C-module-API aangeroepen; de browser AudioWorklet heeft nog een inline equivalent. De drie 921-oscillatoren zijn actief, maar niet gemodelleerd als een volledige 921A-driver + meerdere 921B-bankarchitectuur. Dual EG is opt-in; schema-1 patches blijven op de oude ADSR.

De huidige 911 primitive is een lineaire delay/attack/decay/sustain/release-benadering. Ze is nog geen historisch exacte Moog 911-contour. De C/JS dual-envelope route en schema-2 parameters zijn aanwezig en host-getest; de volgende stap is de trigger-/gate-/legato-/panic-semantiek vollediger te verifiëren en de EG-A/EG-B bediening en patchgraph op het FM-1-scherm te implementeren.

## 2. Aanbevolen modulevolgorde

1. **911 integreren in productie-C-renderroute.** Begin met één backward-compatible contour per stem; behoud bestaande patches en vergelijk output tegen de bestaande ADSR.
2. **911A/dual EG-architectuur.** Voeg onafhankelijke EG-A en EG-B toe: minimaal één envelope voor VCF-CV en één voor VCA-CV. Later pas meerdere generators per voice indien CPU/RAM dit toelaten.
3. **904A als expliciete module-interface.** Houd de huidige filterkernel, maar isoleer parameters/state, CV-ingang en tests zodat de graph niet langer verborgen zit in de renderer.
4. **921-driver/oscillator-bank uitbreiden.** Onderzoek sync, PWM-daisy-chain, exponentiële en lineaire FM, oscillatorbank-routing. Niet doen alsof drie losse oscillatoren al de volledige 921A/921B-combinatie voorstellen.
5. **904B HPF en 914 filterbank.** Nodig om de gevonden System 55-patches met gescheiden LP/HP/filterbank-paden beter te benaderen.
6. **Patchbare signaalgraph.** Eén patchbron moet DSP en schermdiagram blijven voeden. Iedere getekende verbinding moet een hoorbaar/testbaar effect hebben.

## 3. Nieuwe patchbronnen gevonden

De Behringer SYSTEM 55 Quick Start Guide bevat een concrete sectie “System 55 Patches” met onder meer:

- Expressive Lead #1: drie 921B's, 904A, meerdere 911's, 911A delay en twee 902's; delayed vibrato.
- Space Rock: twee filter-/geluidspaden, inclusief 904A, 904B, noise en twee VCA's.
- Mellow Organ: drie 921B-golfvormen naar een 914-filterbank, plus aparte 904A- en 904B-percussieve componenten, met drie 902/911-paden.
- Expressive Lead #2: detuned VCO's, sub-LFO, 904A en extra bandpass/filterpad.
- Percussive Lead: twee PWM-oscillatoren, 904A en 923-filterpaden.
- Harmonic Sequence: twee harmonisch gerelateerde 8-staps 960-rijen, afzonderlijke 904A/904B-paden, twee 902's en drie 911's.

Bron: https://mediadl.musictribe.com/media/PLM/data/docs/P0ESS/SYSTEM-55_QSG_EN-2.pdf

De handleiding beschrijft patchtopologieën en instellingen, maar de bestaande M55-engine bevat niet alle genoemde modules. Daarom mogen we die patches niet één-op-één als volledig gereconstrueerd presenteren.

### Patchkandidaten en haalbaarheid

| Kandidaat | Wat kan hergebruikt worden | Ontbrekende blokken | Besluit |
|---|---|---|---|
| Expressive Lead #1 | drie VCO's, 904A, 902, LFO | 911A delay, meerdere onafhankelijke 911/902-paden | Goede kandidaat voor een duidelijk gelabelde “adapted” patch na dual-EG |
| Space Rock | VCO's, 903A-noise, 904A, 984, FX-delay | 904B HPF, tweede VCA/parallelle audiobus | Wachten op 904B/parallel-bus |
| Mellow Organ | drie VCO's, 984, 904A | 914 filterbank, 904B, meerdere 902/911-paden, 923 | Niet toevoegen als System 55-reconstructie vóór module-uitbreiding |
| Expressive Lead #2 | detune, LFO, 904A, envelope | 923 filters / tweede timbrepad | Mogelijke vereenvoudigde variant, duidelijk als aangepast labelen |
| Percussive Lead | twee PWM VCO's, 904A, 902 | 923-filterpad, onafhankelijke EG/VCA | Kandidaat na dual-EG en filteruitbreiding |
| Harmonic Sequence | bestaande 960-achtige transportbasis | twee onafhankelijke pitch-banken, 904B, twee VCA's en meerdere EG's | Eerst multi-lane/multi-bus architectuur |

**Patchbeleid:** behoud alle bestaande 13 patches, waaronder Pop Corn en Lucky Man. Voeg alleen nieuwe patches toe wanneer de signaalgraph daadwerkelijk klopt, elke getekende kabel de engine beïnvloedt en de test suite dit bewijst. Geef de herkomst per patch aan als HISTORICAL, RECONSTRUCTION of INSPIRED; vermeld ontbrekende hardwareblokken en reconstructiekeuzes expliciet.

## 4. Sequencer en arpeggiator — FM-1-firmware als primaire focus

De huidige webtransport bevat:
- FM1 Pattern Seq: 16 patronen × 16 stappen.
- Moog 960-modus: 3 rijen × 8 stages, stage NORMAL/SKIP/STOP en chain tot 24.
- Arpeggiator met UP/DOWN/INCL/EXCL/ORDER/RAND/REPEAT, octaven, gate, swing, tempo en latch.

De C-firmwaretransport ontbreekt nog. De browsertransport mag niet als firmwarefunctionaliteit worden beschouwd.

### Relevante FM-1-platforminformatie

De officiële M-VAVE `fm1_open`-repository documenteert V14 met acht tracks, step recording, tempo en MIDI-clockfunctionaliteit. Dit is een afzonderlijke open firmwarecodebase, niet hetzelfde als de stock firmware-release.

De officiële M-VAVE-forumrelease-notes voor stock firmware 016 beschrijven daarnaast acht timbrale parts, 20 stemmen totaal gedeeld over die parts, 16 patronen met maximaal 64 stappen en een 8-track arrangement. Dit zijn nuttige referenties voor de mogelijkheden en bediening van het apparaat, maar bewijzen niet dat onze eigen DSP-engine dezelfde CPU-, RAM- of polyfoniebudgetten heeft.

Bronnen:
- https://github.com/m-vave/fm1_open
- https://forum.m-vave.com/topic/23

### Voorstel voor eigen firmwaresequencer

**Fase T1 — C-transport parity**
- Port eerst de bestaande Pattern Seq, 960 en arp-logica uit `web/transport.js` naar C.
- Houd de eventqueue bounded en realtime-safe.
- Behoud exacte timing/gate-gedragingen en bestaande patches.
- Test deterministische transportparity op vaste klok, inclusief STOP/SKIP/CHAIN en Note On/Off ownership.

**Fase T2 — 64-staps patroonformaat**
- Ontwerp een versieerbaar patroonformaat voor 1–64 stappen.
- Behoud legacy 16-step patches zonder migratieverlies.
- 16 patterns per project kunnen blijven bestaan; RAM/flash-footprint eerst meten.
- Voeg per-step velocity/accent, gate, rest en tie toe; voeg probability/ratchet pas toe na CPU- en UI-budgettest.

**Fase T3 — multi-track**
- Onderzoek maximaal 8 interne tracks als ontwerpdoel, maar schaal eerst naar 2 en 4 tracks.
- Houd rekening met de eigen DSP-limiet van maximaal 8 stemmen in de huidige C-engine; de 20 stemmen van stock firmware 016 zijn niet automatisch beschikbaar voor onze engine.
- Track mute/solo, patroonselectie en arrangement/song mode moeten met de fysieke knoppen en het 240×240-display bedienbaar blijven.
- 27 toetsen blijven altijd pianotoetsen; nooit als menu.

**Fase T4 — performance**
- Live step record, overdub, quantize, pattern chaining en song arrangement.
- Interne clock eerst; externe clock/transport pas na een correcte firmware/MIDI-clock-adapter.
- Geen DAW-afhankelijkheid als voorwaarde voor deze functies.

**Arpeggiator-uitbreidingen**
- Latch en note-order ownership robuust maken.
- Octave range en pattern direction behouden.
- Later: per-step accent/gate, chord memory, scale quantizer, pattern record naar sequencer en arpeggio-to-sequence capture.
- Ratchets/probability alleen als de hardware-timing en eventqueue dit aantoonbaar toelaten.

## 5. Huidige firmware-prioriteiten

1. 911 productie-integratie + dual EG-routing.
2. 904A-module-interface en expliciete patchgraph.
3. 904B HPF en 914 filterbank ontwerp/implementatie.
4. C-transport: bestaande ARP, 16×16 Pattern Seq en 960 parity.
5. Patchschema uitbreiden met nieuwe modulepaden en gecontroleerde nieuwe patches.
6. 64-step patterns en multi-track in stappen van 2 → 4 → 8 tracks.
7. Libm-vervanging, WASM/SDK-build en realtime CPU/RAM-benchmark.
8. FM-1 emulator en targetbuild.
9. Echte hardware pas na herstelpad, backup en expliciete toestemming.

## 6. Harde grenzen

- Geen firmware flashen zonder expliciete toestemming en herstelplan.
- Geen wijziging van projectlicenties, firmwarelicenties of copyrightvermeldingen zonder toestemming.
- Geen overname van code uit GPL/SDK-bronnen zonder afzonderlijke licentieanalyse.
- Stock firmware 016, open firmware V14, RemoteFM1 en onze eigen M55-firmware blijven aparte doelplatformen.
- Geen hardwareclaims op basis van repositorytests of emulatorresultaten.
- Bestaande FM-1-layout, 27 pianotoetsen, 240×240-scherm, interne opslag en huidige patches behouden.
- GarageBand/AUv3 blijft een parallel platformspoor; het bepaalt niet de firmwaresequencer-roadmap.
