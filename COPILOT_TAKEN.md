# Taken voor GitHub Copilot (en andere codeer-AI's) — M55 Pocket
Datum 2026-12-16. Geschreven door Claude terwijl zijn gebruikslimiet loopt. Eigenaar: `d5vnphr62h-lang`. Taal van documentatie en commit-berichten: **Nederlands**.
Claude kan Copilot niet rechtstreeks aansturen. Dit bestand en `.github/copilot-instructions.md` zijn het kanaal: de eigenaar wijst Copilot hierheen (chat, issue of PR). Claude leest het resultaat pas als het in de repository staat en de eigenaar hem weer opent.

## 1. Wat dit project is (30 seconden)
Moog System 55-geïnspireerde synth. Eén webspeler die eruitziet als een **M-VAVE FM-1** (liggend, 27 pianotoetsen F3–G5 = MIDI 53–79, scherm 240×240, 8 draaiknoppen), 13 patches, arpeggiator, patroonsequencer (16 patronen × 16 stappen), Moog 960-modus. Doel: dezelfde klank als firmware voor de echte FM-1. Niets is op echte hardware of iPhone getest.

Kaart van de repository:
| Map | Wat | Status |
|---|---|---|
| `web/` | webspeler (JS): `m55-worklet.js` = JS-engine, `model.js`, `lcd.js`, `ui.js`, `transport.js`, `fm1link.js` | 🟢 headless getest |
| `patches/*.json` | 13 patches = **enige databron** voor engine én scherm | 🟢 gevalideerd |
| `dsp-c/` | C-referentie v0.3.1, **niet wijzigen** | referentie |
| `engine-c/` | C-engine v2 (fixes + D5 + D6 + JS-extra's), parity met JS | 🟢 |
| `tests/` | `sh tests/run_all.sh` draait alles | 🟢 |
| `docs/`, `feedback/`, `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`, `HANDOVER.md` | achtergrond en afspraken | lees eerst |

## 2. Spelregels (kort; volledig in `FEEDBACK_AAN_ALLE_AIS.md`)
1. Eén databron: `patches/*.json` → `web/model.js`. Geen tweede set instellingen voor de tekening; geen decoratieve kabels.
2. De 27 toetsen blijven pianotoetsen, nooit menu's. Horizontale FM-1-layout blijft.
3. Markeer bewijs: 🟢 = jij hebt het gedraaid (plak de uitvoer in de PR), 🔵 = alleen gelezen, ⬜ = niet gedaan. Schrijf geen "PASS" voor iets dat je niet draaide.
4. Geen verzonnen bronnen of API's. Geen aannames over de FM-1 SDK zonder bestand + regelnummer.
5. Raak `dsp-c/` niet aan. Elke afwijking tussen JS en C krijgt een naam, vlag en parityscenario.
6. **Nooit** firmware flashen of flashinstructies als bewezen presenteren. Geen hardwarebewering zonder test op een echte FM-1.
7. Verwijder geen tests, patches of UI-functies om iets groen te krijgen.

## 3. Hoe je werkt
- Branch per taak: `copilot/<taak-id>`; één PR per taak; beschrijving = wat, welke commando's je draaide (met uitvoer), wat niet getest is.
- Commando's: `sh tests/run_all.sh` (nodig: `gcc`, `g++`, `node`; `python3` + `playwright` is optioneel, stap 10 slaat zichzelf over zonder). Alleen C: `sh engine-c/build_and_test.sh`, `sh engine-c/run_sanitizers.sh`. Parity: zie `tests/run_all.sh` stappen 11–12.
- Een taak is klaar als de **acceptatiecriteria** hieronder gehaald zijn én `sh tests/run_all.sh` exit 0 geeft.

## 4. Taken (veilig zonder hardware; volgorde = prioriteit)

### T1 — libm vervangen in `engine-c/` (ROADMAP B4)
**Waarom:** de FM-1 SDK levert eigen benaderingen (`third_party/synth/dsp_math.h`: `dsp_exp2`, `dsp_exp`, `dsp_sin`); libm is op de SoC niet gegarandeerd.
**Doe:** maak `engine-c/m55_math.h` met `m55_tanhf`, `m55_exp2f`, `m55_expf`, `m55_sinf` (en `m55_tanf` alleen voor het oude pad `calibrated=false`, of laat dat pad op libm). Vervang `powf(x,4)` in `blep4` door vermenigvuldigen, `fmodf` in `wrap_phase` door een floor-variant. Geen `malloc`, geen globale tabellen die tijdens runtime worden gevuld (tabellen als `static const`).
**Acceptatie:**
- nieuw `tests/c_math_error.c`: maximale absolute fout van elke functie t.o.v. libm over het gebruikte domein, in de PR vermeld (richtwaarde ≤ 1e-4 voor `tanhf` op [-4,4], `exp2f` op [-8,8], `sinf` op [0,2π]);
- `tests/run_all.sh` stappen 11–12 blijven groen (tolerantie JS↔C 5e-3 niet verruimen);
- ASan/UBSan/TSan schoon; `calibrated=false` geeft binair dezelfde klank als vóór de wijziging binnen de parity-tolerantie;
- `tests/c_perf.c`: vermeld de CPU-% vóór en na.

### T2 — Transport in C (ROADMAP B5)
**Doe:** port `web/transport.js` naar `engine-c/m55_transport.{h,c}`: ARP (UP DOWN INCL EXCL RAND ORDER REPEAT, octaven, latch, gate, swing), patroonsequencer (16 patronen × 16 stappen, accent, swing-paren), Moog 960-modus (3×8 stages, bereiken 2/4/8 V, NORMAL/SKIP/STOP, keten tot 24, rij 3 = staptijd, rij 2/3 → `M55_EVT_EXT`). API: `m55_transport_process(t, frames, out_events, max_events)` die events met **frameoffset** teruggeeft; geen `malloc`; deterministische RNG.
**Acceptatie:** een C-test die dezelfde scenario's draait als `tests/transport.test.js` (9 tests) en dezelfde getallen haalt — o.a. rasternauwkeurigheid 125 ms bij 120 BPM 1/16 (= 6000 frames @48 kHz, exact), swing, gate, stop/herstart, SKIP/STOP in 960, 24-chain, row-3-tijd. Nieuwe test in `run_all.sh`.

### T3 — Patchdata als C-tabellen (ROADMAP B6)
**Doe:** `tools/gen_c_patches.js` leest `patches/*.json` via `web/model.js` (`toEngine`) en schrijft `engine-c/m55_patches.{h,c}` (`static const`, geen handwerk). Output moet deterministisch zijn (twee keer draaien = identiek bestand).
**Acceptatie:** C-test rendert voor **alle 13 patches** een noot en vergelijkt met de JS-engine (zelfde `cal=true`, tolerantie als in `tests/parity_v3.js`); een stap in `run_all.sh`; `docs/PATCH_LIBRARY.md` verwijst ernaar.

### T4 — Reviews (alleen lezen en rapporteren; schrijf in `feedback/results/AAAA-MM-DD_copilot_<onderwerp>.md`, sjabloon `feedback/TEMPLATE.md`)
- **T4a** `engine-c/` realtime-audit: malloc/locks/onbegrensde lussen in het audiopad, UB, float-valkuilen (denormals, NaN), SPSC-atomics op een niet-x86-doel. Elke bevinding met regelnummer en voorgestelde diff.
- **T4b** `web/audio.js`, `web/ui.js`: iOS-Safari-risico's (AudioContext na gebaar, `touchend` vs `click`, multitouch, schermrotatie, PWA-manifest). Alleen lezen; markeer als 🔵.
- **T4c** Consistentie: staat in `docs/` of README iets dat de code of de tests tegenspreken? Lijst met regels.

### T5 — SDK-notities uit de officiële bronnen (🔵, geen bouw)
Lees `https://github.com/m-vave/fm1_open` en `https://github.com/joakimeriksson/fm1-emu` en schrijf `docs/SDK_NOTES.md`: voor elk onderwerp (audio-callback, toets/encoder/knop-invoer, scherm 240×240, opslag, MIDI USB/BLE/DIN, SysEx-limieten, build-keten, licentie) **bestandspad + regelnummer + citaat van 1–2 regels**; wat niet gevonden wordt expliciet "niet gevonden". Geen conclusies over hardware.

### T6 — Moog-feiten met bronnen
Schrijf `docs/MOOG_FACTS.md`: per bewering (aantal 911/902/904 in een System 55, 960/961/962-specificatie, 921-functies, 914-banden) **URL + citaat + datum van raadpleging**. Alleen wat je daadwerkelijk hebt geopend. Onbevestigd = "niet bevestigd".

## 5. Niet doen
Geen wijzigingen aan `dsp-c/`; geen patchdata wijzigen zonder `status` (HISTORICAL/RECONSTRUCTION/INSPIRED) en bron; geen toetsen als menu; geen firmware-binaries van andere projecten kopiëren; geen `.fwsc`/flash-scripts; geen hardwarebewering; geen licentiebestand toevoegen of wijzigen (beslissing van de eigenaar; de FM-1 SDK is GPLv3 met uitzondering, zie `docs/FIRMWARE_FEASIBILITY.md`).

## 6. Vragen aan de eigenaar (blokkeren niets hierboven)
1) Welke licentie voor deze repository? 2) Mag de repository publiek blijven? 3) Is er een Android-toestel/Chrome voor de FM-1 MIDI-test (A4)? 4) Windows-pc beschikbaar voor de SDK-build (fase C)?
