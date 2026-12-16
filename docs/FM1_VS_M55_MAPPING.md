# FM-1 bediening → M55 Pocket

Bron FM-1: officiële handleiding. Rechts: wat de M55-webspeler ermee doet. "FM-1 echt" = gedrag van het apparaat volgens de handleiding.

| FM-1 element | FM-1 echt | M55 Pocket |
|---|---|---|
| 27 toetsen (F3–G5, noot 53–79) | pianotoetsen; zwarte toetsen hebben alleen in EDIT een tweede functie (OP1–6, PIT, GLO, MONO, POLY) | **Altijd pianotoetsen** (harde eis: geen toetsen als menu). De zwarte-toetslabels blijven als opdruk staan. |
| MASTER | volume | `A.setMaster` (kwadratisch) |
| PRESETS | preset 001–128 | patch 001–013 uit `patches/` |
| ALGORITHM | 32 FM-algoritmes | **kabel kiezen**: loopt door alle verbindingen van de patch; geselecteerde kabel wordt wit getekend met type/diepte |
| SELECT | cursor | HOME: module kiezen · EDIT: module · SEQ: stap · lijstweergave: kabel · anders: pagina |
| KNOB1–4 | 4 parameters per pagina | idem; draaien licht de aangestuurde module op |
| OCT− / OCT+ | ±3 octaven | idem (ook voor sequencer-transpositie) |
| HOME | hoofdscherm; lang = Bluetooth | patchoverzicht (modulair diagram + 4 macro's). Bluetooth: niet aanwezig. |
| SAVE | schrijft preset naar flash | schrijft gewijzigde patch in `localStorage` (alleen in deze browser) |
| FX | 3×2 effectenraster | pagina met drive / delay / reverb (chorus, phaser en SEL-herordenen **niet** gebouwd) |
| SEL | pakt effect om te herordenen | wisselt de **verbindingenlijst** aan/uit |
| ENV | ADSR op knop 1–4 | ADSR-grafiek van de 911 + live niveau |
| LFO | pagina 1 golf/snelheid/PMD/AMD | idem; pagina 2 = kabels van/naar de LFO |
| EDIT | zwarte toetsen kiezen sectie | EDIT = module-editor; SELECT kiest module (VCO1–3, noise, mixer, filter, EG, LFO, VCA, FX, KBD, SEQ, ARP, OUT); herhaald indrukken = volgende pagina |
| GLO | MIDI-kanalen, bend 1–24 | glide, mono/poly, octaaf, bend 1–24, MIDI-kanaal, uitgangsniveau |
| ARP | modi Up/Down/Incl/Excl/Random/Order/Repeat, octaven 1–4, snelheid, tempo 30–300, gate 20–100%, swing 50–75%, latch | alle zeven modi, **aan/uit via knop 4 op pagina 1**; werkt op vastgehouden toetsen; REPEAT = elke noot twee keer (onze lezing) |
| SEQ | 16 stappen, 16 patronen | 16 stappen × **16 patronen per patch** (kies met ALGORITHM of pagina 3), noot/rust/accent per stap, lengte 1–16 per patroon, tempo/rate/gate/swing per patch |
| PLAY/STOP | start sequencer | start/stopt de sequencer; starten schakelt de arp uit en omgekeerd |
| REC | stap-opname | stap-opname: toetsen schrijven de noot in de huidige stap en gaan door |
| Scherm 240×240 | balk met stemnummer/naam, midden, onderbalk, batterij | zelfde indeling; midden = Moog-modulair diagram of grafiek |
| Polyfonie | 12 stemmen | **8 stemmen**: softwarematige voicepool (`MAX_VOICES`), geen historische System 55-eigenschap |

## Moog System 55-module → M55-engine
| Module | In de engine | Beperking |
|---|---|---|
| 921B (VCO) ×3 | 3 oscillatoren: sin/tri/saw/puls, bereik ±2 oct, fine, PW | per VCO geen eigen portamento; geen hardsync |
| 903A noise | wit/roze, via mixer | |
| 984 mixer | per-VCO niveau + noise | |
| 904A filter | 4-pool ladder met tanh, resonantie tot 0,96 | cutoff begrensd door D1 (G_MAX 0,7); keyboard-tracking ontbreekt |
| 911 envelope (`911*`) | **één** ADSR per stem (voor filter én VCA) | de echte 55 heeft er meer en de 911-contour is geen gewone ADSR; Frankenstein/Tomita delen één EG |
| 902 VCA | lineair/exp | |
| LFO (`921LF`) | sin/tri/saw/sqr, PMD, AMD, kabels | geen aparte 55-module: een 921 in laag bereik; dat is de modelleringskeuze |
| 950 keyboard | noteOn/off, glide, bend | |
| 960 sequencer | **960-modus** (`S960`): 3×8 stages, 2/4/8 V, NORMAL/SKIP/STOP, 962-keten tot 24, rij 3 als tijd; aparte pitch- en trigger-kabels. De 16-staps patroonsequencer heet **PATTERN SEQ (FM1\*)** | geen externe clock/shift, geen 961, geen parallelle CV-uitgangen — zie `SYSTEM55_GAP.md` |
| 914 filterbank, 904B/C, S&H | **niet gebouwd** | |
| Reverb/delay/drive | Web-Audio-keten buiten de DSP-engine (niet in de C-code) | firmware zou dit apart moeten implementeren |

## Echte FM-1 als bedieningspaneel (USB-C / Bluetooth MIDI)
Code: `web/fm1link.js`, knop **FM-1 / MIDI** rechtsboven. De browser vraagt WebMIDI SysEx-toegang, zoekt een FM-1 via HELLO, start een RemoteFM1-sessie en ontvangt de panel-MIDI en periodieke PANEL_R-status. Toetsen (kanaal 16), knoppen (kanaal 15), zeven encoders (CC16–22) en MASTER (CC7/39) worden gekoppeld aan de bestaande UI/AudioWorklet. Encoderrollen volgen de matrixmapping in RemoteFM1 (`RF_ENC_OF_ROLE`).
**Terugkoppeling in deze branch:** TOUCH wordt aangevraagd als firmware-capability beschikbaar is; poly-aftertouch wordt naar een per-voice VCA-expressieparameter gestuurd. Het 240×240 LCD-canvas wordt als RGB565 TILES naar het FM-1-scherm gestuurd; LEDS gebruikt de gepubliceerde matrixkaart en PLAY-status. FRAME_ACK flow control, timeout en volledige schermherzending zijn opgenomen. Dit is protocolimplementatie op basis van RemoteFM1-broncode, nog niet op fysieke hardware gevalideerd. iOS Safari biedt geen standaard WebMIDI; daar blijft touch-bediening werken. Tests: `tests/fm1link.test.js` (decoder) en `tests/ui_smoke.py` (zelfde handler, gesimuleerde berichten).
**Platformen:** Chrome/Edge op Android en computer (USB direct; Bluetooth-MIDI eerst koppelen in het besturingssysteem). **iPhone-Safari heeft geen Web MIDI**: daar werkt de speler met aanraking; voor de FM-1 op iOS is een browser-app met Web MIDI nodig (niet getest) of de latere native app.
