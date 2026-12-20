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
Code: `web/fm1link.js`, knop **FM-1 / MIDI** rechtsboven. De webspeler heeft twee expliciete profielen: **STOCK MIDI** (standaard) voor gewone Note On/Off en CC van stock V16, en **REMOTE FM1** opt-in voor de aparte RemoteFM1-map (toetsen kanaal 16, knoppen kanaal 15, encoders CC16–22, MASTER CC7/39). De gebruiker kiest één MIDI-ingang en één uitgang; USB en BLE worden niet automatisch samengevoegd en er is geen stille failover. MIDI-learn kan waargenomen CC/noot-berichten koppelen aan toegestane knoppen/encoders.
De MIDI OUT-schakelaar stuurt virtuele toetsen en sequencer-/arp-noten naar de geselecteerde uitgang op het gekozen Note Channel (standaard uit). Het Note Channel moet overeenkomen met FM-1 GLO → Note Channel. Een afzonderlijke KEY LED MIRROR stuurt V16 LED-noten 0–26 op het gekozen Effect Channel; die functie staat standaard uit. TEST-NOOT is alleen beschikbaar voor een als FM-1 herkende uitgang. **Niet geverifieerd op fysieke hardware:** RemoteFM1-map en V16 key-LED-gedrag zijn brononderbouwd maar nog niet op de eigenaars-FM-1 getest; RemoteFM1 SysEx/240×240 schermfeedback is niet geïmplementeerd. Tests: `tests/fm1link.test.js` en `tests/fm1link.integration.test.js`.
**Platformen:** Chrome/Edge op Android en computer (USB direct; Bluetooth-MIDI eerst koppelen in het besturingssysteem). **iPhone-Safari heeft geen Web MIDI**: daar werkt de speler met aanraking; voor de FM-1 op iOS is een browser-app met Web MIDI nodig (niet getest) of de latere native app.


## Native firmware MIDI control output (2026-12-19)

The M55 custom firmware emits a panel-control subset modeled on RemoteFM1 message shapes: buttons on channel 15 as momentary Note On/Off IDs 0–13; SELECT/ALGORITHM/PRESETS/KNOB1–4 on channel 15 as relative CC16–22; MASTER as 14-bit CC7/CC39. Exact interoperability is not hardware-verified. Musical keys remain channel 1, not RemoteFM1's channel-16 key mapping. This is generated by M55 firmware, not attributed to stock V16.

The 27 musical keys remain ordinary channel-1 Note On/Off with octave transposition. They are never used as menu controls. The key channel intentionally differs from RemoteFM1's fixed channel-16 key protocol. USB/BLE host-simulator assertions are added; physical transport and GarageBand validation remain outstanding.


## Preset-bank boundary and bridge status

The native firmware bank is **12 protected factory patches + four persistent user patches** (16 stored presets). INIT is a separate RAM working buffer and is selectable from the panel, but is not a stored preset and does not replace USER 4. The webplayer's browser-side patch list (documented above as patches 001–013) is a separate state domain. The current `web/fm1link.js` adapter transports/decodes MIDI notes, panel buttons, encoder CCs and MASTER; it does not serialize or synchronize either preset bank.

StateSync v1 is now implemented for the existing CC40–54 parameter subset: the compatible M55 firmware and RemoteFM1/M55 browser profile exchange an atomic, generation-checked parameter snapshot and request it again after reconnect or a firmware generation change. This is not a complete `fullState` payload and does not synchronize the 16 stored firmware presets or INIT identity. Envelopes, oscillator wave/FM, cables, FX, sequencer/arp and S960 remain outside v1; the v2 FullState design is documented in `docs/M55_MIDI_STATESYNC_V2_PLAN.md`. Do not describe v1 as complete patch/session RESYNC.
