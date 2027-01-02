# Code- en licentie-audit M55 Pocket — 2026-12-17

**Basis:** repository-branches main, copilot/vertical-slice-cv, copilot/v07-review-feedback; RemoteFM1 LICENSING.md, proto/rfm1.h, host/src/panel.c; M-VAVE fm1_open/LICENSE.md. Statische review; in deze sessie zijn geen lokale builds/tests uitgevoerd en geen hardware gebruikt.

## 1. Licentieconclusie

De RemoteFM1-licentietabel in docs/REMOTEFM1_REUSE.md is in hoofdzaak juist, maar er zijn belangrijke grenzen:

| Bronbestand/-deel | Licentie volgens upstream | Praktische consequentie |
|---|---|---|
| RemoteFM1 firmware/ en proto/rfm1.h | MPL-2.0 | Herbruikbaar met MPL-notices en bestandslicentie behouden. |
| RemoteFM1 portable host-core: codec/session/panel/screen/tiles_ref/fake, headers en host-tests | MPL-2.0 vanaf 2026-10-30 | Herbruikbaar per bestand; controleer exacte commit. Oudere versies van dezelfde bestanden zijn GPL-3.0-only. |
| RemoteFM1 docs/PROTOCOL.md, overige website, macOS-backends, tools (incl. tools/rfm1/) | GPL-3.0-only | Niet kopiëren in een MPL-only M55-codebasis. Een eigen protocolimplementatie op basis van technische feiten is een andere route. |
| M-VAVE fm1_open APP-code | GPL-3.0-only met specifieke GPLv3 §7 linking permission | De uitzondering geldt voor het koppelen van de gemarkeerde APP-code aan de genoemde FM1-binaire SDK-componenten. Dit is geen algemene uitzondering voor onze engine of willekeurige derde code. |
| M-VAVE binary SDK | Afzonderlijke voorwaarden in THIRD_PARTY.md | Niet behandelen als GPL-code; distributie- en gebruiksvoorwaarden afzonderlijk controleren. |
| JieLi libraries / fm1-base / felucca-bsp | Apache-2.0 (bepaalde binaries) / MPL-2.0 (code) | Per component/bestand notices en voorwaarden behouden. |

**Correctie:** “RemoteFM1 is GPL” is onjuist als algemene uitspraak. Firmware, protocolheader en portable host-core zijn MPL-2.0; andere delen zijn GPL-3.0-only. De datum/commit is relevant: portable host-bestanden vóór 2026-10-30 waren nog GPL-3.0-only.

MPL-2.0 is compatibel met een groter GPLv3-werk, maar MPL-bestanden behouden hun eigen notices. GPL-3.0-only-code mag niet zomaar in een MPL-only distributie worden opgenomen. GPL-3.0-only-documentatie mag niet letterlijk worden gekopieerd naar een anders gelicentieerde codebasis; protocolfeiten en gedrag kunnen onafhankelijk worden geïmplementeerd.

### Aanbevolen koers — nog geen licentiebesluit

De wens “zo open mogelijk, RemoteFM1 zoveel mogelijk hergebruiken waar de licentie het toestaat” past het best bij:
1. Eigen M55-code onder MPL-2.0, mits de eigenaar dat formeel kiest.
2. Alleen RemoteFM1-bestanden hergebruiken die op de gekozen upstream-commit aantoonbaar MPL-2.0 zijn; SPDX-header, copyright en notices behouden.
3. Protocolsemantiek zelfstandig implementeren waar dit volstaat; geen code of lange documentpassages uit GPL-3.0-only-documentatie kopiëren.
4. GPL-tools eventueel afzonderlijk gebruiken of als apart buildhulpmiddel distribueren, zonder ze ongemerkt in de MPL-runtime op te nemen.
5. Voor een .rfm1-release eerst FM1VST core-api/fm1core.h, exacte glue-/shim-bestanden, hun licenties en RemoteFM1IOS/Android distributievoorwaarden auditen. De huidige stukken bewijzen nog niet dat de complete build-/runtimeketen licentiecompatibel is met de gewenste distributie.

**M-VAVE linking exception:** fm1_open/LICENSE.md zegt expliciet dat APP en wijzigingen GPLv3 blijven en dat de uitzondering alleen linken met de opgesomde FM1-binaire SDK-componenten toestaat. Ze verleent geen rechten op derde code buiten de eigen licentie. Gebruik deze uitzondering dus niet als argument dat onze M55-code automatisch vrij met alle SDK- of RemoteFM1-componenten kan worden gecombineerd.

Dit is een technische licentieanalyse, geen juridisch advies. De eigenaar beslist. Voeg geen LICENSE-bestand toe voordat die keuze expliciet is gemaakt.

## 2. Wat staat waar? Branches zijn niet gelijk

- main bevat overdrachts-/licentiedocumentatie en de update van web/fm1link.js (commit c3022e4, voorafgegaan door 5ae4777).
- De volledige M55 Pocket v0.7/C-engine v2-ontwikkeling staat op copilot/vertical-slice-cv (head d17c5bf), met basiscommits van Claude. De CV-vertical-slice zit daar, niet in de huidige main.
- copilot/v07-review-feedback bevat het Copilot-reviewrapport.
- De bestaande RemoteFM1 PR-branch is een andere ontwikkellijn. De branches mogen niet blind samengevoegd worden: eerst merge-base en diff gecontroleerd beoordelen.
- HANDOVER.md op main is nog getiteld v0.5 en beschrijft oudere beperkingen. De nieuwere status staat in docs/OVERDRACHT_2026-12-17_LICENTIE.md, docs/REMOTEFM1_REUSE.md en de v0.7-branch. Werk de handover pas bij na het kiezen van één canonieke branch en verificatie.

## 3. Code-review: Claude/Copilot v0.7 en de C-engine

### Positief / aantoonbaar in de code

- De C-engine v2 is afgesplitst naar engine-c/; dsp-c/ blijft de referentie.
- De v2-code bevat D5-filterkalibratie, D6 BLEP/BLAMP, voice-steal-prioriteit voor releasende stemmen en extra parameters: glide, mix, noiseMix, LFO-vorm/PMD/AMD, bend en EXT.
- De CV-vertical-slice voegt C-tests toe voor de 27 MIDI-noten 53–79, pitch/1V-octave, CV-naar-filter, lineaire FM-compatibiliteit, PWM en kabel verwijderen/herstellen.
- De patchbibliotheek van 13 JSON-presets blijft aanwezig in de v0.7-branch. Behoud die als compatibiliteitsbron.

### Bevindingen vóór firmwarewerk

1. **C/C++ struct-ABI (hoog).** engine-c/m55_dsp.h definieert m55_atomic_uint als C atomic_uint, maar als C++ std::atomic<unsigned>. Dat kan een C++17-headercompile laten slagen, maar garandeert niet dat struct-layout/ABI identiek is wanneer C++ code een door C gealloceerde m55_engine_t rechtstreeks benadert. Maak de engine bij voorkeur opaque en bied C-functies voor init/render/events/patches; of bewijs layout/alignment/size met ABI-tests voor de daadwerkelijke toolchain.
2. **libm in het audio-pad (hoog voor FM-1-port).** engine-c/m55_dsp.c gebruikt nog fmodf, powf, sinf, exp2f, tanhf, tanf, expf en andere libm-functies. BLEP4 roept bovendien powf(...,4) aan bij oscillatorflanken. Roadmap B4 is terecht open; deze C-engine is nog niet klaar voor de FM-1-SoC.
3. **Nog geen algemene System 55-modulegraph.** engine-c heeft vaste SRC/DST-enums, drie VCO's, één LFO, één EG-per-stem en één filter/VCA-pad. De vertical slice bewijst enkele echte CV-/FM-/PWM-routes, niet onafhankelijke 5×911- en 5×902-instanties, 921A/921B-bank, 994 fan-out, 995 attenuator, 904B/914 of een vrij programmeerbare graph. Dit mag niet als volledige System 55-modulair worden gepresenteerd.
4. **Outputassertie is geen filterstabiliteitsbewijs.** De C-regressietest controleert eindige samples binnen ±1; de renderer clamped de output. Dit bewijst op zichzelf niet dat interne filtertoestanden niet satureren. Behoud de afzonderlijke interne filterstability sweep en maak die een harde test.
5. **Host-tests zijn geen targetbewijs.** Gemelde sanitizer-, parity- en CPU-resultaten zijn hostmetingen. Ze bewijzen niet ABI, realtime deadline, FPU/libm-beschikbaarheid, geheugenlimieten of audio-onderloop op de AC791N. SDK-build, emulatorrun en hardwaretests zijn nog open.
6. **Patch-/engine-pariteit is niet hetzelfde als presetfideliteit.** De 13 patches moeten blijven laden; numerieke C/JS-pariteit voor testscenario's bewijst niet dat alle patchvelden, sequencer/arp, effecten, macros en historische klank behouden zijn. Daarvoor zijn 13-patch migratie-/round-triptests en audio-/luistertests nodig.

### RemoteFM1 MIDI-integratie

De nieuwste fm1link.js-wijziging gebruikt de juiste RemoteFM1 panel-mode encoderconventie 64 + detents, en de fysieke knop/key-kanalen sluiten aan op proto/rfm1.h. De default encoderrolvolgorde SELECT, ALGORITHM, PRESETS, KNOB1–4 is volgens de documentatie een rolvolgorde; de koppeling van de zeven matrix-encoderindices aan die rollen is nog niet op echte hardware bevestigd. Laat die volgorde configureerbaar en markeer hardwarevalidatie als open.

MASTER panel-mode moet v14 = adc << 4 interpreteren, gevolgd door adc = v14 >> 4. De portable RemoteFM1 panel-core doet dit. De M55-decoder normaliseert naar 0..1 via de volledige 14-bit range; dat is bruikbaar als benadering, maar niet exact dezelfde 10-bit ADC-representatie en kan kleine afwijkingen geven. Gebruik dezelfde expliciete 10-bit conversie als exacte state-reconciliation nodig is.

## 4. Volgende technische stap

Niet meteen de hele modulecatalogus toevoegen. Eerst één canonieke branch kiezen en de C-engine API veilig maken. Daarna een echte verticale DSP-slice met graph-runtime (niet alleen extra enumwaarden): twee onafhankelijke envelope-instanties en twee onafhankelijke VCA-instanties, met 994 fan-out en 995 attenuatie, en een test die bewijst dat elke kabel de samples verandert. Houd alle 13 legacy presets intact met versiebeheer/migratie en round-triptests.

## 5. Bewijsstatus

- 🔵 Repository- en upstreambroncode gelezen in deze review.
- ⬜ Geen lokale test/build uitgevoerd in deze sessie.
- ⬜ Geen iPhone, Android, GarageBand, RemoteFM1-app of fysieke FM-1 getest.
- ⬜ Geen .rfm1-build of standalone firmwarebuild uitgevoerd.
