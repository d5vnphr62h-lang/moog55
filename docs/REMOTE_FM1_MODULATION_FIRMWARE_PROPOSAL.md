# Voorstel: RemoteFM1-integratie, volledige Moog-modulatie en flashbare FM-1-firmware

**Status:** voorstel / ontwerpbesluit — nog geen implementatie of hardwareclaim  
**Doelrepository:** `d5vnphr62h-lang/moog55`  
**Referentieproject:** [Quixotic7/RemoteFM1](https://github.com/Quixotic7/RemoteFM1)  
**Uitgangspunt:** M55 Pocket v0.7 en de bestaande `engine-c/`, `patches/*.json`, `web/` en tests.

## 1. Besluit in één zin

Stop met het opnieuw bouwen van FM-1-infrastructuur. Onderzoek en hergebruik de bewezen RemoteFM1-protocol- en hostcomponenten waar licenties en platformen dat toelaten, terwijl M55 een eigen, complete Moog-georiënteerde modulatie-engine behoudt die uiteindelijk als echte, herstelbaar flashbare firmware op de M-VAVE FM-1 kan draaien.

Dit document is het gedeelde werkcontract voor Claude, Gemini, ChatGPT/Codex, Copilot en menselijke ontwikkelaars. De primaire RemoteFM1-bronindex en protocolcorrecties staan in [docs/REMOTEFM1_SOURCE_INDEX_AND_PROTOCOL_AUDIT.md](REMOTEFM1_SOURCE_INDEX_AND_PROTOCOL_AUDIT.md); lees die vóór protocolimplementatie. Lees ook `README.md`, `HANDOVER.md`, `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md` en Issue #4.

## 2. Niet-onderhandelbare productdoelen

1. **Einddoel is flashbare standalone firmware.** De webplayer is een ontwikkel-, test- en demonstratiehost, niet het eindproduct.
2. **Dezelfde synth-engine en patchdata** moeten bruikbaar zijn in webplayer, native firmware en eventuele AUv3-host. Host-adapters mogen verschillen; synthgedrag en patchsemantiek niet.
3. **Volledige, echte modulatie.** Geen cosmetische patchkabels, beperkte hardgecodeerde endpoints of kabels die alleen een parameterwaarde visueel veranderen. Elke getekende verbinding moet een echte, meetbare signaal- of eventroute zijn.
4. **Volledige module-instanties.** Het ontwerp mag niet vastzitten aan één filter, één envelope of één VCA per stem. Meerdere instanties en vrije patching zijn architectuurvereisten.
5. Behoud de FM-1-vormfactor: landscape, 240×240 display, exact 27 pianotoetsen F3–G5, bestaande encoders/knoppen, interne opslag en geen SD-kaart.
6. Behoud de bestaande werkende patches, sequencers, arpeggiator en UI tijdens de uitbreiding. Geen regressies of vereenvoudiging om een demo groen te krijgen.
7. Geen hardware-, MIDI-, audio- of flashclaim zonder reproduceerbare test op de echte FM-1.

## 3. RemoteFM1: hergebruiken in plaats van herschrijven

RemoteFM1 is een referentie-implementatie voor de fysieke FM-1 als extern bedieningspaneel van een host. Het project bevat onder meer:

- `web/remote/remote.js`: RemoteFM1 browserhost met Web MIDI/SysEx en WebUSB, discovery, sessies, reconnect, status en panel-events.
- `host/src/{codec,screen,panel,session}.c` en `host/include/rfm/`: portable protocol/session-code.
- `proto/rfm1.h`: protocolconstanten, capabilities en berichtindelingen.
- `web/site/js/fm1-link.js` en bijbehorende panel-code: integratie van fysieke bediening met de host-UI.
- `web/engine/API.md`: voorbeeld van een host/engine-contract met panel-input, labels, audio-rendering en firmware-engine-adapters.

Bronnen:
- [RemoteFM1 repository](https://github.com/Quixotic7/RemoteFM1)
- [RemoteFM1 web host](https://github.com/Quixotic7/RemoteFM1/tree/main/web/remote)
- [Portable host core](https://github.com/Quixotic7/RemoteFM1/tree/main/host)
- [Protocol header](https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h)
- [Protocoldocumentatie](https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md)
- [Engine API](https://github.com/Quixotic7/RemoteFM1/blob/main/web/engine/API.md)
- [Licenties per component](https://github.com/Quixotic7/RemoteFM1/blob/main/LICENSING.md)

### 3.1 Eerst een licentie- en compatibiliteitsmatrix

RemoteFM1 documenteert verschillende licenties per map/bestand. De portable host-core en protocolonderdelen zijn in de huidige licentieverklaring MPL-2.0 vanaf de genoemde datum; `web/remote/` en grote delen van de webapp zijn GPL-3.0-only. Historische commits kunnen een andere licentie hebben.

Voor elke kandidaatfile moet de integratie-PR vastleggen:
- exact bestand en upstream commit SHA;
- SPDX/licentie volgens die commit, niet alleen de huidige README;
- of we het bestand ongewijzigd vendoren, als dependency/submodule gebruiken, of alleen het protocol/API-contract implementeren;
- verplichte copyright-, licentie- en source-notices;
- gevolgen voor distributie van de volledige M55-app/firmware.

**Niet doen:** code kopiëren voordat de licentie is gecontroleerd. Geen aanname dat de hele RemoteFM1-repository MPL is.

### 3.2 Gewenste adaptergrens

Maak een eigen M55-adapterlaag met een kleine, gedocumenteerde API. Namen zijn voorlopig:

- `fm1_transport_open()`, `fm1_transport_close()`
- `fm1_poll_panel()` / callback voor key, button, encoder, MASTER en touch/velocity indien ondersteund
- `fm1_display_submit(frame)`
- `fm1_leds_submit(state)`
- `fm1_transport_status()`

De webadapter mag RemoteFM1 hostcode gebruiken waar dat licentietechnisch kan. De native firmwareadapter moet de FM-1 SDK/board drivers gebruiken en niet afhankelijk zijn van Web MIDI, WebUSB, DOM of browser timers.

De audio callback / AudioWorklet mag nooit afhankelijk worden van een USB/BLE-protocolsessie. Panel- en displayverkeer lopen buiten de realtime audio-thread via begrensde queues of atomische snapshots.

### 3.3 Platformgrenzen expliciet houden

- Browser op desktop/Android: Web MIDI SysEx en WebUSB alleen waar browser/device dit ondersteunen en toestemming is gegeven.
- iOS Safari: geen Web MIDI/SysEx of WebUSB als algemene aanname; touch-bediening blijft beschikbaar. Onderzoek native iOS/AUv3 afzonderlijk.
- RemoteFM1 firmware op de fysieke FM-1 is een voorwaarde voor de RemoteFM1-remote-protocolroute. Dat is niet hetzelfde als M55 standalone firmware.
- RemoteFM1-audio-over-Bluetooth is een optionele hostfunctie met eigen firmware/capability-eisen; behandel dit niet als vervanging voor de native M55-audio-engine of als gegarandeerde low-latency audioverbinding.


### 3.4 RemoteFM1 is óók al een AUv3-instrument voor GarageBand

Dit is een expliciete hoofdroute voor M55 Pocket en mag niet worden weggelaten uit het ontwerp.

De RemoteFM1-app bestaat niet alleen als remote bediening of browserhost: de officiële iOS/iPadOS-app biedt ook een AUv3-instrument dat als instrument in GarageBand, Logic Pro, AUM en andere AUv3-hosts kan worden geladen. De App Store-beschrijving vermeldt dat de AUv3-instantie MIDI van de host ontvangt, met de hostklok kan synchroniseren en per instantie snapshots van het firmwaregeheugen met het muziekproject bewaart. Zie de RemoteFM1 App Store-vermelding (https://apps.apple.com/es/app/remotefm1/id6827935496) en de RemoteFM1-repository (https://github.com/Quixotic7/RemoteFM1).

**Voorkeursroute voor GarageBand:**
1. Onderzoek eerst hoe M55 als ondersteunde RemoteFM1-firmware kan worden aangeboden en geladen in de bestaande RemoteFM1-AUv3.
2. Gebruik GarageBand als AUv3-host: GarageBand levert MIDI-noten en hosttransport/klok; RemoteFM1 voert de M55-firmware uit en levert de audio terug aan de instrumenttrack.
3. Behoud de mogelijkheid om een fysieke FM-1 via de door RemoteFM1 ondersteunde USB- of BLE-verbinding als bedieningspaneel te gebruiken, voor zover de iOS-app en de gekozen firmware/capabilities dat ondersteunen.
4. Verifieer projectherstel: een GarageBand-project moet de juiste M55-instantie en bijbehorende firmware-state/snapshot terughalen.
5. Test dit op een echte iPhone/iPad met GarageBand: laden, MIDI-noten, audio-uitvoer, meerdere instanties, klok/sync, state save/restore, latency en langdurige stabiliteit.

**Belangrijke technische onderzoeksvraag:** RemoteFM1 documenteert dat de iOS-app .rfm1-firmwares uitvoert; de repository beschrijft .rfm1 als firmwarecode gebouwd naar WebAssembly, terwijl de host ook native cores en andere firmwarepakketten kent. Onderzoek daarom of M55 via de gepubliceerde firmware-author workflow (RemoteFM1Metadata.json en de ondersteunde build/releaseketen) als .rfm1 kan worden gebouwd en door de bestaande AUv3 kan worden geladen. Verifieer de exacte API, audio-interface, MIDI/clock-events, geheugenlimieten, DSP-prestaties en licenties. Ga er niet van uit dat een willekeurige HTML-webplayer, C-binary of .fwsc-bestand automatisch als AUv3-instrument werkt.

**Architectuurkeuze:** bouw niet meteen een tweede, eigen AUv3-plugin als eerste stap. De bestaande RemoteFM1-AUv3 is de voorkeursintegratie zolang de M55-engine er aantoonbaar in kan draaien met volledige audio- en modulatiefunctionaliteit. Een aparte native M55-AUv3 blijft een fallback als de firmware-author/API-route technisch of licentieel niet volstaat. Dit staat los van het uiteindelijke doel: native, flashbare standalone M55-firmware op de FM-1.

## 4. De Moog-modulatie is een kernvereiste, geen latere luxe

De huidige M55 Pocket is een werkende eerste synth, maar Issue #4 documenteert dat de huidige graph en modulecatalogus nog geen volledige modulaire System 55-architectuur vormen. Deze beperking moet expliciet worden opgelost vóór we het project als volledige System 55-emulatie beschouwen.

### 4.1 Bron-gecontroleerde modulecatalogus

Maak eerst een module- en poortcatalogus op basis van primaire handleidingen, technische documentatie en betrouwbare historische bronnen. Scheid:
- **historisch gedocumenteerd:** module en poortgedrag bevestigd door bron;
- **gereconstrueerd:** gedrag afgeleid uit meerdere bronnen of metingen;
- **modern hulpmiddel:** FM-1-sequencer, arpeggiator, effecten of utilities die niet als historische System 55-module worden gepresenteerd;
- **onbevestigd:** nog niet voldoende bewijs.

Onderzoek in ieder geval de relevante System 55-families, voor zover ze in de gekozen configuratie zijn gedocumenteerd:
- 921A oscillator driver en 921B oscillators;
- 921/921A/921B sync-, FM-, PWM- en oscillatorbesturing waar bronmatig bevestigd;
- 903A noise;
- 904A ladder low-pass, 904B high-pass en 904C filter controller;
- 914 fixed filter bank;
- 911 envelope generator en eventuele 911A-varianten;
- 902 VCA;
-  CP3/CP3A/984 mixers waar passend bij de bronconfiguratie;
- 960 sequencer met 961 interface en 962 sequential switch;
- multiples, attenuators, inverters, trigger/gate utilities, sample-and-hold en externe CV/clock utilities waar historisch gedocumenteerd of duidelijk als moderne uitbreiding gemarkeerd.

Dit is een onderzoekslijst, geen claim dat elk item in elke System 55-configuratie zat. Leg aantallen en configuratie vast per bron.

### 4.2 Minimaal vereiste signaal- en modulatiesemantiek

De generieke graph moet expliciete poorten hebben met signaaltype, eenheid/schaal, polariteit, bereik, multipliciteit, poly/global scope en audio-rate/control-rate/event-rate:

**AUDIO**
- meerdere audio-ingangen en -uitgangen per module waar de hardware dat ondersteunt;
- echte sommatie/mixers, attenuatie en level control;
- audio-rate modulatie waar van toepassing (FM, ring modulation als moderne of bron-onderbouwde module);
- correcte gain staging, clippingbeveiliging en feedbackbeleid.

**CV**
- pitch CV met expliciete 1 V/oct-semantiek en calibratie;
- lineaire en exponentiële FM als afzonderlijke modi waar ondersteund;
- PWM, filter cutoff/resonance, VCA amplitude, oscillator pitch en modulatiebestemmingen;
- attenuator, inverter en attenuverter met schaal, offset en polariteit;
- CV-summing, multiples, tracking/keyboard CV en sample-and-hold;
- LFO/oscillatorfrequentie, golfvorm en modulatie-intensiteit.

**GATE / TRIGGER**
- gate high/low en trigger-edge als verschillende betekenissen;
- envelopes kunnen starten, retriggeren en release uitvoeren volgens gekozen trigger/gate-modus;
- sequencer clock, reset, advance, stop/skip en externe clock/trigger;
- geen gate/trigger als zomaar een float-modulatiebron behandelen.

**MODULATIEBRONNEN**
- meerdere onafhankelijke envelopes per patch/voice, met configureerbare contourparameters en retrigger/loop-opties waar van toepassing;
- meerdere LFO's en audio-oscillatoren als modulatiebron;
- noise/random, S&H en externe CV;
- keyboard velocity, aftertouch/pressure en mod-wheel/MIDI CC als expliciete bronnen wanneer de host ze aanbiedt.

**BESTEMMINGEN**
- elke moduleparameter die volgens de catalogus modulateerbaar is, moet als getypeerde destination beschikbaar zijn;
- meerdere modulatiebronnen naar één bestemming met expliciete somming/attenuatie;
- één bron naar meerdere bestemmingen (fan-out/multiples);
- modulatiebedragen en polariteit moeten zichtbaar, opslaanbaar en reproduceerbaar zijn.

### 4.3 Graph-runtime: geen hardgecodeerde kabeltabel

Ontwerp één generieke graph die:
- meerdere instanties van hetzelfde moduletype ondersteunt;
- poorten op stabiele IDs identificeert, niet op UI-index of hardgecodeerde VCO1/VCF/EG-enums;
- verbindingen valideert op type, eenheid, scope, multipliciteit en feedbackregels;
- AUDIO/CV/GATE/TRIGGER met verschillende runtime-paden afhandelt;
- connect/disconnect live veilig kan toepassen op block boundaries;
- feedbackloops detecteert of alleen gecontroleerde feedback met expliciete delay/stabiliteit toestaat;
- exact dezelfde patchdefinitie voedt: editor, LCD, JS-DSP, C-DSP en opgeslagen preset;
- serialisatieversies en migraties heeft voor bestaande 13 patches.

Elke kabel op het 240×240-display moet een echte runtime-verbinding voorstellen. Elke actieve DSP-verbinding moet inspecteerbaar zijn vanuit de patchdata.

### 4.4 Modulatietests en acceptatie

Voeg geautomatiseerde tests toe voor:
- ieder gepubliceerd poortpaar en elk signaaltype;
- ongeldige verbindingen, multipliciteit en units/schaal;
- fan-out, meerdere bronnen naar één bestemming en attenuvertergedrag;
- connect/disconnect met aantoonbare verandering in audio/CV/event output;
- 1 V/oct, lineaire/exponentiële FM, PWM, sync en keyboard tracking;
- envelope gate/retrigger/release;
- S&H clocking en random/noise determinisme waar van toepassing;
- audio feedback/stability en clipping;
- meerdere instanties van oscillator, filter, EG, VCA, mixer en utility;
- graph serialization roundtrip en migratie van oude patches.

Voor elke modulefunctie moet de matrix aangeven: catalogus, UI, JS-DSP, C-DSP, firmware target, test en bronstatus. Een module is niet “geïmplementeerd” omdat hij alleen in de UI voorkomt.

## 5. Eén engine voor web en flashbare firmware

### 5.1 Canonieke dataflow

Behoud het bestaande principe en maak het sterker:

`patches/*.json` (canonieke patchdata) → gevalideerde module/poortgraph → JS-host en C-runtime → LCD/UI uit dezelfde graph.

Voor firmware wordt dezelfde patchstructuur naar een versievaste compacte representatie omgezet. Geen handmatig gedupliceerde C-preset-tabellen naast JSON; genereer C-tabellen uit de canonieke bron en test de roundtrip.

### 5.2 C-engine als firmwarekern

- `engine-c/` blijft de ontwikkelbasis voor de portable C-engine; `dsp-c/` blijft de ongewijzigde referentie tenzij een expliciete reviewbeslissing anders bepaalt.
- Port de volledige modulatiegraph en transport naar C, niet alleen de huidige drie-VCO/één-EG-demo.
- Behoud JS↔C parity per DSP- en graphscenario. Toleranties mogen niet stilzwijgend worden verruimd.
- Audio callback: geen heapallocaties, blocking locks, file/network I/O of onbegrensde loops; queues begrensd; worst-case CPU/RAM meten op target.
- Sample rate en block size komen van de host/SDK, niet hardcoded uit de webdemo.
- Scheid realtime audio, UI/render, MIDI/transport, storage en hardware I/O.

### 5.3 Firmware build- en packagepad

Onderzoek de officiële M-VAVE FM-1 SDK en buildchain als primaire route. Lever uiteindelijk:
- reproduceerbare buildinstructies en toolchainversies;
- board/SoC/flash/RAM-target en memory map, bevestigd met officiële SDK of echte build;
- native firmware entry point en audio callback;
- fysieke key/encoder/button input en 240×240 display driver;
- USB/BLE MIDI transport;
- interne flash opslag voor patches/settings, met wear management en recovery;
- build artifacts in het door de officiële bootloader ondersteunde formaat;
- checksum/hash en versie-informatie;
- installatie- en herstelhandleiding vanaf iPhone/Android alleen als de officiële bootloader/protocol dit ondersteunt.

**Niet gokken:** `.rfm1`, `.fwsc`, OTA, UF2, BIN of een iPhone-flashroute zijn geen bewezen M-VAVE firmwareformaten totdat ze door SDK/bootloader-bron of een echte test bevestigd zijn. RemoteFM1's `.rfm1` is niet automatisch het formaat voor standalone M55 firmware.

### 5.4 Flashveiligheid — harde release gates

Geen flash op het toestel vóór alle volgende stappen zijn bewezen:
1. exacte hardwarevariant/SoC/flashconfiguratie vastgesteld;
2. officiële firmwarebuild voor die target reproduceerbaar;
3. originele firmware/back-up en herstelmethode beschikbaar;
4. recovery/bootloaderprocedure getest zonder risico op permanent verlies;
5. minimaal firmwarebeeld met display, toetsen en audio in emulator/target build getest;
6. checksum, versie, flashadres en packageformaat gevalideerd;
7. eigenaar geeft expliciet toestemming voor de eerste fysieke flash.

Nooit een flashbestand aanbieden als “klaar” wanneer het alleen compileert voor een host of emulator.

## 6. Hostarchitectuur

Houd drie hosts gescheiden van de engine:

1. **Webplayer:** huidige standalone Pages build, browser touch en waar ondersteund RemoteFM1.
2. **Native FM-1 firmware:** eigen SDK/board-adapter, zelfde C-engine en patchdata.
3. **GarageBand/AUv3:** eerst de bestaande RemoteFM1-AUv3 als instrumenthost voor M55 onderzoeken en gebruiken als dit haalbaar is. GarageBand levert host-MIDI en hostklok; de AUv3 levert synth-audio terug en moet firmware-state per project kunnen bewaren/herstellen. Alleen wanneer M55 niet als ondersteunde RemoteFM1-firmware in de AUv3 kan draaien, ontwerpen we een afzonderlijke native M55-AUv3. Test GarageBand-transport en opnamegedrag op echte iOS/iPadOS-hosts; MIDI CC is geen gegarandeerd REC-commando.

Een engine-interface moet ten minste ondersteunen:
- create/destroy engine instance;
- audio render met host sample rate/block size;
- get/set patch state;
- get module/port catalog and graph snapshot;
- connect/disconnect;
- parameter events met sample/frame timestamp;
- MIDI note, CC, pitch bend, aftertouch en transport events;
- bounded telemetry/meter output;
- preset serialize/deserialize;
- capability/version reporting.

## 7. Gefaseerde uitvoering

### Stap 0 — Baseline en broncontrole
- checkout actuele `main` en controleer open PR's/branches;
- run `sh tests/run_all.sh` en leg output + commit SHA vast;
- lees Issue #4 en bestaande firmware-roadmap;
- maak RemoteFM1 file-by-file licentiematrix en API/feature matrix;
- maak historische module/poortcatalogus met primaire bronnen.
**Geen productcode wijzigen.**

### Stap 1 — Architectuur-PR
- voeg een ontwerp toe voor `fm1-remote-adapter`, generieke graph ABI en firmware host boundary;
- specificeer protocoldataflow en platformbeperkingen;
- specificeer flashable firmware gates;
- lever capability matrix voor alle modulatievereisten.
**Geen productcode wijzigen.**

### Stap 2 — RemoteFM1 adapter verticale slice
- kies na licentiecontrole één route (portable core + eigen backend, of compatibele bestaande webadapter);
- implementeer connect/disconnect, 27 keys, buttons, encoders, MASTER en status;
- tests met mocks/fake unit; geen claims van fysieke hardwaretest.
- aparte PR.

### Stap 3 — Display en LED terugkoppeling
- verzend de FM-1 schermframes en LEDs via de gekozen protocolroute;
- meet frame rate, BLE payload, ACK/timeouts en reconnect;
- test USB en BLE afzonderlijk waar echte hardware beschikbaar is.
- aparte PR.

### Stap 4 — Generieke modulatiegraph en verticale slices
- eerst graph contract + validators + tests;
- daarna per modulefamilie: oscillator/CV, mixers/utilities, filters, envelopes/VCA, sequencer/event utilities;
- elke slice levert JS én C, parity en patches die het nieuwe gedrag aantonen;
- behoud oude patches via migratie.
- aparte PR's, geen big-bang rewrite.

### Stap 5 — Portable firmwarekern
- port graph runtime, DSP en transport naar C;
- target memory/performance profiling en sanitizer tests;
- emulator/SDK target build.
- aparte PR's.

### Stap 6 — Flashbare firmware
- board drivers, storage, display, input, MIDI, audio;
- reproduceerbare package en recovery;
- release alleen na gates uit §5.4 en expliciete eigenaarstoestemming.

## 8. Verplichte rapportage voor Claude, Gemini, ChatGPT en Copilot

Elke AI/ontwikkelaar moet in de repository rapporteren, niet alleen in een chat:

- commit SHA en branch waarop is gewerkt;
- exacte bestanden gelezen/gewijzigd;
- upstream RemoteFM1 commit SHA en licentie per overgenomen bestand;
- bron-URLs en relevante passages voor Moog-module/poortclaims;
- tests werkelijk uitgevoerd met commando en ruwe uitkomst;
- wat alleen statisch is gelezen;
- wat niet kon worden getest;
- open technische vragen en risico's;
- PR-link en diff.

Gebruik 🟢 alleen voor zelf uitgevoerde tests, 🔵 voor statische broninspectie en ⬜ voor niet gedaan. Geen stilzwijgende wijzigingen op `main`; alle code via feature branches en PR's. Geen PR mergen zonder toestemming van de eigenaar.

## 9. Definitie van “klaar”

M55 Pocket is pas klaar als:
- de FM-1 de echte bediening en displayfeedback bidirectioneel ondersteunt;
- de modulecatalogus en poorten brongecontroleerd zijn;
- alle geadverteerde modulatiepoorten werkelijk in de JS- en C-engine bestaan en getest zijn;
- patchkabels daadwerkelijk audio/CV/gate/trigger verbinden;
- meerdere instanties en modulatieroutes werken;
- dezelfde patches en synthsemantiek in web en native C-firmware functioneren;
- een reproduceerbaar, herstelbaar firmwarepakket voor de exacte FM-1-target is gebouwd;
- de fysieke FM-1 de firmware daadwerkelijk draait en audio, toetsen, encoders, MIDI en interne opslag zijn getest.

Tot die tijd is de status “in ontwikkeling”; een geslaagde webdeploy is geen firmware-release.
