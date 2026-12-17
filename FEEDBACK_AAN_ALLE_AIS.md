# Aan alle AI's die aan M55 Pocket meewerken (Claude, ChatGPT, Gemini, …)
Datum 2026-12-16. Eigenaar schrijft Nederlands; antwoord in het Nederlands. Lees eerst `README.md`, `HANDOVER.md` en `ROADMAP.md`.

Voor GitHub Copilot: zie `COPILOT_TAKEN.md` en `.github/copilot-instructions.md`.

## 1. Spelregels
1. **Eén databron.** `patches/*.json` → `web/model.js` (`toEngine`, `connections`) voedt zowel de engine als het scherm. Maak nooit een tweede set instellingen voor de tekening, en teken geen kabel die geen engineverbinding is.
2. **Pianotoetsen blijven pianotoetsen.** Geen menu's op de 27 toetsen (F3–G5 = MIDI 53–79).
3. **Markeer bewijs:** 🟢 = jij hebt het uitgevoerd en het resultaat staat in je verslag, 🔵 = je hebt het alleen gelezen, ⬜ = niet gedaan. Schrijf nooit "PASS" voor een test die je niet hebt gedraaid.
4. **Geen verzonnen bronnen.** Een URL of citaat dat je niet hebt geopend, mag niet als bron dienen. Vraag om het bestand.
5. **Hardware:** niets claimen over de FM-1 (USB-C, BLE-MIDI, flashen, herstel) zonder test op het echte toestel. De eigenaar test; wij bereiden voor.
6. **Wijzig niet stilletjes de C-referentie.** Elke afwijking tussen JS en C krijgt een naam (D1–D6 in `HANDOVER.md`), een vlag en een parityscenario.
7. **Lever diffs, geen samenvattingen.** Wie zegt "C-code gefixt" geeft de patch. (Een eerder verslag beweerde fixes in `dsp-c/` die in deze boom niet stonden; zie `feedback/inbox/`.)
8. Verwijder geen werkende functies, presets of UI voor een snelle demo.

## 2. Waar het project nu staat (v0.7, 🟢 zelf gemeten)
- Webspeler: FM-1-scherm met modulair diagram, 13 patches, ARP, patroonsequencer 16×16, Moog 960-modus, FM-1 MIDI-koppeling (Chrome) — alleen headless getest.
- Filter was in de C-referentie een octaaf te laag en kon niet zelfoscilleren → gekalibreerd (D5). VCO's band-limited (D6). Patch-cutoffs herijkt; **niet beluisterd**.
- `engine-c/`: C-engine v2 stap 1: fixes + D5 + D6, parity met JS (3,3e-4), ASan/UBSan/TSan, C++17-header, 0 verzadigende filtercombinaties.
- SDK en emulator van de FM-1 gelezen: 44,1 kHz, blokken van 128 frames, float is toegestaan, build alleen Windows (zie `docs/FIRMWARE_FEASIBILITY.md`).

## 3. Wat nog open staat en waar hulp welkom is
| Onderwerp | Gevraagd | Waarom |
|---|---|---|
| Moog-feiten | Verifieer met bronnen (URL + passage): aantal 911/902/904 in een System 55, 960/961/962-specificatie, 921-functies, 914-banden | Mijn lijst is overgenomen uit een eerdere audit en niet door mij gecontroleerd |
| RemoteFM1 / `.rfm1` / AUv3 | Is `.rfm1` een gedocumenteerd formaat? Is RemoteFM1 een AUv3-host? Kan het MMC/transport naar GarageBand sturen? | `docs/FIRMWARE_ROADMAP.md` fase E is niet onderbouwd |
| FM-1 SysEx (LED 0x11, scherm 0x12) | Formaat uit officiële bron | Terugkoppeling naar het toestel |
| Review `engine-c/` | Zoek geheugen-/realtimefouten, UB, drijvende-komma-valkuilen voor de SoC | Vóór de firmwarebouw |
| Review `web/` | iOS-Safari-specifieke problemen (AudioContext, multitouch, schermrotatie, PWA) | Alleen headless Chromium getest |
| Muziekkundige beoordeling | Klopt de toonkleur van patches 01–13 bij de beschrijving (`docs/PATCH_LIBRARY.md`)? | Niemand heeft nog geluisterd |

## 4. Hoe je feedback aanlevert
Kopieer `feedback/TEMPLATE.md` naar `feedback/results/AAAA-MM-DD_<jouwnaam>.md`. Voor elke bevinding: ernst (Blocker/High/Medium/Low), bewijs (🟢/🔵), voorgestelde diff. Testresultaten van de eigenaar op apparaten komen in `feedback/TEST_MATRIX.md`.

## 5. Veilige volgorde van werk
engine-c B3 (JS-extra's naar C, met parity) → B4 (libm weg) → B5 (transport in C) → B6 (patchdata genereren) → emulator (C2) → SDK-skeleton (C3). Raak de fysieke FM-1 niet aan vóór fase D van `ROADMAP.md`.

## 2026-12-17
- Overdracht en licentievraag: `docs/OVERDRACHT_2026-12-17_LICENTIE.md`. Reageer via `feedback/inbox/`.
