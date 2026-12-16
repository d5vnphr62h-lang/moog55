# System 55-modellering: wat is gedaan, wat ontbreekt

Bron van de lijst: de audit van een andere AI (`feedback/inbox/2026-12-15_system55-audit_andere-ai.md`, door de eigenaar aangeleverd). **De modulefeiten daarin (aantallen 902/911, 911-contour, 960-specificatie, 914-banden) heb ik niet zelf kunnen nagaan**: hun bronnen zijn de Moog Foundation-brochure van 1974 en een modulebeschrijving (links in hun rapport); die URL's stonden in een bijlage en zijn niet door mij opgehaald. Wat ik wel zelf controleerde staat met 🟢.

## Verwerkt in v0.6
| Punt uit de audit | Actie |
|---|---|
| Huidige sequencer is niet de 960 | 🟢 Hernoemd naar **PATTERN SEQ (FM1\*)**. Nieuwe, aparte **Moog 960-modus** (module `S960`, typenummer 960): 3 rijen × 8 stages, bereik 2/4/8 V per rij, stage NORMAL/SKIP/STOP, rij 1 = toonhoogte (1 V/oct, gekwantiseerd op halve tonen), rij 2 en 3 = externe CV (kabels `S960.CV2`/`S960.CV3`), rij 3 optioneel als stap-tijd, 962-achtige keten tot 24 stages, trigger per stage, interne klok 0,1–20 Hz. Tests: `tests/transport.test.js` (SKIP/STOP/ketting/timing). Patches Karn Evil 9 en Tangerine/Schulze gebruiken 960-modus. |
| LFO is geen eigen 55-module | 🟢 label `921LF`; vermeld in `FM1_VS_M55_MAPPING.md`. |
| 911 is geen gewone ADSR | 🟢 label `911*` (= gemodelleerd als ADSR). De echte 911-contour is niet gebouwd. |
| ARP, swing, drive/delay/reverb, 8 stemmen zijn digitale extra's | 🟢 In docs als zodanig benoemd (sterretje `*` bij ARP/FX). 8 stemmen = softwarematige voicepool. |
| Sequencer-feedback: 16 patronen | Blijft als FM-1-uitbreiding (`FM1 PAT`), op verzoek van de eigenaar. |
| Hun testrun: C++17-header faalt, filter-saturatie | 🟢 Bevestigd, zelfde fouten die in `review/FINDINGS.md` staan (H1, H2). Patch klaar, nog niet toegepast. |
| Hun opmerking dat de C-voice-steal-fix 'al in de versie zit' | 🟢 **Onjuist**: `dsp-c/` is ongewijzigd; `tests/c_voice_steal.c` toont nog steeds dat held noot 50 wordt gestolen (voice 0 = noot 90, voice 7 = releasende noot 57). De fix zit alleen in de JS-engine (D2) en in `review/m55_dsp_fixes.patch`. |
| Uitvoerbaarheid `run_all.sh` | 🟢 `chmod +x` gezet (zip behoudt rechten). |

## Nieuw in v0.7
`engine-c/` en de JS-engine bevatten de D5-filter- en D6-band-limiting-iteraties. Dit is een digitale reconstructie; het is geen bevestiging van een exacte historische schakeling of gedrag op FM-1-hardware.

## Vertical slice: host-test
- 🟢 De JS- en C-tests oefenen één actieve VCO, één ADSR-model, één filter en één VCA.
- 🟢 FM-1-keydecoder en beide engines testen Note On/Off voor MIDI 53–79 (F3–G5).
- 🟢 `EG.OUT → VCF.CV` verandert het geluid aantoonbaar; het verwijderen van de kabel verwijdert ook de engine- en LCD-verbinding en herstelt de uitgang van de kabelvrije patch.
- 🟢 `tests/parity_v3.js` vergelijkt deze concrete C/JS-route (scenario 6, 12.000 samples, max. absoluut verschil `3.96e-4`); dit is host-parity, geen hardwaretest.
- 🟢 De decoder-unit-test bestrijkt het projectprotocol voor MIDI 53–79; fysieke FM-1-invoer is niet getest.
- 🔵 Het envelope-blok blijft `911*` (ADSR-benadering), de filter een digitale 4-pole ladderbenadering en de oscillator een enkele `921B`-achtige stem. Dit bewijst geen historische modulefideliteit.

## Nog niet gedaan (volgorde van de audit)
- **P1-rest:** externe clock / handmatige shift / 961 trigger-conversie; twee parallelle CV-uitgangen per rij; row-3-timing met echte CV-clock; per-stage trigger-ingang.
- **P2 modulelaag:** 921/921A/921B-complement (7 oscillatoren, sync, lineaire/exponentiële FM, PWM), meerdere 911's en 902's, 904B, 914, 911A, 992/993/994/995, 1 V/oct-cutoffschaal van de 904A, echte 911-contour (initial rise/decay/sustain/final decay).
- **P3 embedded:** vervang `libm`-afhankelijkheden, port ARP/patroon/960-transport naar C, genereer C-patches uit dezelfde JSON-bron en meet pas daarna op de echte FM-1-SoC. JS-extra's zijn al in `engine-c/` geport (B3); zie `ROADMAP.md`.

## Beperkingen van de 960-modus zoals gebouwd
Rij 1 stuurt alle drie de VCO's tegelijk via noteOn (de engine heeft één toonhoogte per stem); rij 2/3 komen binnen als `EXT1/EXT2` (alleen via patch-kabels te gebruiken, momenteel naar VCF/VCO/VCA/LFO-rate); CHAIN-modus wisselt alleen de rij voor de pitch, CV2/CV3 blijven op hun eigen rij; geen swing (de 960 heeft die niet).
