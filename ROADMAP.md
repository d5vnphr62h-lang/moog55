# Roadmap M55 Pocket — van webspeler naar FM-1-firmware
Stand 2026-12-16 (v0.7 + engine-c v2 stap 1). 🟢 = in deze repo aantoonbaar getest, 🔵 = alleen gelezen/ontworpen, ⬜ = niet gedaan. Niets hieronder is op echte hardware bewezen.

Taken die een andere AI (Copilot) nu zelfstandig kan oppakken, met acceptatiecriteria: `COPILOT_TAKEN.md` (T1 libm, T2 transport in C, T3 patchtabellen, T4 reviews, T5 SDK-notities, T6 Moog-bronnen).

## Fase A — Webspeler af (iPhone iOS, Android/Chrome, computer)
| # | Taak | Stand | Wie | Klaar als… |
|---|---|---|---|---|
| A1 | FM-1-layout, 27 pianotoetsen, 13 patches, ARP, patroonsequencer (16×16), Moog 960-modus, scherm met modulair diagram | 🟢 (headless Chromium, tests/ui_smoke.py) | klaar | — |
| A2 | Filterkalibratie D5, band-limited VCO D6, patch-cutoffs herijkt | 🟢 gemeten (docs/SYSTEM55_FIDELITY.md); ⬜ niet beluisterd | klaar / eigenaar luistert | eigenaar keurt klank per patch goed (`feedback/TEST_MATRIX.md`) |
| A3 | Echte iPhone-test: start, toetsen, multitouch, rotatie, stille-modus-schakelaar | ⬜ | eigenaar | tests 1–11 in TEST_MATRIX ingevuld |
| A4 | FM-1 via Chrome (Android/computer): USB-C én Bluetooth-MIDI, MIDI-monitor, encodervolgorde en abs/rel vastleggen | ⬜ | eigenaar | monitor-log in `feedback/results/`; `web/fm1link.js` aangepast |
| A5 | System 55-gaten: 921-bank (sync, PWM, lin/exp FM), echte 911-contour, 904B/914/911A, 960 externe clock + 961, meerdere EG/VCA | ⬜ (zie docs/SYSTEM55_GAP.md) | Claude/andere AI | per module: meting in tests/fidelity.js + patchtest |
| A6 | LED/scherm-terugkoppeling naar de FM-1 (SysEx 0x11/0x12) | ⬜ formaat onbekend | wie het formaat uit RemoteFM1/SDK kan lezen | formaat gedocumenteerd + test met monitor |

## Fase B — Draagbare C-engine (engine-c/)
Doel: dezelfde klank in C als in JS, met paritytests, zodat de firmware niet "iets anders" wordt.
| # | Taak | Stand |
|---|---|---|
| B1 | v0.3.1 + fixes (C++17-header, filterverzadiging, voice-steal) | 🟢 engine-c/ (patch uit review/m55_dsp_fixes.patch toegepast) |
| B2 | D5 filterkalibratie + D6 BLEP/BLAMP in C, `calibrated`-vlag, parity met JS (<5e-3; gemeten 3,3e-4) | 🟢 |
| B3 | JS-only extra's naar C: glide, mix[3], noiseMix, EXT1/EXT2, LFO-vorm/-pitch/-amp, pitch bend | 🟢 `engine-c/` + `tests/parity_v3.js` (scenario 3–5, max diff 2,4e-4 / 6,8e-4 / 6,5e-3 op één blok-LFO-rand-sample); ABI veranderd (m55_patch_t groter, `mix[]` moet gezet worden). ⬜ getimede events: blijven een host/worklet-zaak (in de firmware komt de MIDI-tijd uit de SoC-callback) |
| B4 | libm vervangen (`tanhf`, `expf`, `powf`, `tanf`, `sinf`, `fmodf`) door benaderingen à la `third_party/synth/dsp_math.h` van de SDK; fout meten t.o.v. libm | ⬜ |
| B5 | Transport in C: ARP, patroonsequencer 16×16, Moog 960 (de logica uit web/transport.js, met dezelfde testscenario's) | ⬜ |
| B6 | Patchdata uit patches/*.json → gegenereerde C-tabellen (één bron, geen handwerk); screen-model (modules/kabels) uit dezelfde data | ⬜ |
| B7 | Realtime-audit: geen malloc/locks in audio, worst-case CPU voor 8 stemmen op 44,1 kHz/128-blok | ⬜ (host: 14,6 % van één kern, niet vergelijkbaar met de SoC) |

## Fase C — FM-1 SDK en emulator (nodig: Windows voor de echte build)
| # | Taak | Stand |
|---|---|---|
| C1 | SDK (`m-vave/fm1_open`) en emulator (`joakimeriksson/fm1-emu`) gelezen | 🔵 docs/FIRMWARE_FEASIBILITY.md |
| C2 | Emulator bouwen en een bestaande community-firmware draaien (Rust-toolchain; netwerk nodig) | ⬜ |
| C3 | M55-app-skeleton op de SDK: audio-callback (44,1 kHz, 128 frames), toetsen/encoders/knoppen, scherm 240×240 | ⬜ |
| C4 | Draw-code van `web/lcd.js` naar C (zelfde datamodel) | ⬜ |
| C5 | M55 in emulator met `--bench`: geen onderlopende blokken | ⬜ |

## Fase D — Echte FM-1 (alleen met toestemming van de eigenaar)
D1 herstelprocedure van M-VAVE getest op de eigen FM-1 · D2 stock-firmware-back-up/herstelpakket bij de hand · D3 pas dan eerste flash van een minimale M55-build · D4 audio + toetsen + encoders + MIDI (USB-C, BLE) bewezen · D5 pas daarna geheugenslots/opslag.
**Gate:** geen flash vóór D1 en D2 zijn gelukt.

## Fase E — Installatie vanaf iPhone / GarageBand (onderzoek)
`.rfm1`, `.fwsc`-pakketvorm vanaf iPhone, AUv3 en MMC voor REC → GarageBand zijn **niet geverifieerd**. Eerst bronnen vinden (RemoteFM1, SDK-documenten, Apple), dan pas ontwerpen. Zie `docs/FIRMWARE_ROADMAP.md`.

## Harde eisen (blijven gelden)
27 toetsen = pianotoetsen, nooit menu's · horizontale FM-1-layout · 240×240 · geen SD-kaart · patchdata, verbindingen en scherm uit één databron · geen versiering: elke getekende kabel is een echte engineverbinding · geen hardwarebewering zonder test op de FM-1 · onderscheid 🟢 uitgevoerd / 🔵 gelezen.

## Toevoeging 2026-12-17: RemoteFM1-route
Zie `docs/REMOTEFM1_REUSE.md`. Nieuwe taken: **R1** `fm1core.h` (FM1VST) lezen en ABI-adapter-ontwerp voor `engine-c` schrijven; **R2** `engine-c` naar WASM (na libm-vervanging T1) als `.rfm1`-proefbouw; **R3** `RemoteFM1Metadata.json` voor M55; **R4** optioneel host-protocol (SESSION/LEDS/TILES) in `web/`. Acceptatie: R2 start in de RemoteFM1-webhost en speelt een patch (🟢 alleen na echte run). Licentiebeslissing van de eigenaar blijft voorwaarde voor het kopiëren van GPL-delen.
