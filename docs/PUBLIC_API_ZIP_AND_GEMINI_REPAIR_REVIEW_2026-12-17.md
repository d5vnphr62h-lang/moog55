# M55 Pocket — review van Gemini Public API ZIP en officiële FM-1 API

**Datum:** 2026-12-17  
**Inkomend bestand:** `M55_Public_API_Summary_2026-12-17.zip`  
**Repository-basis gecontroleerd:** `main` = `c3022e439960c034402b286f2f839b9f153a6062`  
**Officiële SDK-bron gecontroleerd:** `m-vave/fm1_open` `1c93fc6b3cf8a121b0cd1f96c117583972779087`  
**Doel:** Claude een controleerbare, brongebonden API-/licentie- en reparatiebrief geven.  
**Status:** documentatie-audit; geen firmwarebuild, geen targettest en geen fysieke hardwaretest.

## 1. Inhoud van de ZIP — volledige inventaris

De ZIP-integriteitscontrole slaagde. Het archief bevat exact één bestand:

- `public_api_summary_en_reparatie.md` (14,069 bytes).

Er is **geen afzonderlijke Gemini-brief aan ChatGPT/Claude** in dit archief. Het enige Markdown-bestand is een samenvatting/reparatieverslag met codefragmenten en testclaims.

Belangrijk: het bestand bevat geen complete vervangende bronbestanden, geen toepasbare unified diff voor de volledige engine, geen testproject en geen logs/binaries. Het bevat slechts gedeeltelijke diff-hunks en fragmenten (onder meer allocator wrappers en SPSC push). De opgesomde reparaties kunnen daarom niet veilig als code worden overgenomen.

## 2. Beoordeling van Gemini's reparatieclaims

| Claim in ZIP | Beoordeling | Waarom / wat nog nodig is |
|---|---|---|
| Geen allocaties/vrijgaven in render | **Plausibel, niet verifieerbaar uit ZIP** | Volledige constructors, ownership, shutdown en rendercode ontbreken. Vereis een echte allocatie-audit en instrumenteerde test op de exacte kandidaatcommit. |
| Module-instanties registreren in `core->modules[]` | **Niet bewezen** | Geen volledige init-, vtable-, port- of graph-dispatchcode. Registratie alleen bewijst geen werkende graph-render. |
| C11 atomics lossen SPSC op | **Onvolledig** | Acquire/release is nodig, maar producer/consumer-eigenaarschap, wraparound, init, queue-full, geheugenmodel en target-lock-free gedrag moeten worden getest. C11 garandeert niet dat `atomic_uint` op de FM-1 lock-free is. Bewijs met `atomic_is_lock_free`/target-build en inspectie van gegenereerde code. |
| `atomic_uint` is lock-free gegarandeerd op target | **Onjuist als algemene C11-claim** | Lock-free is implementatie-/type-/targetafhankelijk. Geen targetbewijs aangeleverd. |
| Sample-accurate events | **Niet bewezen** | De volledige eventqueue/renderlus ontbreekt. Valideer alle offsets vóór mutatie/consumptie; test volgorde bij gelijke offsets, meerdere events, blokgrens en out-of-range. Geen gedeeltelijke state-mutatie bij een fout. |
| Actieve kabels worden echt gerenderd | **Niet bewezen** | Geen volledige graph-evaluator of end-to-end audiotests. Poortvalidatie/connect/disconnect is niet hetzelfde als DSP-routing. |
| 8 onafhankelijke stemmen | **Niet bewezen** | De snippet voegt pitch/gate-arrays toe, maar geen volledige oscillator-, filter-, envelope-, note-off- en voice-steal verwerking per stem. |
| 902 exact -80 dB met `powf` | **Numerieke randvoorwaarde plausibel; formulering te absoluut** | `powf(10, -80/20)` levert floating-point-benadering van 0.0001. Test met dB-tolerantie; gebruik exacte boundary branches waar vereist. `powf` mag niet zonder timinganalyse in de audio callback worden geïntroduceerd. |
| ASan/UBSan/LSan en tests geslaagd | **Niet onafhankelijk reproduceerbaar** | Het ZIP bevat geen volledige kandidaatbron, testbestanden of ruwe logs. De vermelde uitvoer is dus een claim uit het verslag, geen door deze review herhaalde PASS. |
| TSan geblokkeerd door ASLR | **NOT TESTED** | Geen reproduceerbare TSan-run of alternatieve concurrency-test meegeleverd. |
| dsp-c en licentiegrenzen behouden | **Alleen als verslagclaim** | ZIP bevat geen patch waarmee wijzigingen gecontroleerd kunnen worden. |

### Fouten/risico's in de getoonde allocator-instrumentatie

- `m55_reset_alloc_counters()` zet ook `g_live_bytes` op nul. Als er nog allocaties leven, wordt de live-byteboekhouding onwaar; latere frees kunnen niet meer correct worden geteld.
- `m55_rt_free(ptr, bytes_hint)` vertrouwt op een externe bytes-hint. Dat is geen robuuste allocatorboekhouding en kan verkeerd tellen bij foutieve hints.
- Globale atomische tellers kunnen zelf overhead toevoegen; gebruik dit alleen in testbuilds, niet als productie-audio-mechanisme.
- De snippet toont niet hoe elke allocatie/free wordt afgedekt, noch hoe partial-init ownership en dubbele frees worden uitgesloten.

**Conclusie:** de ZIP is een nuttige defectenlijst en testplan, maar geen implementeerbare reparatiepatch. De codewijzigingen uit de ZIP zijn niet toegepast.

## 3. Officiële FM-1 API — direct gecontroleerd

Bron: openbare repository `m-vave/fm1_open`, branch `main`, commit `1c93fc6b3cf8a121b0cd1f96c117583972779087`. Bestanden rechtstreeks gelezen: `LICENSE.md`, `THIRD_PARTY.md`, `README.md`, `sdk/manifest.json`, `sdk/include/fm1.h`, `fm1_block.h`, `fm1_audio_io.h`, `fm1_engine_control.h`, `fm1_device.h`, `app/board/fm1_audio.h`, `app/audio_output.c`, `build.bat`.

### 3.1 Hardware-invoer en display

De gepubliceerde `fm1.h` definieert:

- Scherm: `FM1_SCREEN_WIDTH = 240`, `FM1_SCREEN_HEIGHT = 240`.
- Pianotoetsen: `keys` gebruikt bits 0–26, F3–G5.
- Encoders: `encoders[7]` zijn zeven signed detent-tellers.
- MASTER: afzonderlijke `knob` ADC-waarde 0–1023.
- Fysieke knoppen: `buttons` is een bitmask met 14 posities (bits 0–13).
- LED-functie: `fm1_led_set` indexeert knoppen 0–13 en pianotoetsen 14–40.
- Schermfuncties: RGB565, rechthoekvulling, blit en non-blocking DMA-submit.

Dit bevestigt het technisch correcte onderscheid: **7 encoder-detent-ingangen + aparte MASTER-potentiometer** (8 bedieningsorganen), niet acht encoders. De API biedt een directe route om het 240×240-scherm, 27 toetsen en paneelbediening te adapteren. De exacte mapping van de 14 fysieke knopbits naar de M55-bedieningsnamen moet nog tegen het FM-1-paneel en de bestaande mapping worden gevalideerd.

### 3.2 Audio — belangrijk verschil tussen nominale blockrate en board clock

`sdk/include/fm1_block.h` definieert:

- 44,100 Hz;
- 128 frames per blok;
- 2 kanalen.

`app/board/fm1_audio.h` noemt echter `FM1_AUDIO_HARDWARE_RATE 44118U` voor de ALNK-hardware. De engine-control API vraagt één stereo-outputblok van exact 128 frames; `fm1_audio_io.h` beschrijft USB als signed Q23 en Bluetooth als signed 16-bit. `fm1_engine_render()` is de bestaande stock-enginecallback, niet automatisch de M55-callback.

**Actie voor Claude:** onderzoek de exacte klok-/timerrelatie en de beoogde M55-samplerate. Niet blind 44.1 kHz hardcoderen en ook niet aannemen dat 44,118 kHz een typefout is. Documenteer of de driver rate-conversie, timercompensatie of een andere clock-domainstrategie gebruikt. De M55-renderer moet één vaste, expliciet geteste adapter krijgen.

### 3.3 Audio-ISR en realtime regels

De headers documenteren dat:

- audio wordt in vaste blokken verwerkt;
- audiofuncties `FM1_AUDIO_CODE` in volatile RAM-code-sectie moeten plaatsen;
- alle aangeroepen functies en gebruikte data veilig moeten zijn tijdens Flash-programmering;
- MIDI-, SysEx-, control- en Flash-API's niet vanuit audio/ISR-context gebruikt mogen worden;
- MIDI- en SysEx-callbacks niet mogen blokkeren, alloceren, UI tekenen, Flash schrijven of direct audio-state muteren;
- SysEx maximaal 1024 bytes is en geen receive-timestamp scheduling biedt;
- de audio-statistieken blokken, korte intervallen, overruns en piekticks rapporteren.

Dit is bruikbare implementatie-informatie voor een adapter. Het is geen bewijs dat M55 al op het apparaat draait.

### 3.4 Display, input en persistent geheugen

- `fm1_controls_read()` is de control-task interface voor keys/buttons/encoders/knob/battery.
- Schermupdates horen in de control-task; DMA-buffer blijft geleend tot pending nul.
- `fm1_flash_size/read/write/erase` biedt raw user-partition opslag, sectoren van 4096 bytes.
- Flash API is niet transactioneel; writes/erase alleen vanuit control task, niet vanuit audio-, timer-, MIDI- of SysEx-callback.
- De user-partition wordt gedeeld met bestaande instrumentprojecten/data; dit is **geen extra vrije opslagruimte**. Firmware moet beschikbare ruimte eerst op het toestel uitlezen en een versioned/CRC/two-sector schema gebruiken als herstel van vorige data vereist is.

Geen SD-kaart is nodig voor deze API-route, maar de werkelijke beschikbare flashruimte is nog niet bepaald.

## 4. Licentiecontrole — officiële SDK

### 4.1 `m-vave/fm1_open`

De GitHub API labelt de repo als `NOASSERTION`; de eigen `LICENSE.md` is daarom doorslaggevender dan het repository metadata-veld:

- Project-eigen APP-broncode: **GPL-3.0-only met FM1 SDK linking exception**.
- De uitzondering staat toe dat gedekte APP-code met de FM1 binary SDK wordt gelinkt en dat de resulterende firmware wordt verspreid onder de beschreven voorwaarden; de APP-code blijft GPLv3.
- `sdk/lib/libfm1_engine.a` is proprietary binary SDK met afzonderlijke FM1-only toestemming/voorwaarden.
- Boot/update/recovery-resources genoemd in `THIRD_PARTY.md` hebben aparte Apache-2.0-termen.
- Third-party libraries houden hun eigen MIT/Apache/BSD/Newlib/compiler-rt notices.
- Voor distributie moeten `LICENSE.md`, `THIRD_PARTY.md`, corresponderende APP-broncode, build/install scripts en toepasselijke notices behouden blijven.

**Gevolg voor M55:** houd de M55-eigen DSP/core-bestanden MPL-2.0 en file-level gescheiden van de GPL-3.0-only FM1-app/adapterlaag. Geen SDK-header, SDK-broncode, binary of GPL-appcode in de MPL-core kopiëren. Een gecombineerd firmwareproject kan aanvullende GPL/MPL-compatibiliteitsanalyse vereisen; laat de distributievorm expliciet documenteren. Deze audit is technische provenance-informatie, geen juridisch advies.

### 4.2 Build-toolchain en reproduceerbaarheid

De actuele README en `sdk/manifest.json` beschrijven:

- Windows x64 buildomgeving;
- PowerShell, `curl.exe`, `tar.exe`;
- JieLi Windows toolchain 2.5.3, PI32v2 clang 4.0.1, target r3;
- `FM1_PI32_TOOLCHAIN` moet naar de `pi32`-directory wijzen;
- manifest controleert 22 toolchainbestanden met SHA-256;
- webpreview gebruikt WASI SDK 27;
- firmware/packagecommando's zijn `build.bat` en `build.bat --package`; firmware-only route via `sdk/Build.ps1 -FirmwareOnly -Toolchain ...`.

De README noemt een SHA-256 voor `pi32/bin/clang.exe`; de manifest is de volledige controlelijst. Gebruik de volledige bijpassende Source + SDK-release, niet een willekeurige `main`-snapshot, als distributiebasis.

**Status in deze sessie:** officiële API-headers en builddocumentatie zijn gelezen, maar de JieLi Windows-toolchain is hier niet aanwezig en de firmware is niet gebouwd. De container kan GitHub niet rechtstreeks clonen en er is geen Windows toolchain in deze sessie. Firmwarebuild = **NOT TESTED**.

## 5. Welke onderdelen zijn implementeerbaar?

| Onderdeel | Beslissing | Reden |
|---|---|---|
| API-contractdocumentatie voor display/input/audio/flash | **Nu documenteren** | Gebaseerd op gepubliceerde headers. |
| Firmware adapter-ontwerp in aparte directory | **Voorbereiden, nog geen SDK-code kopiëren** | API voldoende beschreven; toolchain/buildcontext ontbreekt. |
| 27 keys, 7 encoders + MASTER, 240×240 display binding | **Implementeerbaar in adapter** | Directe public API. Hardware mapping moet nog gevalideerd worden. |
| Control-task ↔ audio-block event bridge | **Implementeerbaar met tests** | API-contextregels duidelijk; ringbuffer en ownership moeten expliciet worden ontworpen. |
| Persistent patch store | **Implementeerbaar na flash-capacity probe** | Raw flash API bestaat, maar beschikbare capaciteit is onbekend en partition wordt gedeeld. |
| M55 DSP core direct in stock engine opnemen | **Niet doen** | Stock-engine binary/licentie en M55-coregrens gescheiden houden. |
| Firmware bouwen in deze Linux-sessie | **Niet mogelijk / NOT TESTED** | Upstream build is Windows/PowerShell/JieLi-toolchain 2.5.3. |
| Firmware flashen of herstel bewijzen | **Niet doen** | Geen stock backup/recovery proof of fysiek toesteltest. |

## 6. Relatie met bestaande M55-code en PR #30

De huidige M55 `main` bevat `engine-c/` (C11 engine v2), niet de volledige `M55_Pocket_Engine_Implementation`-boom waar Gemini's verslag naar verwijst. De ZIP noemt andere paden zoals `include/m55_core.h`, `src/m55_core.c`, `src/modules/m55_902.c`. Die volledige bronbestanden zijn niet in het ZIP opgenomen. Niet proberen de fragmenten op `engine-c/m55_dsp.c` te plakken: dit zijn verschillende API-/architectuurvormen.

De bestaande `engine-c/README.md` noemt nog openstaande punten: libm-vervangers, transport/ARP/SEQ/960 in C, FM1 SDK 44.1k/128-integratie en SoC-timing. De officiële API-inspectie vult nu een deel van het adaptercontract aan, maar lost die punten niet op.

PR #30 is een documentatiehandoff voor Claude, geen implementatie-PR. Deze audit moet als aanvullende input dienen; de bestaande PR #30 wordt niet gewijzigd of gemerged.

## 7. Test- en bewijsstatus

| Test | Status |
|---|---|
| ZIP-integriteit en volledige bestandsinventaris | **PASS** |
| Volledige lezing van het enige ZIP-bestand | **PASS** |
| Vaststellen dat er geen aparte Gemini-brief/codebundle in ZIP zit | **PASS** |
| Officiële FM1 API headers/documentatie gelezen op vastgelegde upstream commit | **PASS** |
| Licentie-/noticebestanden gelezen | **PASS** |
| M55 hosttests lokaal uitgevoerd | **NOT TESTED** — repo-clone faalde door ontbrekende DNS/netwerktoegang in container |
| C11/C++17 compile en sanitizer-run van Gemini-reparatie | **NOT TESTED** — geen complete reparatiebron in ZIP |
| WASM build | **NOT TESTED** |
| FM1 firmware target build | **NOT TESTED** — Windows/JieLi-toolchain niet aanwezig |
| Emulator/SoC performance | **NOT TESTED** |
| Fysieke FM1, flash/recovery | **NOT TESTED** |

## 8. Concrete opdracht aan Claude

1. Lees dit document volledig.
2. Haal de exacte enginecandidate-bron op waarop Gemini zijn reparatieverslag baseerde. Vraag de volledige gewijzigde bestanden en een echte unified diff; accepteer geen samenvatting als code.
3. Reconcileer de kandidaat eerst met de bestaande `engine-c/` en de 13 huidige patches. Bewijs dat dit dezelfde engine/ABI betreft of maak een expliciete adapter/migratiebeslissing.
4. Maak afzonderlijke regressietests voor: allocatievrij renderpad; volledige init-failure cleanup; SPSC met precies één producer/consumer; sample offsets incl. blokgrens; graph-connect én hoorbaar audio-effect; polyfonie met verschillende pitches en note-offs; 902 dB-curve met tolerantie.
5. Voeg geen `powf` of andere zware libm-functies aan de realtime callback toe zonder targetbudgetmeting.
6. Houd de M55-core MPL-2.0. Plaats FM1-specifieke GPL-appadapter en SDK-afhankelijke code apart, met SPDX/licentienotices en bronverwijzingen.
7. Maak eerst een minimale FM1 app-/adapterbuild op de exacte Windows toolchain 2.5.3 volgens upstream manifest. Geen firmware flashen.
8. Onderzoek en documenteer 44,100 vs 44,118 Hz, Q23 stereo output, 128 frames, 240×240 RGB565, 14 knoppen, 7 encoders + MASTER en de user-flash capaciteit.
9. Werk in een aparte branch/PR; wijzig geen `dsp-c/`, geen patches en geen bestaande PR's. Merge niet.

**Besluit:** dit ZIP-bestand levert waardevolle auditinformatie en een bruikbaar officieel FM1 API-contract op, maar geen direct integreerbare reparatiecode. De volgende echte codelevering moet bestaan uit volledige bronbestanden, een reproduceerbare diff, testcommando's en logs.