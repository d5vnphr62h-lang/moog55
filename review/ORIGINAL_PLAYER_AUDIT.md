# Audit van de aangeleverde webspeler (`M-VAVE_FM-1_System_55_Web_Player_Code.txt`)

Kopie ongewijzigd: `reference/original/fm1-system55-webplayer.original.html` (1593 regels). Meetscript: `tests/orig-audit/audit_original.py` (Playwright, headless Chromium).
🟢 = gemeten/uitgevoerd · 🔵 = statisch gelezen.

## Wat goed is (bewaard)
- 🟢 De **indeling** volgt de officiële FM-1-handleiding vrijwel exact: 8 encoders (MASTER, SELECT, PRESETS, ALGORITHM, KNOB1–4), mintgroene knoppen FX SEL ENV LFO EDIT GLO / HOME SAVE ARP SEQ PLAY-STOP REC, OCT−/OCT+, 240×240-canvas, 16 witte + 11 zwarte toetsen. HTML/CSS zijn daarom **verbatim hergebruikt** in `web/index.html` en `web/style.css`.
- 🟢 Geen consolefouten; samplerate 44100; drie noten op maximale resonantie + master: piek 0,54, **geen clipping**.

## Afwijkingen van de FM-1 (🟢 of 🔵 zoals aangegeven)
1. 🔵 **Notennummers kloppen niet met de getekende toetsen.** De witte toetsen krijgen noten 48,50,52,53,… (C-gebaseerd), maar de zwarte toetsen staan getekend in het patroon 3-2-3-2-1 van een toetsenbord dat op **F** begint (zoals de echte FM-1: toets 0 = F3 = noot 53, bereik 53–79). Gevolg: de zwarte toets op 18,75 % ligt tussen E en F, waar geen zwarte toets bestaat, en speelt toch noot 54. Hersteld: witte noten 53…79, zwarte 54,56,58,61,63,66,68,70,73,75,78.
2. 🔵 Zwarte toetsen tonen hun tweede functie altijd en spelen altijd noten; op de FM-1 werken OP1–6/PIT/GLO/MONO/POLY alleen in EDIT. Eigenaar eist nu: **nooit een toets als menu** → toetsen blijven noten, labels blijven als opdruk.
3. 🔵 Label "GLD" i.p.v. "GLO"; "HOME(BT)" mist "(BT)".
4. 🔵 Scherm: geen topbalk (stemnummer/naam), geen onderbalk (modus/pagina), geen batterij; tekent op elke pagina hetzelfde raster, alleen 4 uitlezingen veranderen.
5. 🟢 HUD-knoppen overlappen linksboven en zijn in landscape 15 % dekking.

## Geluid en timing
6. 🟢 **Grafiek-lek:** 120 noten gaven 1680 `connect()`-aanroepen en **0 `disconnect()`** (14 per noot); LFO-gainnodes houden verbindingen naar dode voice-parameters. (Gevolg CPU/geheugengroei = 🔵 inferentie.)
7. 🟢 **Sequencer-timing:** `setInterval` zonder lookahead; stdev 0,81 ms bij rustige hoofdthread, **18,3 ms** (slechtste 31 ms) bij gesimuleerde belasting van 35–50 ms. Noten starten op "nu", niet op een geplande audiotijd. Achtergrondtab-throttling = 🔵.
8. 🔵 Patchbay toont 6 bronnen × 6 bestemmingen, maar slechts **5 paren** zijn geïmplementeerd (LFO→VCA, LFO→VCF, VCO2→VCO1 FM, VCO3→VCO2 FM, EG→VCF bij noot-start). NOISE heeft geen node; VCO1_1V en LFO_RATE bestaan niet → decoratieve kabels.
9. 🔵 EG→VCF is additief in Hz (niet 1 V/oct); twee gecascadeerde biquad-laagdoorlaten zijn geen ladderfilter (geen tanh, geen zelfoscillatie).
10. 🔵 Polyfonie onbegrensd (Map per noot) i.p.v. 12 op hardware; ALGORITHM is hergebruikt als kabel-bestemmingskiezer; 3 presets i.p.v. 128; geen iOS-stille-modus-workaround; PeriodicWave wordt bij elke knopbeweging opnieuw gebouwd.

## Hoe goed benadert dit een Moog System 55?
Een "System 55-geïnspireerde mini" (3 VCO's, filter, VCA, EG, LFO, patchbay). **Geen 55:** geen 921-oscillatorgedrag, geen echte 904A, geen 1 V/oct-CV-systeem, geen 911-trigger/delay, geen 914, geen 960-sequencer.

## Wat v0.5 ermee doet
Layout/CSS behouden · audio vervangen door de geteste M55-worklet (parity met C) · toetsnummering gecorrigeerd · patchdata en scherm uit één bron (`web/model.js`) · echte kabels (test: `tests/patches.test.js`) · planning op audioklok (`web/transport.js`) · arp + sequencer.
