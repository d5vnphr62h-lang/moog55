# Haalbaarheid: M55 als `.rfm1`-core in RemoteFM1 (iPhone, AUv3, GarageBand)

Onafhankelijke aanvulling op issue #73, naast `docs/REMOTE_FM1_RFM1_AUV3_FEASIBILITY.md` uit PR #74 (andere bestandsnaam om een samenvoegconflict te vermijden). De twee rapporten zijn het in de kern eens; de verschillen staan in §10. Datum 2026-12-19. Auteur: Claude (Sonnet 5.5). Alleen documentatie; geen code, geen main-wijziging.

Legenda: 🟢 zelf uitgevoerd in deze sessie · 🔵 uit de bron gelezen (bestand/regel genoemd) · ❓ niet bewezen / vereist test op het apparaat. Een ❓ is geen "nee".

## 0. Gepinde bronnen

| Bron | Commit | Datum | Hoe gelezen |
|---|---|---|---|
| `Quixotic7/RemoteFM1IOS` | `bb83b0aa9cee44ab6167ea6430046566e2a5a3aa` | 2026-12-14 | ondiepe clone, bestanden gelezen; submodules niet uitgecheckt |
| `Quixotic7/FM1VST` | `b76c291adecb616d6e66bad3b4e080fc0e947db2` | 2026-12-14 | ondiepe clone |
| in RemoteFM1IOS gepind: FM1VST | `9959b50ed1a97ee752758b6313ddf21f86da59c7` | | alleen gitlink gelezen, **niet** gelijk aan de HEAD hierboven |
| in RemoteFM1IOS gepind: RemoteFM1 | `18c6a82b2b7d8ac68af4d5a54f0d394e671b38c8` | | alleen gitlink |
| in RemoteFM1IOS gepind: fm1-base | `3c4a57eea659f942b0c80a99949dddafc094a57b` | | alleen gitlink |
| M55-firmware `fm1-base`-pin | `aa9042691c1a51c9c0360a708e9f94196cbd4e8b` | | `firmware/build.sh` op `firmware/first-flashable-mvp-plan-2026-12-18` |
| `d5vnphr62h-lang/moog55` `main` | `c71c1939f74fb5e1f1888e1033592e19d01e109c` | 2026-12-18 | basis van deze branch |
| moog55 firmwarebranch | `73400eed442cc46307409ce411855372039e3f1e` (kop bij schrijven: `73400ee…`) | 2026-12-18 | `firmware/app/*` gelezen |

Let op: de twee pins van `fm1-base` verschillen (M55 `aa90426` ≠ RemoteFM1IOS `3c4a57e`). FM1VST pint per core zijn eigen `fm1-base` (zie `core-glue/fm1base/README.md`, tabel). Een M55-core krijgt dus een eigen pin; die moet apart kloppen met de glue.

## 1. Conclusie

**Haalbaar met adapter, niet aangetoond.**

1. 🔵 De ABI die RemoteFM1 verwacht is **niet** "synth-engine met `render()`". Een `.rfm1` is een **volledige FM-1-firmware** (paneel, 240×240-scherm, LED's, flash, MIDI) gecompileerd naar WebAssembly (`docs/RFM1.md`, `core-api/fm1core.h`).
2. 🔵 De adapter van `engine-c` naar die ABI bestaat al voor driekwart: `firmware/app/app.c` is een `fm1-base`-app (`app_init`, `app_render(int32_t *lr, …)`, `app_frame`, …), en FM1VST heeft een `core-glue/fm1base/`-familie die zulke apps als `fm1core_t` verpakt (`core_<app>.c` + `.cmake` + `_desc.c`, regels in `core-glue/fm1base/README.md`). De missende laag is dus **een glue-bestandstrio voor M55 in FM1VST**, niet een nieuwe engine-adapter. De issuetekst ("engine-c → fm1core_t") lost zo op in twee bestaande lagen.
3. ❓ Er is nooit een `.rfm1` van M55 gebouwd. Emscripten en netwerk ontbreken in deze sandbox; niets hiervan is uitgevoerd.
4. ❓ **Grootste technische risico: rekentijd.** RemoteFM1IOS `PLAN.md` (§9) schrijft: "Sound costs 15–25× native" in de wasm3-interpreter. 🟢 De M55 C-engine kost op deze host (x86, `-O2`, 8 stemmen, `tests/c_perf.c`) **12,73 % van één kern** (10 s audio in 1,273 s, 7,9× realtime). Als de 15–25× uit PLAN.md (gemeten aan een andere firmware, ChoralRoot, op andere hardware) ook voor M55 geldt, wordt dat 190–320 % van een kern, dus niet realtime. Er is hier geen reden dat die factor klopt voor M55 en geen reden dat hij niet klopt: **meten**. Mijn eerdere inventaris van `engine-c` noemt 16 `tanhf` per stem per sample, wat in een interpreter extra zwaar kan zijn.
5. 🔵 **Licentie:** de bouwketen (`fm1core.h`, `rfm1_shim.c`, `cmake/FM1Rfm1.cmake`, de `fm1base`-glue) is `GPL-3.0-only`. Het `.rfm1`-bestand zou dus als geheel onder GPL-3.0-only worden verspreid; M55's eigen bronbestanden kunnen MPL-2.0 blijven (zie §6). Dit is geen juridisch advies.
6. ❓ GarageBand: RemoteFM1 meldt zichzelf als AUv3-instrument voor GarageBand (`docs/APP-STORE.md` r. 35, r. 99), maar `PLAN.md` (statusregel 9) zegt: "Nothing yet on the iPhone, the real FM-1 or a real host (AUM, GarageBand)". Die statusregel is gedateerd 2026-10-28; de repo-HEAD is van 2026-12-14. Geen hosttest van GarageBand in de bron aangetroffen.

## 2. ABI en audio-render-mapping

### 2.1 Wat RemoteFM1 van een core vraagt 🔵

`fm1core.h` ABI 6 (ABI 5 wordt nog geladen). Eén exportsymbool `fm1core_get(abi)` geeft een `fm1core_t` met: `id`, `name`, `version`, `source_url`, `family`, `license`, `flash_size` (1 MiB), `button_names[14]`, `params`, `panel` (`fm1panel_t`), `keymap`, en functies `options`, `boot_options`, `init`, `tick(ms)`, `frame()`, `idle()`, `audio(int16_t *stereo, frames)`, `midi_in(uint32_t pkt)`, `midi_out_take(uint32_t *pkt)`, `shutdown`, `halted`, `flash_stage`, `flash`, `flash_dirty`, `flash_sync`, `param_epoch`, `knob_target`, `credits`.

In het `.rfm1`-bestand (`docs/RFM1-FORMAT.md` §2) zijn dat vlakke exports (`rfm1_init`, `rfm1_tick`, `rfm1_frame`, `rfm1_idle`, `rfm1_audio(out, frames)`, `rfm1_midi_in`, `rfm1_midi_out_take`, `rfm1_flash_*`, `rfm1_alloc/free`, `rfm1_layout`, …), omdat een host geen wasm32-functiepointers kan aanroepen. Imports alleen uit `wasi_snapshot_preview1`: `fd_write`, `fd_read`, `fd_close`, `fd_seek`, `clock_time_get`, `proc_exit`. Daarbuiten wordt het bestand geweigerd.

### 2.2 Audio-eisen 🔵

| Eis | Waarde | Bron |
|---|---|---|
| Samplefrequentie | 44 100 Hz vast (`FM1P_FS`) | `fm1core.h` |
| Blokgrootte | `audio()` krijgt een veelvoud van **128 frames** (`FM1P_BLOCK`) | `fm1core.h` |
| Formaat | **interleaved stereo `int16`** | `fm1core.h` |
| Klok | host roept `tick(ms)` per ms, `frame()` elke 15 ms, daarna `audio()` per verschuldigd blok; één thread tegelijk, de core start zelf geen threads | `fm1core.h` THREADING CONTRACT |
| Geheugen | één vast geheugen, standaard 8 MiB, max 32 MiB, geen `memory.grow` | `RFM1-FORMAT.md` §6 |
| WebAssembly | geen SIMD, threads, referentietypes, tail calls, uitzonderingen; alleen `memory.copy`/`memory.fill` van bulk-memory | `RFM1-FORMAT.md` §6 |
| Floating point | bouwen met `-ffp-contract=off` | `RFM1-FORMAT.md` §6 |
| Extra kanalen | optioneel 4–10 kanalen via `fm1core_audio_out` | `fm1core.h` |

### 2.3 Mapping M55 → ABI

| fm1core / `.rfm1` | M55 vandaag | Verschil | Wie lost het op |
|---|---|---|---|
| `audio(int16 stereo, frames)`, 128 | `app_render(int32_t *lr, n, master_q12)`, `APP_BLOCK` 256, 24-bit (`firmware/app/app.h`) | blokgrootte 256↔128, 24-bit→16-bit | `core-glue/fm1base/core_<app>.c` roept `app_render(lr, n, APP_GAIN(master_pos))` aan (gelezen in o.a. `core_amb.c:200`). Of de glue 256-blokken uit 128-blokken opbouwt en 24→16 bit afrondt is niet door mij nagegaan ❓ |
| `init`, `tick`, `frame`, `idle` | `app_init`, `app_ui_init`, `app_frame`, `app_input_only` | naam | fm1base-glue |
| `midi_in`/`midi_out_take` | MIDI via `plat`-laag van fm1-base | | fm1base-glue ❓ per functie niet getest |
| flash 1 MiB | `APP_STORE_MAP` met 7 objecten tot 0xFC000 (`app.h`) | de glue levert een RAM-image van 1 MiB | fm1base-glue (`storage.c`) |
| Radio | `fm1.toml`: `ble = true`, `ble_stack = "own"` | de glue gebruikt `radio_none.c` (README fm1base) | geen probleem: de core hoeft geen BLE |
| `APP_TOUCH`, `APP_HOST_EXPECT` | aan in `app.h` | glue heeft `lib/touch.c` met `APP_TOUCH`; `APP_HOST_EXPECT` ❓ | uitzoeken bij de eerste build |
| Wasm-geheugen | `sizeof(m55_engine_t)=150920` 🟢 plus patches (352 B/patch) | past ruim in 8 MiB | ok, tenzij factory-/schermdata groot is ❓ |

Aanbevolen glue: `core-glue/fm1base/core_m55.c`, `core_m55.cmake`, `core_m55_desc.c`, plus één regel `fm1_add_rfm1(m55 AUTHORS "…")` (`docs/RFM1.md`). `engine-c` hoeft hiervoor **niet** te veranderen.

## 3. MIDI- en paneelmapping 🔵

- MIDI: `midi_in(uint32_t pkt)` neemt een USB-MIDI-pakket; `midi_out_take` levert pakketten terug. In de AU wordt host-MIDI op zijn frame toegepast en de MIDI-uit van de core naar de AU-MIDI-uitgang gestuurd (`PLAN.md` r. 144).
- Paneel (`fm1panel_t`): `keys` en `buttons` als bitmaskers (27 toetsen, 14 knoppen), `enc[7]` als nog niet verwerkte tikken (+ = rechtsom), `master` 0..1023, `key_vel`, `key_lean`; core→host: `led[11][4]` helderheid, `lcd[240*240]` RGB565, `lcd_writes`. Dat is een **bestaande, vaste paneeltaal**; M55 hoeft geen eigen paneelprotocol te verzinnen.
- FM-1 als bedieningspaneel: RemoteFM1IOS gebruikt de **RemoteFM1-firmware op de FM-1** als paneel (SESSION/LEDS/TILES via SysEx over BLE-MIDI of USB-MIDI; `PLAN.md` r. 14 e.v., r. 20). Dat is een ander pad dan de **stock V16** van M-VAVE. Stock V16 vraagt dus een eigen meting (zie `docs/FM1_MIDI_TWOWAY_BLE.md`); de RemoteFM1-pad is wel gespecificeerd.
- Bandbreedte: mijn eerdere notitie noemde ~5,5 KB/s BLE-SysEx; `PLAN.md` r. 237 noemt "about 35 KB/s with 0.2.2". Die twee kloppen niet met elkaar (andere firmwareversie of andere meetmethode). ❓ Niet zelf gemeten; het is voor de schermverversie relevant ("a page change takes a moment, shown whole").
- Meerdere hosts: een SESSION-start wint altijd; twee hosts nemen de FM-1 steeds van elkaar terug (`PLAN.md` r. 78-86). Voor de test: niet tegelijk de standalone app én de AU én de webspeler op dezelfde FM-1 verbinden.

## 4. GarageBand, USB-audio en BLE-MIDI

### 4.1 Wat de bron zegt 🔵

- "One app, two forms: a standalone app and an AUv3 instrument (AUM, Logic for iPad, GarageBand, …)" (`PLAN.md` r. 14). `docs/APP-STORE.md` r. 99: in GarageBand "Audio Units › Quixotic7 › RemoteFM1".
- De core draait in de **render-kernel van de AU**, op een eigen core-thread met een ring-buffer "render ahead" (host-buffer + 6 ms, brokken van 64 frames). Latentie = doel + één brok: 512 frames (10,7 ms) bij 128-frame buffers en 48 kHz; de AU meldt dit als `latency` (`PLAN.md` r. 266-269).
- Op de iPhone 13 Pro Max van de ontwikkelaar (2026-10-28) verdwenen audio-uitval als de FM-1 als USB-geluidskaart diende, na render-ahead (`PLAN.md` r. 277-279). Dat gaat over de **standalone-app**, niet over GarageBand.
- CoreMIDI vanuit een AUv3-extensie: "not confirmed by Apple's documentation". Terugval B (host-MIDI-routing AU-MIDI-uit → FM-1, FM-1 → AU-MIDI-in) "works in AUM, not in GarageBand" (`PLAN.md` r. 135). Terugval A: de standalone-app als brug met een gedeelde geheugenring in de App Group; de app moet dan draaien.

### 4.2 Wat uit eerdere zoekacties kwam (❓ niet opnieuw geverifieerd in deze sessie)

GarageBand iOS kan een Bluetooth-MIDI-apparaat gebruiken om Touch Instruments te bespelen. GarageBand ondersteunt geen MIDI-processor-AUv3's en heeft geen MIDI-uit; RouteMIDI (AUv3) is een bekende omweg met wisselende resultaten. Controleer dit voor je erop bouwt.

### 4.3 Beoordeling

| Claim | Status |
|---|---|
| RemoteFM1 laadt als AUv3 in AUM met een `.rfm1`-core | 🔵 gedocumenteerd, simulator-getest; echte host ❓ |
| Idem in GarageBand | ❓ geen test in de bron; terugvalroute B werkt daar volgens de bron niet |
| USB-audio naar de FM-1 én BLE-MIDI voor bediening tegelijk | ❓ **onbewezen**. Alleen USB-audio-alleen is gemeld stabiel (standalone). De aanname dat de AU-audio door iOS naar de USB-FM-1 gerouteerd wordt terwijl BLE-SysEx loopt is niet getest |
| Bidirectionele MIDI GarageBand ↔ FM-1 | ❓ GarageBand mist MIDI-uit; terugkoppeling moet via de AU-kant (MIDI-uit van de AU) of de FM-1 los |
| Latentie 10,7 ms is voldoende | ❓ gemeten door de bron in de simulator; niet met M55 |

## 5. Blokkades en onbewezen aannames

1. ❓ Rekentijd in wasm3 (§1 punt 4). Maatregel: bouw eerst een `rfm1_run`-test (zit in FM1VST, `docs/RFM1.md`) en meet "× realtime" vóór enige iPhone-test. Mogelijke winst: `tanhf` vervangen door een benadering, `logf/atanf` constanten voorberekenen (`m55_math.h`-taak).
2. ❓ `fm1base`-glue moet M55's `fm1.toml` en `app.h` accepteren (`APP_HOST_EXPECT`, `o2`-lijsten met `target_math.h`, eigen `include/math.h`). Pas bij een echte build zichtbaar.
3. ❓ Emscripten-toolchain (FM1VST noemt 6.0.13) is hier niet beschikbaar.
4. 🔵 Alleen `wasi_snapshot_preview1`-imports; M55 mag geen bestandssysteem of netwerk aanroepen. De huidige `firmware/app` doet dat niet, voor zover ik las; ❓ niet gebouwd.
5. 🔵 De Tier 2-parameterkaart (`params`) is in `.rfm1` v1 niet bereikbaar (`RFM1-FORMAT.md` §2): host-automatie van M55-parameters via de AU zal dus beperkt zijn tot wat paneel en MIDI doen.
6. ❓ De lease/"twee hosts"-situatie (§3).
7. ❓ Geen GarageBand-test bij de bron; geen M55-`.rfm1` gebouwd.
8. De pins van `fm1-base` lopen uiteen (§0): vastleggen welke versie de M55-core gebruikt.

## 6. Licentiematrix (bestand per bestand)

Alle SPDX-regels zijn uit de bestanden zelf gelezen op de genoemde commit. Licenties worden **niet** tot één licentie samengevoegd.

| Bestand of map | Commit | SPDX / licentie | Gevolg voor M55 |
|---|---|---|---|
| FM1VST `core-api/fm1core.h` | `b76c291` | GPL-3.0-only | de ABI-header; elke core die hem insluit, is combinatiewerk |
| FM1VST `core-glue/common/rfm1_shim.c` | `b76c291` | GPL-3.0-only | zit in elk `.rfm1`-bestand |
| FM1VST `cmake/FM1Rfm1.cmake` | `b76c291` | GPL-3.0-only | buildscript |
| FM1VST `core-glue/fm1base/*`, `core-glue/plat/*` (voorbeelden gelezen) | `b76c291` | GPL-3.0-only | de glue voor een M55-core zou dezelfde SPDX krijgen |
| FM1VST `core-api/rfm1_ep.h`, `rfm1_ext.h`, `rfm1_move.h` | `b76c291` | MPL-2.0 | herbruikbaar per bestand ("vendor it", `RFM1.md`) |
| FM1VST `LICENSE` | `b76c291` | GPL-3.0 (volledige tekst) | |
| RemoteFM1IOS `AU/*`, `App/*` (15 bestanden met SPDX) | `bb83b0a` | GPL-3.0-only | niet kopiëren naar M55 |
| RemoteFM1IOS `RFMKit/Sources`: 118× GPL-3.0-only, 9× MPL-2.0, 1× MIT; **37 Swift/C-bestanden zonder SPDX-regel** | `bb83b0a` | GPL-3.0-only is de standaard volgens README §Licence | de 37 bestanden zonder regel: licentie volgt alleen uit README ❓ |
| RemoteFM1IOS MPL-uitzonderingen (README): `MidiMap.swift`, `MidiLearn.swift`, `RFMMidiMap.{h,cpp}`, OMX27-bestanden en hun tests | `bb83b0a` | MPL-2.0 | enige uit deze app direct bruikbare MPL-bestanden |
| `RFMKit/Sources/CWasm3` (wasm3 v0.5.0) | `bb83b0a` | MIT | |
| fm1-base (per bestand) | pin `aa90426` (M55) / `3c4a57e` (RemoteFM1IOS) | MPL-2.0 per bestand (eerder gelezen); Ableton Link is GPL-3.0-only en mag niet aan | de M55-app gebruikt Link niet |
| RemoteFM1 `proto/rfm1.h`, `firmware/`, portable host-C | pin `18c6a82` | MPL-2.0 (vanaf de commits van 2026-10-30; oudere GPL) | submodule niet uitgecheckt; hier niet opnieuw gelezen ❓ |
| M55 eigen code | `main` `c71c193` | beleid: MPL-2.0; nog geen root-`LICENSE` (wacht op herkomstverklaring van de oorspronkelijke webplayer, zie `docs/OVERDRACHT_2026-12-17_LICENTIE.md`) | |

Afleiding (🔵 uit het manifestformaat, geen juridisch advies): `RFM1-FORMAT.md` §4 zegt dat het manifest de licentie van het bestand noemt en dat voor een GPL-firmware ook de glue (FM1VST op een commit) tot de "corresponding source" hoort. Een `.rfm1` met `rfm1_shim.c` is dus GPL-3.0-only als geheel. MPL-2.0 §3.3 laat toe dat een "Larger Work" onder GPL wordt verspreid, mits de MPL-bestanden niet als "Incompatible With Secondary Licenses" zijn gemarkeerd. **Controleer dat in M55's koppen vóór de eerste release.** Praktisch: houd de glue in een apart GPL-repository of een fork van FM1VST, en laat M55's eigen bestanden onaangetast MPL-2.0.

## 7. Minimaal testplan

Geen flashrisico: alles hieronder werkt zonder de FM-1 te flashen.

| # | Test | Waar | Doel | Pass |
|---|---|---|---|---|
| T1 | `.rfm1` van M55 bouwen met FM1VST (`FM1_RFM1_ONLY`, `FM1_ONLY_CORES=m55`) | Mac of Linux met Emscripten | glue + app compileren | bestand ontstaat; `rfm1_check` slaagt |
| T2 | `rfm1_run` (FM1VST-tool) draait de core headless | idem | "× realtime" van M55 in wasm3 | ≥ 3× realtime op een iPhone-klasse CPU; anders eerst optimaliseren |
| T3 | Bit-vergelijking: dezelfde noten via de host-C-engine en `rfm1_run` | idem | wasm geeft hetzelfde geluid (`-ffp-contract=off`) | RMS-verschil ≤ de bestaande parity-tolerantie |
| T4 | `.rfm1` importeren in RemoteFM1 standalone (Bestanden → "Add firmware…") | iPhone, geen FM-1 | laden, geluid via iPhone-luidspreker | geen underruns |
| T5 | Zelfde in de AUv3 in AUM | iPhone | AU-pad, MIDI in, `fullState` | geluid, patch blijft na project-herlaad |
| T6 | Zelfde in **GarageBand**: instrumentspoor › Audio Units › RemoteFM1 | iPhone | echte GarageBand-host | laden, noten, opnemen, project heropenen |
| T7 | FM-1 (RemoteFM1-firmware) als paneel via BLE; knoppen/toetsen/LED's | iPhone + FM-1 | paneelpad | toets/encoder werkt, LED's volgen |
| T8 | USB-audio naar de FM-1 terwijl BLE-paneel loopt, 10 min | iPhone + FM-1 | gelijktijdigheid (nu ❓) | geen uitval in beide |
| T9 | T7 + T8 binnen GarageBand | idem | de gewenste keten | zoals T8, in GarageBand |

Meetwaarden vastleggen: iOS-versie, GarageBand-versie, FM-1-firmware (RemoteFM1-versie of stock V16), verbindingstype, underrun-teller, hoorbare uitval, latentie.

## 8. Beslismatrix

| Criterium | iPhone + RemoteFM1 + `.rfm1` | Native M55-firmware op de FM-1 |
|---|---|---|
| Bestaat vandaag | RemoteFM1IOS (TestFlight), `.rfm1`-importeren gemeld werkend voor andere cores | `firmware/app` in de repo, host-simulator via CI |
| Hardwarerisico | geen flash nodig | flash vereist; poort: identiteit, volledige backup, herstelroute, toestemming |
| CPU | wasm3-interpreter, 15–25× native bij ChoralRoot (❓ voor M55) | native op JieLi-chip; kostenschatting M55 ❓ |
| DAW/GarageBand | AUv3 in GarageBand ❓ niet getest | via USB-audio/-MIDI naar de iPhone; GarageBand-route apart te testen |
| Los gebruik zonder iPhone | nee | ja |
| Licentie | `.rfm1` als geheel GPL-3.0-only | MPL-2.0 per bestand mogelijk (eigen BLE-stack, zonder JieLi-bibliotheken; zie `firmware/build.sh`) |
| Afhankelijk van | FM1VST-glue, Emscripten, RemoteFM1-onderhoud | fm1-base-pin, JieLi-toolchain, flash-poorten |
| Eerste bewijs | T1–T3 op een computer | host-simulator in CI (bestaat al) |

De twee routes sluiten elkaar niet uit: de **zelfde `firmware/app`** voedt beide.

## 9. Aanbeveling voor de eerstvolgende kleine stap

**T1 + T2 + T3 op een computer** (geen iPhone, geen FM-1, geen flash): een M55-glue-trio in een fork van FM1VST bouwen, `.rfm1` genereren en met `rfm1_run` meten hoeveel × realtime de core draait. Als dat onder ~3× realtime valt, eerst `m55_math.h` (benaderde `tanhf`, voorberekende constanten) en een lager stemmenaantal, daarna pas de iPhone. Dit beantwoordt de twee grootste onzekerheden (rekentijd, buildbaarheid) zonder hardware.

Wat dit rapport **niet** claimt: een gebouwd `.rfm1`, een werkende GarageBand-route, gelijktijdig USB-audio + BLE, of M55-prestaties in wasm.

## 10. Verschil met het rapport in PR #74

- 🟢 Gecontroleerd en juist bevonden (tegen een eigen clone): blob-SHA's van `fm1core.h` (`a7c9858…`), `RFM1-FORMAT.md` (`f70bef0…`), `proto/rfm1.h` (`0f03523…`), `rfm_app.c` (`708ac93…`), `LICENSING.md` (`4b45457…`); MPL-2.0 SPDX in `proto/rfm1.h`, `host/src/panel.c`, `host/include/rfm/panel.h`, `firmware/src/rfm_app.c`; MASTER = CC7 (MSB) + CC39 (LSB) op kanaal 15; encoders CC16+e, waarde 64+delta, max 63 per bericht; BLE-audiomodus bestaat (`docs/BLE-AUDIO.md`, 0.3.6).
- Aanvulling hier, niet in #74: de adapter naar `fm1core_t` hoeft niet rechtstreeks op `engine-c`. `firmware/app` (fm1-base-app) + `core-glue/fm1base/` in FM1VST is al de bestaande brug (§2.3). #74 baseert zich op `main`, waar `firmware/` nog niet staat.
- Aanvulling hier: native rekenkost 🟢 12,73 % van één hostkern (8 stemmen) naast PLAN.md's 15-25x voor wasm3 (§1 punt 4). #74 zegt terecht "niet afleiden uit ChoralRoot/FIZZ" maar geeft geen eigen M55-getal.
- Aanvulling hier: MPL-2.0 §3.3 (Larger Work onder GPL) voor het combinatiewerk `.rfm1` (§6); geen juridisch advies.

Claude-Session: https://claude.ai/code/session_01Wq7amFz137UvdFCkahi1JF
