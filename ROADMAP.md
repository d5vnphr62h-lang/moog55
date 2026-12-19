# Roadmap M55 Pocket — van webspeler naar FM-1-firmware
Stand 2026-12-19 (engine-c v2; PR #45 gemerged; native module- en webplayer-uitbreidingen lopen in gestapelde draft-PR's). 🟢 = in deze repo aantoonbaar getest, 🔵 = alleen gelezen/ontworpen, ⬜ = niet gedaan. Niets hieronder is op echte hardware bewezen.

## Fase A — Webspeler
- 🟢 FM-1-layout, 27 pianotoetsen, 13 patches, ARP, Pattern Seq (16×16), Moog 960-modus; headless Chromium-tests.
- 🟢 C-engine v2: D5-filterkalibratie, D6 BLEP/BLAMP, glide, mix, noiseMix, LFO-vorm/PMD/AMD, EXT1/EXT2 en bend met JS/C-parity.
- 🟢 PR #45 gemerged: MIDI-route ownership, disconnect/reconnect cleanup, FM-1-only MIDI OUT/CC123-beveiliging en event-routingcontract.
- ⬜ Echte iPhone/iPad-, Android- en FM-1-hardwaretests; klankbeoordeling door eigenaar.

## Fase B — C-engine / module-integratie
| # | Taak | Stand | Acceptatie |
|---|---|---|---|
| B1 | C++17-header, filterstabiliteit, voice-steal fixes | 🟢 | regressie + C++17 |
| B2 | D5/D6 filter/oscillator parity | 🟢 | paritytests |
| B3 | JS-extra's naar C: glide, mix, noiseMix, EXT, LFO, bend | 🟢 | parity_v3 |
| B4 | libm-vervanging voor FM-1-target | ⬜ | foutmeting tegen libm + target build |
| B5 | 911 contour in productie-renderroute; onafhankelijke EG-A/EG-B | 🟡 C- en JS-productieroute geïntegreerd; hosttests aanwezig; sample-voor-sample C/JS-pariteit nog open (PR #81/#102) | C/JS parity trace, note/gate/retrigger tests, backward compatibility |
| B6 | 904A expliciete module-interface; 904B HPF en 914 filterbank | 🟡 904A-module geëxtraheerd en getest (PR #91); 904B/914 ontbreken | moduletests + hoorbare patchtests |
| B7 | 921A/921B-bankfuncties: sync, PWM-chain, lin/exp FM | 🟡 921-kernel geëxtraheerd (PR #92); PWM en lineaire FM geïmplementeerd (PR #93); VCO1→VCO2→VCO3 hard-sync geïmplementeerd met C/JS-tracepariteit (PR #103); PWM-chain en exponentiële FM ontbreken | afzonderlijke oscillator-/patchtests, C/JS-pariteit en target timing |
| B8 | C-transport: ARP, Pattern Seq en 960 | ⬜ | deterministische parity met web/transport.js |
| B9 | Eén patchbron → C-tabellen + LCD-model | ⬜ | gegenereerde tabellen en graph-parity |
| B10 | Realtime CPU/RAM audit, 44,1 kHz/128 frames | ⬜ | worst-case target/emulator benchmark |

**Actuele branchstatus (2026-12-19):** PR #91 (904A), #92 (921-kernel), #93 (webplayer/PWM/lineaire FM), #102 (dual 911 JS-pariteit) en #103 (921B hard-sync) zijn gestapelde draft-PR's. Ze zijn niet samengevoegd. Host-CI en target-packagevalidatie moeten per relevante PR groen blijven; geen van deze resultaten bewijst fysieke FM-1 werking.

## Fase C — Sequencer/arp voor eigen FM-1-firmware
| # | Taak | Stand |
|---|---|---|
| C1 | Port bestaande 16×16 Pattern Seq, 960 en arp naar C | ⬜ |
| C2 | Versieerbaar 64-step patroonformaat; legacy 16-step compatibel | 🔵 ontwerpvoorstel |
| C3 | Step attributes: velocity/accent, gate, rest, tie | 🔵 ontwerpvoorstel |
| C4 | Multi-track stapsgewijs 2 → 4 → maximaal 8 tracks | 🔵 ontwerpvoorstel; CPU/voice budget eerst meten |
| C5 | Live record, overdub, quantize, pattern chaining/song mode | 🔵 ontwerpvoorstel |
| C6 | Arp-to-sequence capture, chord memory, scale quantizer, probability/ratchet | 🔵 ontwerpvoorstel; na timingbudgettest |

**Belangrijk platformonderscheid:** de acht tracks van M-VAVE open firmware V14 en de 8-part/64-step arrangementfuncties uit stock firmware 016 zijn referenties voor apparaatmogelijkheden, niet een bewijs dat onze eigen M55-DSP dezelfde resources heeft. Zie `docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md`.

## Fase D — FM-1 SDK / emulator
- 🔵 SDK `m-vave/fm1_open` en emulator gelezen; geen eigen targetbuild.
- ⬜ WASM-build van onze C-engine; emulatorbenchmark; FM-1 UI/scherm in C.
- ⬜ Windows x64 + JieLi PI32v2 toolchainbuild.

## Fase E — echte FM-1 (alleen met expliciete toestemming)
1. Herstelprocedure en volledige stock-back-up bewijzen.
2. Flashpakket en rollback voorbereiden.
3. Minimale M55-firmware bouwen en in emulator testen.
4. Pas na toestemming de fysieke FM-1 testen.
5. Geen firmware flashen vóór herstelroute en back-up aantoonbaar klaar zijn.

## Fase F — GarageBand/AUv3 (parallel onderzoeksspoor)
- Onafhankelijk onderzoek naar AUv3-hostbeperkingen, GarageBand, iOS MIDI, USB-C/BLE, licenties en distributie.
- Gedeelde DSP-core met aparte native AUv3-adapter als voorkeursarchitectuur.
- Dit spoor mag de FM-1-firmwaresequencer niet vertragen of afhankelijk maken.

## Harde projectregels
27 toetsen blijven pianotoetsen (F3–G5); scherm 240×240 en landscape; geen SD; interne opslag; patchdata, DSP-graph en LCD uit één bron; iedere getekende kabel moet een echte engineverbinding zijn; geen firmware flash zonder expliciete toestemming; geen licentie- of copyrightwijziging zonder toestemming; geen hardwareclaims zonder echte target/hardwaretest; behoud bestaande 13 patches inclusief Pop Corn en Lucky Man.
