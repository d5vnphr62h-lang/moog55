# Onafhankelijke audit (Claude) op de handoff van 2026-12-18

Datum 2026-12-19. Bronnen: `review/CLAUDE_CONTINUATION_HANDOFF_2026-12-18.html` (branch `firmware/first-flashable-mvp-plan-2026-12-18`), firmwarebranch `73400eed442cc46307409ce411855372039e3f1e`, `main` van de dag, PR #74 (`66db681`), PR #75 (`857bcc9`), eigen clones van RemoteFM1 `3c11686`, RemoteFM1IOS `bb83b0a`, FM1VST `b76c291`.

Legenda: 🟢 zelf uitgevoerd · 🔵 gelezen · ❓ onbekend of alleen op hardware te bewijzen. Statussen: bevestigd / weerlegd / onbekend / alleen host of simulator bewezen.

## Correctie op de handoff
De handoff zegt dat ik eerder PR #75, AUv3-realtime-threading en GarageBand-iOS-routing heb beoordeeld. **Dat klopt niet.** PR #75 heb ik pas op 2026-12-19 gereviewd (comment op #75). AUv3-code staat niet in deze repo en ik heb geen AUv3-realtimecode gelezen of getest. GarageBand-routing komt hier alleen uit de documentatie van RemoteFM1IOS.

## Tabel

| # | Punt | Status | Bewijs |
|---|---|---|---|
| A1 | M55 bevat een AUv3 of realtime-AU-render | **weerlegd als bestaand**: er is geen AUv3-code in moog55 | 🔵 bestandslijst `main` en firmwarebranch |
| A2 | RemoteFM1IOS draait de core op een eigen thread met render-ahead (host-buffer + 6 ms, brokken van 64) | bevestigd in documentatie; **alleen simulator/Mac** | 🔵 `RemoteFM1IOS/PLAN.md` r. 266-269 |
| A3 | CoreMIDI vanuit een AUv3-extensie werkt | **onbekend** (bron: "not confirmed by Apple's documentation") | 🔵 `PLAN.md` §5 |
| A4 | GarageBand laadt het RemoteFM1-AUv3 en routeert MIDI | **onbekend**; terugvalroute B "works in AUM, not in GarageBand" | 🔵 `PLAN.md` r. 135 |
| A5 | USB-audio naar FM-1 én BLE-paneel tegelijk | **onbekend** | ❓ geen test in de bron |
| A6 | M55 `engine-c` is realtime-veilig genoeg voor een audiothread | **gedeeltelijk weerlegd**: 16 `tanhf` per stem per sample, `expf`/`exp2f`/`sinf`/`fmodf`/`powf` per sample; geen sample-offset in `m55_event_t`; geen `m55_engine_panic()`; SPSC-wachtrij vereist één producer | 🔵 `engine-c/m55_dsp.c`; 🟢 native kost 12,73 % van één hostkern (8 stemmen, `tests/c_perf.c`) |
| B1 | Objecten-ID's stabiel, `OBJ_SETTINGS` niet voor patches | **bevestigd** | 🔵 `firmware/app/app.h` r. 12-19: `OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE` eerst, patches `OBJ_USER_PATCH0..3`; `app.c` r. 886/900 gebruikt `OBJ_SETTINGS` alleen voor instellingen |
| B2 | 4 gebruikerspatches, ieder een eigen A/B-paar, torn-write-veilig | **bevestigd in code**, host-sim in CI; hardware ❓ | 🔵 `app.h` r. 19 `APP_STORE_MAP`; `user_patches.c` r. 3 ("CRC-checked A/B sectors") |
| B3 | Schemaversie en lengtecontrole bij laden | **bevestigd** | 🔵 `user_patches.c` r. 226-227 (`magic`, `schema`, `state_bytes`); r. 235-238 legacy-pad |
| B4 | Migratie schema 2→3 (PR #81) werkt op flash | **onbekend**; hostsuite van #81 op kop `5562134` 🟢 exit 0 | zie PR #81 |
| B5 | Flashslijtage: aantal schrijfacties per bedieningshandeling | **onbekend** | ❓ niet nagegaan of `settings_save` bij elke octaaf- of presetwissel schrijft; aanbevolen: telling in host-sim |
| B6 | 12 factory + 4 user + INIT, FullState | **gedeeltelijk**: 4 user-slots en schema in code gezien; "INIT als werkbuffer" en FullState zijn ontwerp (PR #105 titel), niet door mij getest | 🔵 |
| C1 | Bestandsmatrix licenties | **gedaan voor RemoteFM1/FM1VST/RemoteFM1IOS** | `docs/REMOTE_FM1_RFM1_AUV3_FEASIBILITY_CLAUDE_ADDENDUM.md` §6 (branch `docs/rfm1-auv3-feasibility-2026-12-19`) |
| C2 | M55 mag MPL-2.0 zijn | **bevestigd als beleid**, maar root-`LICENSE` ontbreekt tot de herkomstverklaring van de oorspronkelijke webplayer | 🔵 `docs/LICENSING_POLICY.md`, `docs/OVERDRACHT_2026-12-17_LICENTIE.md` |
| C3 | Ableton Link niet inschakelen | **bevestigd**: GPL-3.0-only, zou de hele firmware GPL maken | 🔵 fm1-base |
| D1 | PR #74 (architectuur) klopt met bronnen | **bevestigd**, geen blokkers | 🟢 SHA's, SPDX, MIDI-kanalen nagelopen; comment op #74 |
| D2 | PR #75 (RemoteFM1 op kanaal 15) klopt | **bevestigd** tegen `proto/rfm1.h` | 🟢 run_all exit 0; comment op #75 |
| D3 | Stock V16 stuurt encoder/knop-MIDI | **onbekend** | ❓ alleen een meting met echte V16 beslist (zie §Owner-test) |

## Top 3 risico's
1. **Rekentijd in WebAssembly** (RemoteFM1-route): 15-25× native bij een andere firmware; M55 native 12,73 % van één kern. Niet gemeten in wasm.
2. **Flashgrens**: geen geverifieerde backup van déze FM-1, herstelroute onbekend; V15 is een terugval, geen backup. Poort: identiteit `FM-1_1200`, backup, herstel, uitdrukkelijke toestemming.
3. **Aannames over GarageBand**: AUv3-CoreMIDI, USB-audio + BLE tegelijk en V16-encoderuitvoer zijn alle drie onbewezen.

## Eerstvolgende test zonder flashrisico
`.rfm1`-bouw van M55 op een computer met Emscripten en `rfm1_run` voor "× realtime" (zie addendum §7, T1-T3). Daarnaast, zonder bouw: de host-sim een telling laten loggen van `plat_store_save`-aanroepen per bedieningshandeling (B5).

## Test voor de eigenaar (iPhone, FM-1, GarageBand), niets flashen
Noteer per stap iOS-, GarageBand- en FM-1-firmwareversie (V16 of RemoteFM1) en de verbinding (USB of BLE).
1. **V16-meting:** een MIDI-monitor-app op de iPhone, FM-1 via BLE of USB; alle toetsen, elke encoder, MASTER en elke knop één voor één. Wat komt er binnen? Dit beslist D3.
2. **GarageBand + V16:** instrumentspoor, FM-1 als MIDI-bron. Spelen de toetsen een GarageBand-instrument?
3. **RemoteFM1-app standalone** (alleen bij RemoteFM1-firmware): paneelsessie, toets, encoder, LED.
4. **AUv3 in AUM, dan in GarageBand:** laadt het, komen noten door, blijft de patch na heropenen van het project?
5. **USB-audio naar de FM-1 en tegelijk BLE-paneel**, 10 minuten: hoorbare uitval ja/nee.
6. Scheiding web-speler: tabblad sluiten en FM-1 bespelen; blijft er geluid, dan is het de eigen FM-1-sound.

Wat deze audit **niet** claimt: een werkende GarageBand-route, een werkende FM-1-installatie, wasm-prestaties, of een geteste flashgrens.

Claude-Session: https://claude.ai/code/session_01Wq7amFz137UvdFCkahi1JF
