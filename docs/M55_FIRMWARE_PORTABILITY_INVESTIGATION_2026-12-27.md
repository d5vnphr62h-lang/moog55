# M55 firmware-portability investigation — WebPlayer to native FM-1 firmware

**Datum:** 2026-12-27  
**Status:** Onderzoeksbevindingen en voorgestelde werkvolgorde — geen implementatiebesluit, geen firmwarebuild, geen hardwarevalidatie.  
**Basisrepository:** `d5vnphr62h-lang/moog55`  
**Onderzochte referenties:** M-VAVE FM1 Open, fm1-emu, S1Vave, Felucca/Felucca-BSP, Felucca-Engines en JIANT.

## 1. Doel en afbakening

Dit document vertaalt extern onderzoek naar concrete vervolgstappen voor M55. Het doel is een native M55-firmware voor de M-VAVE FM-1 te kunnen ontwikkelen en testen, terwijl de bestaande WebPlayer als volwaardige companion/editor behouden blijft.

De gewenste productarchitectuur is:

1. De eigen M55 C-engine is de bron van waarheid voor DSP-gedrag.
2. Dezelfde portable instrument-/enginebron wordt waar haalbaar gebouwd voor PI32v2-firmware en WASM.
3. De WASM-build gebruikt een expliciete gesimuleerde FM-1 HAL voor snelle browserontwikkeling.
4. De uiteindelijke firmware-package (`.fwsc`) wordt ongewijzigd in fm1-emu uitgevoerd voor een afzonderlijke firmware-integratietest.
5. Pas na geslaagde bron-, host-, WASM-, package- en emulatorchecks volgt fysieke FM-1-validatie.

Dit is een gelaagde teststrategie. Een WASM-simulator, een emulator die de echte `.fwsc` uitvoert en fysieke hardwarevalidatie bewijzen elk iets anders; geen van de eerste twee vervangt de laatste.

**Productrichting blijft spoor A:** System 55-georiënteerde parallelle, onafhankelijk gevormde signaalpaden met ontwikkeling richting duofonische bediening geïnspireerd op de Moog 952 Two Note Keyboard. De bestaande achtstemmige polyfonie blijft HOLD en is geen doelarchitectuur of acceptatiedoel. S1Vave wordt uitsluitend als build-/simulatietechniekreferentie gebruikt.

## 2. Belangrijkste onderzoeksbevindingen

### 2.1 S1Vave: concreet patroon voor gedeelde C-bron en WASM

Repository: https://github.com/AndrewGG88/S1Vave

S1Vave laat een bruikbaar patroon zien voor browserontwikkeling vanuit firmwarebroncode:

- De simulatorbron `web/sim/sim.c` include't de firmware-implementatie rechtstreeks (`firmware/src/s1vave.c`).
- Een gesimuleerde FM-1 hardwarelaag levert de platformfuncties die de firmware verwacht.
- De C-code wordt naar WASM gecompileerd; de browser/audiozijde roept de renderfunctie vanuit AudioWorklet aan.
- Asyncify wordt gebruikt om de firmware-app-loop in de simulator te parkeren.

**Wat M55 hieruit kan overnemen als ontwerpprincipe:** één portable DSP-/instrumentkern, met afzonderlijke native en host/WASM platformadapters. De firmwarebron mag niet worden gekopieerd naar een tweede onafhankelijke browser-engine die vervolgens uit elkaar gaat lopen.

**Beperkingen:** S1Vave simuleert de HAL; het voert geen PI32v2-machinecode of uiteindelijke `.fwsc` uit. De referentie gebruikt een eigen audio-/blokconfiguratie (44,1 kHz; firmwareblok 256 frames, browser-rendering in kleinere quanta). Dit is dus geen bewijs voor M55's timing, CPU-belasting of hardwaregedrag. De 8-voice syntharchitectuur is nadrukkelijk geen M55-richting.

### 2.2 fm1-emu: integratietest van de echte firmwarepackage

Repository: https://github.com/joakimeriksson/fm1-emu  
Browser: https://joakimeriksson.github.io/fm1-emu/

fm1-emu emuleert de FM-1 PI32v2-omgeving en voert firmwarepackages (`.fwsc`) uit. Dat maakt het een andere en sterkere integratiestap dan een WASM-build van alleen de DSP-bron.

Relevante mogelijkheden die in de projectdocumentatie en emulatorinterface worden beschreven:

- laden en uitvoeren van een firmwarepackage;
- emulatie van CPU, geheugen, scherm, toetsen/knoppen, audio en MIDI-gerelateerde paden;
- strict-/benchmarkopties voor emulatoruitvoering;
- firmwareversiegebonden flashstatus en mogelijkheden om flash te back-uppen/exporteren;
- headless-/scriptbare ontwikkel- en testmogelijkheden via fm1-live.

**M55-toepassing:** bouw later de echte M55 `.fwsc` en voer precies dat artefact in fm1-emu uit. Gebruik dit voor scherm-, bedienings-, firmware-runtime- en package-integratiechecks vóór een fysieke flash.

**Beperkingen:** emulatorresultaten zijn geen fysieke hardwarevalidatie. Een benchmark in fm1-emu bewijst niet dat audio op een echte FM-1 zonder underruns draait, noch dat echte USB/BLE, DMA, timing en randapparatuur zich identiek gedragen. De emulator start standaard met een lagere klokinstelling dan de opgegeven fysieke FM-1-klok; interpreteer snelheidsresultaten daarom niet als hardwaremetingen.

### 2.3 M-VAVE FM1 Open: officiële toolchain- en package-referentie

Repository: https://github.com/m-vave/fm1_open

Dit is de officiële open firmware/buildreferentie voor de FM-1 en daarmee de primaire bron om toolchain, targetconfiguratie, packageconventies en platformintegratie te bestuderen.

Onderzochte projectbestanden en vastgelegde bronidentiteiten:

- `tools/Build-Web.ps1` — `f536f6b0c686e2e87f87dbb28f3fa9e4768fda2e`
- `sdk/Build.ps1` — `472c34b1a6f4262669740c4cc1d3acbbd6210822`
- `THIRD_PARTY.md` — `804500ad73b6fa51bb002cda2a43dc9287bd350b`

De buildomgeving gebruikt de JieLi PI32v2-toolchain (clang 4.0.1 / r3-target) voor firmware en WASI SDK 27 voor de browserpreview. De scripts en outputstructuur bieden een referentie voor `.fwsc`-generatie en webpreview.

**Belangrijke correctie op oudere M55-documentatie:** het bestaan van zowel een firmwarepackage als een WASM-preview bewijst niet dat beide exact dezelfde volledige DSP-engine bouwen. De device-build linkt de proprietary `sdk/lib/libfm1_engine.a`; de webpreview bouwt beschikbare C-bronnen met host-/webdefines en simulatorcode. De proprietary engine is binary-only. Behandel FM1 Open daarom als officiële toolchain-/package-/platformreferentie, niet als bewijs dat M55 zonder eigen adapterwerk één identieke DSP-build kan gebruiken.

**Licentiegrens:** de APP-code, de proprietary engine en third-partycomponenten hebben afzonderlijke licentie-/toestemmingsvoorwaarden. Niet kopiëren of linken op basis van alleen de repo-hoofdlicentie. Eerst exacte bestanden, versies en distributievoorwaarden auditen.

### 2.4 Felucca en Felucca-BSP: platformabstractie als referentie

Repositories:
- https://github.com/hugelton/Felucca
- https://github.com/hugelton/felucca-bsp
- https://github.com/hugelton/Felucca-Engines

Felucca laat een scheiding zien tussen applicatie, hardware-BSP en modulaire engines. Dat is architectonisch relevant voor M55: de DSP/instrumentlogica moet niet rechtstreeks aan display-, knopscan-, audio-DMA- of opslagdrivers worden vastgekoppeld.

De Felucca 1.x-lijn is legacy; Fune is de opvolger en compatibiliteit met Felucca-songs/presets/plugins is niet vanzelfsprekend. Felucca zelf is geen generieke FM-1-portbasis. Gebruik Felucca-BSP en engine-interfaces als inspectiereferentie, niet als automatische productbasis.

Licenties uit de onderzochte repos zijn verschillend: Felucca GPL-3.0-only, Felucca-Engines MIT, felucca-bsp MPL-2.0. Per bestand en dependency blijven notices en voorwaarden leidend.

### 2.5 JIANT: CI-, packaging- en rescue-workflow

Repository: https://github.com/juanjiant-bit/JIANT

JIANT is een Felucca-fork met nuttige voorbeelden voor geautomatiseerde enginebuilds, packaging, regressietests, geheugen-/CPU-rapportage en herstel-/rescue-workflows.

**M55-toepassing:** bestudeer de workflowstructuur en testcategorieën; kopieer geen implementatie voordat de GPL-3.0-only-licentie en alle third-partyvoorwaarden zijn beoordeeld. De nuttigste lessen zijn procesmatig: reproduceerbare artefacten, expliciete buildrapporten, regressies op display/audio/engine en een vooraf geteste herstelroute.

## 3. Voorgestelde M55-architectuur

### 3.1 Laagmodel

```text
                  M55 instrument / DSP core (portable C11)
                                |
                 +--------------+--------------+
                 |                             |
          Native FM-1 target             Host / WASM target
                 |                             |
          FM-1 platform HAL              Simulated FM-1 HAL
                 |                             |
       PI32v2 toolchain + SDK             WASM + AudioWorklet
                 |                             |
            M55 .fwsc                  Browser development harness
                 |
             fm1-emu
                 |
       Physical FM-1 validation
```

De gedeelde laag bevat alleen platformonafhankelijke instrumentlogica: oscillator-/filter-/envelope-/mixer-/modulatieverwerking, modulegraph en deterministische parameter-/eventsemantiek. Platformcode blijft buiten de kern.

### 3.2 Verantwoordelijkheden

| Component | Verantwoordelijkheid | Niet verantwoordelijk voor |
|---|---|---|
| M55 portable C core | DSP, signaalpaden, modulatie, parameters, voice/duophonic state volgens spoor A | LCD, fysieke knopscan, USB-drivers |
| Native FM-1 HAL | audio-buffer/DMA-adapter, control input, display, opslag, MIDI/USB/BLE-integratie | DSP-algoritmen dupliceren |
| Simulated FM-1 HAL | dezelfde HAL-contracten host-side aanbieden; deterministische input en capture | PI32v2-instructie-emulatie of hardwarebewijs |
| WASM harness | snelle UI-/audio-/parameterfeedback, test fixtures en browserdebugging | firmwarepackagevalidatie |
| fm1-emu | uitvoeren van de echte `.fwsc` en firmware-integratiechecks | fysieke hardwaretiming bewijzen |
| Physical FM-1 | uiteindelijke audio-, timing-, bediening-, geheugen-, USB/BLE- en stabiliteitsvalidatie | vervanging van CI/regressies |

### 3.3 Relatie tussen WebPlayer en firmware

De WebPlayer blijft een rijke editor/companion met patchkabels, grotere grafische bediening en ontwikkel-/debugweergaven. De native firmware gebruikt een compact, schermvullend 240×240 FM-1-scherm en fysieke controls.

Beide interfaces moeten dezelfde betekenisvolle parameters, module-identiteiten, patch-/routingsemantiek en state-transities bedienen. Ze hoeven niet pixel-identiek te zijn, maar mogen geen afzonderlijke geluidslogica of tegenstrijdige parameterdefinities ontwikkelen.

Voor fysieke bediening geldt:
- iedere beschikbare FM-1 functietoets heeft een expliciete betekenisvolle functie;
- iedere encoder/knop heeft een expliciete parameter-/actie-mapping;
- alle 27 toetsen hebben een gedefinieerd muzikaal gedrag;
- mappings, focus/selection, feedback en randgevallen worden getest;
- geen decoratieve, onbeheerde of stilzwijgend niet-functionele bediening.

## 4. Correcties en verouderde aannames in bestaande documentatie

De bestaande `docs/FIRMWARE_FEASIBILITY.md` en delen van `docs/FIRMWARE_ROADMAP.md` bevatten uitspraken die na dit onderzoek te stellig of onjuist blijken. Corrigeer ze bij een latere documentatieconsolidatie:

1. **“FM1 Open bouwt dezelfde C-code als WASM en PI32v2”** — te algemeen en niet bewezen voor de volledige DSP-engine. Firmware linkt proprietary `libfm1_engine.a`; webpreview gebruikt beschikbare broncode en host-/webpaden.
2. **“WASM-preview is de hardwarevrije test voor de firmware”** — alleen gedeeltelijk juist. WASM test gedeelde bron-/appgedrag onder een gesimuleerde HAL; fm1-emu test het echte gebouwde `.fwsc`-artefact.
3. **“fm1-emu is de goedkoopste route om M55-firmware te testen”** — bruikbaar als package-integratiestap, maar vereist eerst een correcte native build en is geen vervanging van host/WASM-tests.
4. **“Emulatorbenchmark geeft CPU-indicatie voor de echte FM-1”** — alleen met grote voorzichtigheid; emulatorinstellingen en timingmodel verschillen van hardware. Geen hardwareclaim zonder targetmetingen.
5. **“Felucca is een geschikte generieke basis”** — niet vastgesteld. De BSP/architectuurscheiding is interessant; Felucca 1.x is legacy en het project is hardwaregebonden.
6. **“S1Vave toont een M55-geschikte syntharchitectuur”** — onjuist. Alleen de shared-source/WASM/HAL-techniek is relevant; de 8-voice architectuur is expliciet niet het M55-doel.

Deze correcties betekenen niet dat bestaande documenten of implementaties automatisch ongeldig zijn. Ze markeren claims die vóór een firmware-implementatie opnieuw moeten worden onderbouwd.

## 5. Voorgestelde werkpakketten

### WP0 — Baseline en broninventaris

- Pin de M55 repo-HEAD, engine-C bronbestanden en huidige testresultaten.
- Inventariseer alle hostafhankelijkheden in `engine-c/`: headers, libc/libm-calls, dynamische allocatie, threading/atomics, timers, file I/O, logging en platformglobale state.
- Maak een dependency-/portability matrix met per functie: portable, wrapper nodig, vervangen, of target-only.
- Houd spoor A en de achtstemmige HOLD expliciet gescheiden.

**Exit:** reproduceerbare inventaris met bronlocaties en tests; nog geen targetclaim.

### WP1 — Portable C core contract

- Definieer een kleine C ABI voor init/reset, configure, event input, render en state snapshot.
- Maak allocatie/werkruimte expliciet caller-owned of anderszins aantoonbaar begrensd.
- Geef samplerate, framecount en outputlayout expliciet door; geen verborgen globale aannames.
- Definieer deterministisch gedrag voor note lifecycle, parameterupdates, reset en foutcondities.
- Leg de parallelle signaalpaden/duofonische productrichting vast als enginecontract; gebruik polyfone 8-voice tests niet als productacceptatie.

**Exit:** hosttests en C-contracttests die de afgesproken engine-interface vastleggen.

### WP2 — Host/WASM simulated HAL

- Maak een hostadapter die dezelfde abstracte platformcontracten aanbiedt als de native FM-1-adapter.
- Bouw de portable C core naar WASM; houd de simulator-HAL buiten de DSP-core.
- Koppel audio via AudioWorklet; vermijd allocatie, locks en onbegrensde verwerking in de realtime render callback.
- Voeg deterministische gesimuleerde toetsen, encoders, functietoetsen, schermcalls, MIDI-events en klok toe.
- Maak testcapture mogelijk voor audioframes, parameterstate, events, display commands en timingstatistieken.
- Vergelijk WASM en native-host C-uitvoer met dezelfde fixtures en Float32/quantizationregels waar relevant.

**Exit:** reproduceerbare browserdemo en parity-tests. Dit bewijst nog geen FM-1 firmwarepackage.

### WP3 — Native FM-1 platformadapter en toolchain

- Bestudeer en pin de officiële M-VAVE SDK/toolchainversies en de relevante fm1-base/BSP-interfaces.
- Maak expliciete adaptercontracten voor audio callback/DMA, inputscan, display, opslag, MIDI en USB/BLE.
- Controleer de exacte target compilerflags, linker script, memory map, ABI en runtime startup.
- Verifieer of de M55 core alle benodigde compiler-/libc-/libm-symbolen kan leveren zonder ongewenste runtimehelpers.
- Meet code size, static RAM, stack, heap en realtime CPU per audio-block; rapporteer alle componenten, niet alleen named buffers.
- Bouw een minimale native firmware-shell voordat de volledige M55 engine wordt geïntegreerd.

**Exit:** reproduceerbare native targetbuild met inspecteerbaar map-/symbol-/memoryrapport. Geen fysieke flash.

### WP4 — Firmwarepackage en fm1-emu

- Produceer de M55 `.fwsc` via de gekozen officiële packagingroute.
- Leg packagehash, bron-HEAD, toolchainversies en buildinstellingen vast.
- Laad het artefact ongewijzigd in fm1-emu.
- Automatiseer boot, scherminitialisatie, control input, note/event sequences, parameterwijzigingen, audio output en fout-/resetpaden.
- Gebruik strict/bench-modi waar passend; houd emulatorresultaten gescheiden van hardwaremeting.
- Bewaar testlogs en screenshots/audio-captures als CI-artefacten.

**Exit:** firmwarepackage draait reproduceerbaar in emulator en doorstaat afgesproken integratietests.

### WP5 — Fysieke FM-1-validatie (later, expliciete toestemming)

- Eerst herstel-/rollbackplan, stock firmware backup en een bewezen herstelroute.
- Alleen een expliciet goedgekeurd testtoestel; geen flash op basis van emulatorresultaten alleen.
- Meet audio dropouts/underruns, CPU-budget, RAM, input latency, display redraw, alle fysieke controls, 27 keys, USB/BLE MIDI, reconnects en opslag.
- Test langdurige audio en worst-case modulatie-/routingconfiguraties.
- Leg exacte firmwarehash, device revision, firmwareversie, meetinstrumenten en ruwe logs vast.

**Exit:** hardware-evidence op exact package en device. Zonder deze stap blijft hardwarestatus HARDWARE-PENDING.

## 6. Acceptatie- en bewijsregels

Iedere claim krijgt een expliciete bewijsstatus:

- **SOURCE-READ:** in broncode/documentatie gezien, niet gebouwd.
- **HOST-CI-PROVEN:** hosttests op exacte commit geslaagd.
- **WASM-CI-PROVEN:** WASM build/tests op exacte commit geslaagd.
- **TARGET-BUILD-PROVEN:** native PI32v2 build/package op exacte commit geslaagd.
- **EMULATOR-PROVEN:** exacte `.fwsc`-hash draait in fm1-emu en relevante integratietests slagen.
- **HARDWARE-PROVEN:** exacte package getest op fysieke FM-1 met reproduceerbare meetgegevens.
- **UNVERIFIED:** nog geen voldoende bewijs.

Een groene hosttest mag niet worden beschreven als targetbuild. Een succesvolle targetbuild mag niet worden beschreven als emulator- of hardwaretest. Een fm1-emu-run mag niet worden beschreven als fysieke FM-1-validatie.

## 7. Licentie- en provenancebeleid

- Geen code uit FM1 Open, Felucca, S1Vave of JIANT overnemen voordat bestandsspecifieke licentie, upstreamcommit, notices en distributievoorwaarden zijn gecontroleerd.
- De officiële FM1 Open-repo bevat een combinatie van GPL-appcode, een proprietary engine en third-partycomponenten. De projectlicentie alleen is geen toestemming om de engine of willekeurige bestanden te hergebruiken.
- S1Vave en JIANT zijn GPL-3.0-projecten; behandel hun code als referentie voor techniek/proces, niet als kopieerbare M55-code.
- Felucca-Engines (MIT), Felucca-BSP (MPL-2.0) en Felucca-app (GPL-3.0-only) hebben verschillende licentiegrenzen.
- Houd M55's eerder vastgelegde licentie-/provenanceblokkades in stand. Dit document wijzigt geen licentie en verleent geen toestemming voor codehergebruik.

## 8. Besluiten die nog expliciet nodig zijn

Dit document stelt geen implementatie of hardwareactie in gang. Voor uitvoering zijn afzonderlijke besluiten nodig over:

1. Welke gepinde FM-1 SDK/BSP-combinatie de native targetbasis wordt.
2. Welke branch de implementatiebaseline wordt en welke bestaande PR's buiten scope blijven.
3. De formele portable-core ABI en ownership-/realtimecontracten.
4. De minimale eerste firmwarevertical slice: boot + 240×240 UI + control scan + één afgesproken spoor-A audiosignaalpad.
5. De exacte emulatorversie en CI-runnerstrategie.
6. De fysieke test-/rollbackprocedure voordat een firmwareflash wordt toegestaan.

## 9. Bronnen

### Primaire repositories
- M-VAVE FM1 Open: https://github.com/m-vave/fm1_open
- fm1-emu: https://github.com/joakimeriksson/fm1-emu
- S1Vave: https://github.com/AndrewGG88/S1Vave
- Felucca: https://github.com/hugelton/Felucca
- Felucca-BSP: https://github.com/hugelton/felucca-bsp
- Felucca-Engines: https://github.com/hugelton/Felucca-Engines
- JIANT: https://github.com/juanjiant-bit/JIANT

### Specifieke S1Vave bronbestanden
- Simulator build: https://github.com/AndrewGG88/S1Vave/blob/main/web/sim/build.sh
- Simulator C/HAL: https://github.com/AndrewGG88/S1Vave/blob/main/web/sim/sim.c

### M55-documenten die bij latere consolidatie moeten worden afgestemd
- `docs/FIRMWARE_FEASIBILITY.md`
- `docs/FIRMWARE_READINESS_2026-12-17.md`
- `docs/FIRMWARE_ROADMAP.md`
- `docs/REFERENCES.md`

---

**Governance:** deze commit bevat uitsluitend onderzoeksdocumentatie. Geen DSP-code, WebPlayer-code, firmwarebron, toolchainconfiguratie, licentiebestand of bestaande PR is aangepast. Er is geen merge uitgevoerd en geen firmware geflasht.
