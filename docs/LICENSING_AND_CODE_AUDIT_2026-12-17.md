# Licentie- en code-audit M55 Pocket — 17 december 2026

**Basis:** repositorybranch `test/remotefm1-midi-worklet`, commit `028eb99c5c03fe9e2008113c8450f1239ce145f1`, Claude-overdrachtsbrief `HANDOVER.md`, `COPILOT_TAKEN.md`, `FEEDBACK_AAN_ALLE_AIS.md`, code in `engine-c/`, `web/`, tests en upstream-licentiebestanden.

**Bewijsniveau:** 🔵 statische broncode- en licentie-inspectie, behalve waar hieronder expliciet een GitHub Actions-run wordt genoemd. Dit document is geen juridisch advies.

## 1. Licenties — bevindingen en gevolgen

### 1.1 M55 Pocket zelf

De repository bevat een root-`LICENSE` met de volledige **MPL-2.0**. De M55-eigen DSP- en webcode is in de onderzochte boom grotendeels eigen code; `web/fm1link.js` draagt expliciet `SPDX-License-Identifier: MPL-2.0`. De rootlicentie alleen is echter geen vervanging voor een volledige per-bestand herkomst-/SPDX-inventaris. Houd nieuwe eigen bestanden expliciet op MPL-2.0 en markeer externe of anders gelicentieerde bestanden afzonderlijk.

MPL-2.0 is file-level copyleft. Je mag een groter werk met andere licenties distribueren, maar moet voor MPL-bestanden de MPL-verplichtingen blijven nakomen. De MPL-2.0 bevat in §3.3 een mogelijkheid om Covered Software die niet als “Incompatible With Secondary Licenses” is gemarkeerd ook onder een Secondary License zoals GPLv3 te distribueren. Dat betekent niet dat je externe GPL-code terug kunt herlabelen als MPL.

### 1.2 Officiële M-VAVE SDK: GPLv3 mét specifieke linking-exception

De actuele upstream `m-vave/fm1_open`-bron bevat:
- `LICENSE.md`: APP-eigen broncode is **GPL-3.0-only**, met een expliciete aanvullende toestemming volgens GPLv3 §7 om de APP of een gewijzigde APP te linken/combineren met de genoemde FM1-binaire SDK-componenten en het resultaat op M-VAVE FM1-apparaten te distribueren.
- `sdk/include/fm1.h`, `fm1_block.h`, `fm1_device.h`: SPDX `GPL-3.0-only WITH GPL-3.0-linking-exception`.
- `THIRD_PARTY.md`: de proprietary `libfm1_engine.a` heeft afzonderlijke voorwaarden. M-VAVE verleent voor de componenten die het bezit/mag licentiëren een royaltyvrije toestemming voor ontwikkeling, gebruik, linken en binaire herdistributie **voor M-VAVE FM1-apparaten**. Derde componenten houden hun eigen licenties.

**Praktische consequentie:** als we de SDK-APP-bron of de gemarkeerde SDK-headers gebruiken in de firmware-integratie, moeten we de firmware-app en afgeleide wijzigingen behandelen volgens GPLv3 met de genoemde linking-exception. Die exception maakt de APP niet proprietary en verandert GPL-code niet in MPL. Bij distributie moeten de toepasselijke licentieteksten en THIRD_PARTY-notices meegaan en moet de bijbehorende APP-bron plus de door GPL vereiste build-/installatie-informatie beschikbaar zijn. De exception lost alleen het specifieke linken met de FM1-binaire SDK op; zij geeft geen algemene rechten op alle SDK- of third-partybestanden.

**Advies:** houd de huidige webapp/M55-kern op MPL-2.0 waar die eigen code blijft. Zet de toekomstige FM1-SDK-adapter/firmware in een duidelijk afgebakende GPLv3-with-linking-exception-laag, met een manifest dat aangeeft welke bestanden uit de SDK komen en welke eigen code zijn. Vermijd het kopiëren van SDK-APP-bron als dat niet nodig is; integreer via de gedocumenteerde API. Laat de uiteindelijke distributiecombinatie juridisch toetsen als je die publiek of commercieel wilt uitbrengen.

Bronnen:
- https://github.com/m-vave/fm1_open/blob/main/LICENSE.md
- https://github.com/m-vave/fm1_open/blob/main/THIRD_PARTY.md
- https://github.com/m-vave/fm1_open/blob/main/sdk/include/fm1.h
- https://github.com/m-vave/fm1_open/blob/main/sdk/include/fm1_block.h

### 1.3 RemoteFM1: niet één GPL-licentie

De upstream `Quixotic7/RemoteFM1/LICENSING.md` zegt uitdrukkelijk dat de licentie per onderdeel verschilt:
- **MPL-2.0 vanaf 2026-10-30:** `proto/rfm1.h`; firmwaremap `firmware/`; portable host-corebestanden `host/src/{codec,session,panel,screen,tiles_ref,fake}.c`, bijbehorende headers en `host/tests/`; een beperkte lijst webmodules.
- **GPL-3.0-only:** onder meer `docs/PROTOCOL.md`, `web/remote/`, het grootste deel van de website, tools en andere bestanden die niet als MPL zijn aangeduid.
- Eerdere commits van portable hostbestanden vóór 2026-10-30 blijven GPL-3.0-only.

De RemoteFM1-protocolimplementatie in M55 is als onafhankelijk geschreven tegen de protocolspecificatie aangeduid. Dat is een verstandige aanpak: gebruik de protocolfeiten/constanten, maar kopieer geen GPL-implementatiecode uit `web/remote/` of andere GPL-bestanden. Als we een MPL-hostbestand willen hergebruiken, pin dan een commit van na 2026-10-30, behoud de SPDX-notice en controleer de volledige afhankelijkheidsketen.

**Correctie op de overdrachtsbrief:** de zin “GPL-3.0 (fm1_open, RemoteFM1, Felucca…) betekent: overgenomen code maakt het werk GPL” is te grof. Voor RemoteFM1 is dat alleen juist voor de GPL-gelabelde onderdelen/commits; er bestaat ook een MPL-2.0 portable core en MPL-firmwaredeel. Felucca moet apart per bestand en gepinde commit worden gecontroleerd.

Bronnen:
- https://github.com/Quixotic7/RemoteFM1/blob/main/LICENSING.md
- https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h
- https://github.com/Quixotic7/RemoteFM1/blob/main/host/src/panel.c
- https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md
- https://github.com/Quixotic7/RemoteFM1/blob/main/web/remote/remote.js

### 1.4 Wat niet mag worden aangenomen

- De GPLv3-linking-exception van M-VAVE geldt niet automatisch voor willekeurige third-partycode in `THIRD_PARTY.md`.
- De MPL-licentie van RemoteFM1's portable core geldt niet voor de volledige RemoteFM1-repository of voor oude versies van die bestanden.
- Een protocolspecificatie onder GPL maakt de protocolfeiten niet automatisch tot GPL-code; schrijf een eigen implementatie en kopieer geen expressieve code of documentatietekst.
- De FM1 Binary SDK-toestemming is apparaatgebonden; ze is geen algemene toestemming om de binaire engine voor andere hardware te distribueren.
- De huidige M55 root-MPL-licentie is geen reden om SPDX-notices van upstreambestanden te verwijderen of te vervangen.

## 2. Codecontrole — concrete bevindingen

### HIGH — C/C++ ABI van `m55_engine_t` is niet bewezen

Bestand: `engine-c/m55_dsp.h`, regels 7–13 en 54–61.

De header gebruikt in C `atomic_uint` en in C++ `std::atomic<unsigned>` voor velden binnen dezelfde publiek zichtbare `m55_engine_t`-struct. Daarmee kan een C++17-translation unit de header syntactisch includen, maar dit garandeert niet dat de C- en C++-compiler dezelfde struct-layout/alignment/atomic-representatie gebruiken. Een `-fsyntax-only`-test bewijst geen ABI-compatibiliteit.

**Aanpak:** maak de engine-struct opaque via een C-API met expliciete create/init/destroy- of caller-provided aligned storage-functies, of gebruik een expliciet vastgelegde compiler/ABI-specifieke atomic-representatie met compile-time size/alignment assertions en een echte C↔C++ link-/runtime-test. Voor de FM1 SDK is de C-only route waarschijnlijk eenvoudiger; claim voorlopig alleen header-syntaxcompatibiliteit.

### HIGH — huidige C-engine is nog geen multi-instance System 55-graph

Bestand: `engine-c/m55_dsp.h`, regels 19–61; `engine-c/m55_dsp.c`, regels 79–98 en 343–435.

De DSP-engine heeft vaste globale IDs voor drie VCO's, één LFO, één EG-signaal, één noisebron, één filter en één VCA-bestemming. De voicepool bevat acht stemmen met per stem één envelope-state en één filter-state. Dit is een bruikbare subtractieve synth-engine, maar niet een algemene modulegraph en niet vijf onafhankelijke 911's plus vijf onafhankelijke 902's. De nieuwe `web/module-graph.js` is momenteel een afzonderlijk datamodel/validator; het wordt nog niet gecompileerd naar deze C-DSP.

**Aanpak:** beschrijf `engine-c/` als firmwaregerichte M55-engine v2, niet als System 55-modulaire DSP. De volgende echte stap is een graph compiler/processor met stabiele module-instance-ID's, typed ports, fan-out en onafhankelijke DSP-state. Begin met een beperkte hoorbare slice en test dat het toevoegen/verwijderen van een graph-edge de samples werkelijk wijzigt.

### MEDIUM — `M55_EVT_PARAM` is gedeclareerd maar niet ondersteund

Bestand: `engine-c/m55_dsp.h`, regel 32; `engine-c/m55_dsp.c`, regels 302–309 en 334–340.

De enum declareert `M55_EVT_PARAM`, maar `m55_engine_push_event()` weigert alle eventtypen behalve NOTE_ON/OFF, BEND en EXT. Er bestaat dus geen werkende parameter-eventroute via deze API. Dit moet óf expliciet als gereserveerd/onondersteund worden gedocumenteerd, óf later volledig worden geïmplementeerd met parameter-ID-validatie en smoothing.

### MEDIUM — eventverwerking kan een volledige queue in één sample leegtrekken

Bestand: `engine-c/m55_dsp.c`, regels 321–341.

De audioloop voert per sample `while (pop_event())` uit. De queue is eindig (127 bruikbare slots), dus dit is niet oneindig, maar bij een volle queue kunnen tot 127 events op één sample worden verwerkt. Dit veroorzaakt een grote piekbelasting in het realtimepad. Beperk het aantal events per sample/block of verwerk maximaal een vooraf bepaald budget, met een beleid voor NOTE_OFF/panic zodat noten niet blijven hangen.

### MEDIUM — patchsanering kan kabels stil verwijderen

Bestand: `engine-c/m55_dsp.c`, regels 120–135.

`sanitize_patch()` kapt `cable_count` af op `M55_MAX_CABLES` en laat disabled/incompatibele kabels weg. Voor een low-level safety sanitizer is dit begrijpelijk, maar tijdens migratie van de 13 bestaande patches kan dit onzichtbaar informatieverlies veroorzaken. De graph-/patchmigratielaag moet eerst alle velden en routes valideren en een expliciet rapport geven; pas daarna mag een engine-specifieke projectie naar ondersteunde DSP-routes worden gemaakt. Bewaar de originele JSON altijd.

### MEDIUM — paritytests bewijzen implementatie-overeenkomst, geen analoge modulefideliteit

Bestanden: `tests/parity_v2.js`, `tests/parity_v3.js`, `docs/SYSTEM55_FIDELITY.md`.

De C↔JS-parity is nuttig en de recente workflow is groen. Maar als beide engines dezelfde formule implementeren, bewijst parity niet dat de formule overeenkomt met een historische 904A/911. De spectrale metingen zijn een afzonderlijke, nuttige test, maar er is nog geen vergelijking met gemeten hardware/circuitreferentie of beluisterde A/B. Blijf “digitale benadering/reconstructie” gebruiken.

### LOW — prestatiegetallen zijn tegenstrijdig en niet target-relevant

`review/FINDINGS.md` en `HANDOVER.md` noemen 14,6% van één host-core voor de oude referentie; `docs/FIRMWARE_FEASIBILITY.md` regel 18 noemt 18,7%; `ROADMAP.md` noemt 14,6% en zegt terecht dat hostmetingen niet naar de SoC kunnen worden geëxtrapoleerd. Harmoniseer de hostmeting per engineversie en compilerinstellingen. Geen van deze cijfers is een FM1 CPU-meting.

### LOW — 4-punts BLEP/BLAMP is nog geen hardware- of algemene DSP-bewijsvoering

`engine-c/m55_dsp.c`, regels 25–38 gebruikt `powf` in BLEP4; daarnaast gebruikt de engine `tanhf`, `expf`, `exp2f`, `sinf`, `tanf` en `fmodf`. Dat is in de roadmap correct als open werk voor B4 gemarkeerd. De huidige parity en aliasmetingen rechtvaardigen niet dat dit al geschikt is voor de FM1 SoC. Vervang libm alleen met foutmetingen en target-/emulatorbenchmark; wijzig de tolerantie niet om tests groen te krijgen.

## 3. Wat op dit moment wél aantoonbaar is

- GitHub Actions-run `49934348052` op commit `028eb99c5c03fe9e2008113c8450f1239ce145f1` is **completed / success** voor de RemoteFM1 protocol workflow.
- Dat is host-CI voor de daarin opgenomen suites; het is geen echte iPhone-, GarageBand-, FM1-USB/BLE-, LCD/LED- of firmwareflash-test.
- De overdrachtsbrief noemt terecht 13 bestaande patches en de behoudseis. Deze audit heeft de presetbestanden niet inhoudelijk op klank beoordeeld. Behoud van de originele JSON, provenance, effecten, macros, seq- en arp-state blijft verplicht.
- De modulegraph-PR-fundering is een schema/validator; nog geen graph compiler of volledige onafhankelijke module-DSP.

## 4. Uit te voeren vervolgstappen

1. Voeg deze licentie-/herkomstmatrix toe aan de repository en pin de upstream commits die werkelijk worden gebruikt.
2. Harmoniseer `docs/REFERENCES.md` en `docs/FIRMWARE_FEASIBILITY.md` met de geverifieerde licentieteksten en CPU-meetversie.
3. Los C/C++ ABI-contract op vóór C++-consumenten worden ondersteund.
4. Houd `M55_EVT_PARAM` expliciet gereserveerd of implementeer het met tests.
5. Voeg tests toe voor queue-overload/eventbudget en voor detectie/rapportage van routes die niet naar DSP kunnen worden geprojecteerd.
6. Begin daarna met de eerste hoorbare graph-compiler-slice; laat de 13 legacy patches intact en migreer ze alleen via versiebeheer en round-trip tests.

