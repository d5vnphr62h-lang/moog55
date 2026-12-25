# FM-1 target performance benchmark — volledig patchbare M55-audiograph

**Status:** testplan vastgelegd; geen target-build of fysieke FM-1-meting uitgevoerd  
**Datum:** 2026-12-23  
**Doel:** vaststellen of de M55-engine met een volledig vrij patchbare System 55-audiograph realtime kan draaien op de JieLi AC791N / pi32v2 van de FM-1.

## 1. Wat we wel en niet weten

De huidige firmware-roadmap noemt de AC791N (WL82), twee pi32v2-kernen en circa 240 MHz. De exacte bruikbare RAM-/flashcapaciteit en de beschikbare floating-point-instructies moeten uit de gekozen SDK/toolchain en linker map worden bevestigd. Een hostbenchmark op x86, een WASM-build of een emulatorrun is geen meting van de fysieke FM-1.

De huidige C-engine is een host-/firmwarebasis, geen bewijs dat de nieuwe graph op de FM-1 past. De huidige enginegrenzen zijn maximaal 8 stemmen en 12 kabels per patch. Het nieuwe graph-ontwerp kan extra toestand en CPU-kosten introduceren; kabelcapaciteit en modulelimieten worden daarom niet vooraf als haalbaar beschouwd.

## 2. Scheiding van de drie meetlagen

| Laag | Wat meten we | Wat het bewijst |
|---|---|---|
| Host (x86/desktop) | referentietijd, cycles indien beschikbaar, RAM/sizeof, C/JS-pariteit | regressies en relatieve kosten; geen FM-1-capaciteit |
| FM-1 emulator / WASM-preview | functionele juistheid, crashgedrag, indicatieve timing | softwaregedrag in emulator; geen SoC-realtimebewijs |
| Echte AC791N FM-1 | target cycles/tijd per audio-block, deadline-misses, stack/RAM/flash, thermische/stabiliteitsduur | enige geldige basis voor hardware-go/no-go |

## 3. Workloads die moeten worden gemeten

Alle metingen gebruiken dezelfde commit, compilerinstellingen, sample rate en patchfixture. Leg toolchainversie, optimalisatievlaggen, klok, audio-blockgrootte en meetmethode vast.

1. **Idle / lege patch:** graph zonder audiokabels; controle dat de expliciete patchsemantiek geen verborgen audioweg activeert.
2. **Licht:** 1 stem, één VCO via VCA naar output.
3. **Typisch:** 4 stemmen, meerdere VCO's, mixer, VCF, VCA, envelope en LFO-modulatie.
4. **Polyfoon:** 8 gelijktijdige stemmen met dezelfde route.
5. **Worst-case toegestane graph:** 8 stemmen, maximaal toegestane actieve audiokabels, alle ondersteunde modules en CV/GATE/TRIGGER-modulatie.
6. **Patchwissel:** graph-validatie en graph-plan buiten de audio callback; meet piekbelasting en controleer dat de callback geen allocatie, sortering of migratie uitvoert.
7. **Duurtest:** representatieve en worst-case patch gedurende minimaal 30 minuten; registreer deadline-misses, underruns, event-/patch-queue drops en eventuele drift.

Gebruik minimaal de werkelijke SDK-audioblockgrootte. Voeg 128, 256 en 480 frames toe indien de SDK die formaten ondersteunt. De definitieve configuratie volgt uit de SDK, niet uit een aanname.

## 4. Realtime-budget

Bij 48 kHz is de beschikbare blocktijd:
- 128 frames: 2,667 ms;
- 256 frames: 5,333 ms;
- 480 frames: 10,000 ms.

Bij een bevestigde klok van 240 MHz komt 128 frames overeen met circa 640.000 klokcycli op één core. Dit is alleen een theoretische bovengrens vóór OS-, interrupt-, DMA- en audio-driverkosten. Meet de werkelijk beschikbare deadline op de target.

Acceptatie:
- Geen enkele audio-deadline-miss in de duurtest.
- Worst-case renderbudget maximaal 70% van de werkelijk beschikbare audio-deadline als streefwaarde; 70–80% is alleen conditioneel acceptabel na aantoonbare jitter-/interruptmarge. Boven 80%: NO-GO tot optimalisatie.
- Geen heapallocatie, locks, graph-sortering of file-/flash-I/O in de audio callback.
- Geen event- of patch-queue drops in de overeengekomen stress-test.
- C/JS-semantiek blijft gelijk; performance-optimalisaties mogen geen patch- of klankgedrag wijzigen.

## 5. RAM- en flash-budget

Rapporteer uit de target-linker map en runtime high-water marks:
- code/rodata en totale firmware-image;
- statische engine-, voice-, graph-, patch- en queue-opslag;
- stackgebruik per relevante taak, inclusief worst-case high-water mark;
- heapgebruik buiten de audio callback en piekallocatie bij patchwissel;
- vrije RAM na alle firmwarecomponenten;
- flashruimte voor firmware, UI-assets en patchbibliotheek.

Geen RAM- of flashlimiet wordt aangenomen voordat de exacte hardwarevariant en SDK-linkerconfiguratie zijn vastgesteld. Reserveer expliciete veiligheidsmarge; gebruik niet alle gerapporteerde vrije RAM als enginebudget.

## 6. Meetinstrumentatie

Voorkeur:
- cycle counter of hardwaretimer rond uitsluitend de rendercallback;
- aparte meting van callback-worst-case, gemiddelde, p95, p99 en maximum;
- GPIO-pulse rond callback indien een logic analyzer/oscilloscoop beschikbaar is;
- tellers voor underrun/deadline-miss, queue overflow, dropped events/patches;
- linker map, stack watermark en heap high-water mark;
- vaste build-ID en hash van elke fixture.

Als de pi32v2 geen bruikbare cycle counter exposeert, gebruik een monotone hardwaretimer met bekende resolutie en valideer de meetoverhead.

## 7. Beslispunten en optimalisatievolgorde

Bij overschrijding van het budget:
1. meet per module en per voice om de echte hotspots te lokaliseren;
2. controleer compileroptimalisatie en gegenereerde code;
3. verminder onnodige transcendentalen in de sample-lus (LUT/benaderingen alleen met numerieke parity-tests);
4. hergebruik vooraf berekende graph-plannen en coefficienten waar veilig;
5. overweeg lagere polyfonie of lagere interne oversampling pas als expliciete productkeuze;
6. herhaal alle klank-, parity-, stabiliteits- en realtime-tests.

Geen stemlimiet, kabelcap, sample rate of modulefunctionaliteit wordt stilzwijgend verlaagd om een benchmark groen te maken.

## 8. Presets en geluidsbaseline

Alle 13 bestaande fabriekspatches blijven behouden en beschermd tijdens baseline, implementatie en migratie. Een latere keuze om zes patches als snelkeuze/favorieten te tonen is uitsluitend een UI-/selectiekeuze: de overige zeven worden niet verwijderd, hernummerd of overschreven. Alle 13 blijven onderdeel van de referentie- en migratietestmatrix.

## 9. Huidige status en harde beperking

- De bestaande `tests/c_perf.c` is een hostbenchmark met `clock_gettime`; de uitkomst mag niet als FM-1-resultaat worden gepresenteerd.
- De bestaande firmware-roadmap noemt een eerdere x86-hostmeting; die is hooguit een relatieve referentie en geen target-capaciteitsmeting.
- De FM-1 SDK-toolchainbuild, linker map, emulatorbenchmark en fysieke targetmeting zijn in deze fase niet uitgevoerd.
- Hardware GO vereist een succesvolle target-build én een echte FM-1-meting. Zonder beide blijft de uitkomst **ONBEKEND / NO-GO voor firmwaredeployment**.
- Geen firmwareflash of deployment is onderdeel van dit benchmarkplan.
