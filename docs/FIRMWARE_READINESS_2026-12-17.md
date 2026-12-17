# Firmware readiness en licentiecontrole (Claude, 2026-12-17)

Branch `claude/firmware-readiness-licence-2026-12-17`, niet op `main`. Status-labels: 🔵 = in broncode gelezen, 🟢 = echt uitgevoerd. Hardware: niets getest. **Geen build van fm1-base uitgevoerd**: een geautomatiseerde veiligheidscontrole blokkeerde mijn commando (`tools/build.py template --host`, in een kopie in /tmp). Ik heb het niet op een andere manier geprobeerd. Wil je het alsnog, vraag het dan opnieuw met die naam en doelmap.

## 1. Gepinde bron (🔵)
- `charlesvestal/fm1-base` HEAD `fd959f2795cdd5a65d9ea2f7b1838d7a1acc3810` (PR #130 "upkr-boot"), submodule `bsp` = `hugelton/felucca-bsp` (SHA nog te pinnen: submodule niet uitgecheckt in mijn ondiepe kloon).
- RemoteFM1 `Quixotic7/RemoteFM1` HEAD `3c11686` (2026-12-12).

## 2. Firmwarecontract van fm1-base (🔵, `template/app.h`, `template/app.c`)
Een app levert: `app_init`, `app_render(int32_t *lr, uint32_t n, uint32_t master_q12)` (audio-interrupt, n stereoframes, 24-bit), `app_panic`, `app_ui_init`, `app_frame` (UI, ca. 60 Hz), `app_input_only`, `app_say`. Config via `fm1.toml`. **`APP_BLOCK` is 256 frames (5,8 ms bij 44,1 kHz)** in fm1-base (`include/fm1b_config.h`, `template/app.h`); de M-VAVE SDK noemt 128. `engine-c` rendert een willekeurig aantal frames, dus beide kunnen. Hostsimulator en browseremulator zijn bedoeld voor tests: `tools/build.py template --host`, daarna `template/build/host/template_host template/tests/basic.txt ...` (🔵 uit `template/README.md`, niet uitgevoerd).
Open vragen voor een M55-app: de 24-bit-uitvoer (`int32_t`) versus onze `float`-engine (conversie nodig, schaal te kiezen); geheugenbudget (RemoteFM1 houdt in de Wi-Fi-variant slechts ca. 27 KB pool over; zonder Wi-Fi meer); tweede kern `cpu2` is optioneel.

## 3. Licentiebevindingen (🔵, `fm1-base/LICENSING.md`, `RemoteFM1/LICENSING.md`)
1. **fm1-base is MPL-2.0 per bestand; "je eigen bestanden, zoals een app op fm1-base, mogen elke licentie hebben".** Een M55-app mag dus MPL-2.0 zijn.
2. **Een GPL-firmware kan JieLi's binaire Bluetooth/Wi-Fi-bibliotheken niet zomaar linken** (extra toestemming nodig van alle copyrighthouders). Een MPL-firmware kan dat wel. Dit weegt zwaar voor MPL-2.0 en tegen mijn eerdere advies "GPL-3.0-only voor alles". Ik trek dat advies in voor de firmware: **MPL-2.0 voor M55-eigen code** is hier de betere keuze en komt overeen met `docs/LICENSING_POLICY.md` in PR #18.
3. Ableton Link in fm1-base is GPL-3.0-only en dwingt de hele firmware naar GPL; `tools/build.py` weigert `link = true` zonder GPL in `fm1.toml`. Niet inschakelen.
4. Eigen BLE/Wi-Fi-stack van fm1-base: `GPL-3.0-only OR MPL-2.0` plus Apache-2.0/BSD-2; dan geen JieLi-binaries.
5. RemoteFM1: alleen de in hun `LICENSING.md` genoemde bestanden zijn MPL-2.0 (firmware-app, `proto/rfm1.h`, host-kern, vier web-modules); de rest is GPL-3.0-only. Oudere commits van die MPL-bestanden blijven GPL-3.0-only: pin op een commit vanaf 2026-10-30.
6. **PR #18 gecontroleerd: de inhoud klopt** met deze bronnen. `reference/original_fm1_player.html` is byte-identiek aan `reference/original/fm1-system55-webplayer.original.html` (🟢 `cmp`), dus verwijderen is veilig.

## 4. Wie kent wat toe (voorstel, eigenaar beslist)
| Onderdeel | Licentie | Opmerking |
|---|---|---|
| `engine-c/`, `web/*.js`, `tools/`, `tests/`, toekomstige `firmware/` | MPL-2.0 (SPDX-kop per bestand) | Eigen werk van de eigenaar en de AI-assistenten. |
| `dsp-c/` | MPL-2.0 | Bevroren; kop alleen toevoegen met jouw akkoord. |
| `web/index.html`, `web/style.css` | **geblokkeerd** | Letterlijk afgeleid van het aangeleverde origineel zonder licentiekop. Vereist eigenaarsverklaring (zie hieronder) of vervanging. |
| `patches/*.json` | MPL-2.0 voor de structuur en eigen waarden; herkomstlabels blijven | Geen Moog-merk-, handleiding- of opnamemateriaal erin. |
| `docs/` | CC-BY-4.0 of MPL-2.0 (keuze eigenaar) | Eenvoudigst: ook MPL-2.0. |
| fm1-base, felucca-bsp | MPL-2.0 (upstream, niet kopiëren maar pinnen) | Submodule, `THIRD_PARTY_COMPONENTS.md`. |
| M-VAVE `fm1_open` | GPLv3 + linking exception; engine-binary eigen voorwaarden | Alleen referentie. |

**Eigenaarsverklaring voor het originele UI-bestand** (kopieer, vul in, commit als `reference/PROVENANCE_DECLARATION.md`): "Ik, <naam>, verklaar dat <ik de auteur ben / de auteur <naam> mij toestemming gaf / het bestand door <tool> voor mij werd gegenereerd onder voorwaarden die herlicentiëren onder MPL-2.0 toestaan>, en dat `reference/original/fm1-system55-webplayer.original.html` en de daarvan afgeleide delen van `web/index.html` en `web/style.css` onder MPL-2.0 gedistribueerd mogen worden. Datum, handtekening/gebruikersnaam." Zonder zo'n verklaring: UI-bestanden opnieuw schrijven (de layout-eisen zijn feiten; de code niet kopiëren).
**Root-`LICENSE` en kopteksten voeg ik niet toe tot de eigenaar de verklaring heeft afgegeven of akkoord is met een uitzondering voor die twee bestanden**, conform de werkbrief (PR #30) en PR #18.

## 5. Controle van PR #19 en de werkbrief (🔵/🟢)
- AUD-05 (C++17-header) en AUD-06 (4 verzadigende filtercombinaties) zijn in `engine-c/` opgelost en getest (🟢 `tests/run_all.sh`: C++17-compilatie, 0 verzadigde combinaties). Ze gelden nog voor het bevroren `dsp-c/`. De handoff vermeldt ze als FAIL zonder dat onderscheid.
- De claim "8 encoders (MASTER + 7), 12 functietoetsen + OCT±, 27 toetsen" klopt met RemoteFM1 (7 matrixencoders, 14 knoppen, 27 toetsen).
- Werkbrief PR #30: prioriteit A (modulegraph-slice in de webplayer) heb ik **niet** gedaan. Prioriteit C (firmware readiness) is hier ten dele gedaan: pin, contract, licentie; de build zelf is niet uitgevoerd (zie boven).

## 6. Aanbevolen volgende stappen
1. Eigenaar: verklaring of vervanging voor het originele UI-bestand; akkoord met MPL-2.0.
2. Daarna: root `LICENSE` (MPL-2.0-tekst uit `fm1-base/LICENSES`), SPDX-koppen, `reference/THIRD_PARTY_COMPONENTS.md`.
3. Firmware-skelet `firmware/` met `fm1.toml` en een app die `engine-c` via `app_render` aanroept (float naar 24-bit), getest in de hostsimulator van fm1-base. Eerst de build uitvoeren (zie bovenaan).
4. Delegeren: de 911/984/902-prototypes (PR #26-#28) en de modulegraph (#16) laten integreren door Gemini/Copilot volgens de werkbrief.
