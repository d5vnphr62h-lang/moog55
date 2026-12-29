# FM-1 Controls → M55 Pocket

FM-1 source: official manual. Right-hand column: what the M55 web player does with the control. "Physical FM-1" means device behavior as described in the manual.

| FM-1 element | Physical FM-1 | M55 Pocket |
|---|---|---|
| 27 keys (F3–G5, notes 53–79) | piano keys; black keys have a secondary function only in EDIT (OP1–6, PIT, GLO, MONO, POLY) | **Always piano keys** (hard requirement: never use keys as a menu). Black-key labels remain printed on the keys. |
| MASTER | volume | `A.setMaster` (quadratic) |
| PRESETS | presets 001–128 | patches 001–013 from `patches/` |
| ALGORITHM | 32 FM algorithms | **select cable**: cycles through all connections in the patch; selected cable is drawn in white with type/depth |
| SELECT | cursor | HOME: select module · EDIT: module · SEQ: step · list view: cable · otherwise: page |
| KNOB1–4 | 4 parameters per page | same; turning a knob highlights the controlled module |
| OCT− / OCT+ | ±3 octaves | same (also for sequencer transposition) |
| HOME | main screen; long press = Bluetooth | patch overview (modular diagram + 4 macros). Bluetooth: not present. |
| SAVE | writes preset to flash | saves modified patch in `localStorage` (this browser only) |
| FX | 3×2 effects grid | page with drive / delay / reverb (chorus, phaser and SEL reordering **not** built) |
| SEL | selects an effect for reordering | toggles the **connections list** |
| ENV | ADSR on knobs 1–4 | 911 ADSR graph + live level |
| LFO | page 1 waveform/rate/PMD/AMD | same; page 2 = cables to/from the LFO |
| EDIT | black keys select section | EDIT = module editor; SELECT chooses module (VCO1–3, noise, mixer, filter, EG, LFO, VCA, FX, KBD, SEQ, ARP, OUT); repeated press = next page |
| GLO | MIDI channels, bend 1–24 | glide, mono/poly, octave, bend 1–24, MIDI channel, output level |
| ARP | Up/Down/Incl/Excl/Random/Order/Repeat modes, octaves 1–4, rate, tempo 30–300, gate 20–100%, swing 50–75%, latch | all seven modes, **on/off via knob 4 on page 1**; works on held keys; REPEAT = each note twice (our interpretation) |
| SEQ | 16 steps, 16 patterns | 16 steps × **16 patterns per patch** (select with ALGORITHM or page 3), note/rest/accent per step, length 1–16 per pattern, tempo/rate/gate/swing per patch |
| PLAY/STOP | starts sequencer | starts/stops sequencer; starting it turns the arpeggiator off and vice versa |
| REC | step recording | step recording: keys write the note into the current step and advance |
| 240×240 display | bar with voice number/name, center area, bottom bar, battery | same layout; center = Moog modular diagram or graph |
| Polyphony | 12 voices | **8 voices**: software voice pool (`MAX_VOICES`), not a historical System 55 feature |

## Moog System 55 Module → M55 Engine
| Module | In the engine | Limitation |
|---|---|---|
| 921B (VCO) ×3 | 3 oscillators: sine/triangle/saw/pulse, range ±2 octaves, fine, PW | no individual portamento per VCO; no hard sync |
| 903A noise | white/pink, via mixer | |
| 984 mixer | per-VCO level + noise | |
| 904A filter | 4-pole ladder with tanh, resonance up to 0.96 | cutoff limited by D1 (G_MAX 0.7); keyboard tracking missing |
| 911 envelope (`911*`) | **one** ADSR per voice (shared by filter and VCA) | the real System 55 has more envelopes and the 911 contour is not an ordinary ADSR; Frankenstein/Tomita share one EG |
| 902 VCA | linear/exponential | |
| LFO (`921LF`) | sine/triangle/saw/square, PMD, AMD, cables | not a separate System 55 module: a 921 in low-frequency mode; this is the modeling choice |
| 950 keyboard | noteOn/off, glide, bend | |
| 960 sequencer | **960 mode** (`S960`): 3×8 stages, 2/4/8 V, NORMAL/SKIP/STOP, 962 chain up to 24, row 3 as timing; separate pitch and trigger cables. The 16-step pattern sequencer is called **PATTERN SEQ (FM1\*)** | no external clock/shift, no 961, no parallel CV outputs — see `SYSTEM55_GAP.md` |
| 914 filter bank, 904B/C, S&H | **not built** | |
| Reverb/delay/drive | Web Audio chain outside the DSP engine (not in C code) | firmware would need to implement this separately |

## Physical FM-1 as a Control Surface (USB-C / Bluetooth MIDI)
Code: `web/fm1link.js`, **FM-1 / MIDI** button at the top right. The web player has two explicit profiles: **STOCK MIDI** (default) for ordinary Note On/Off and CC from stock V16, and **REMOTE FM1** opt-in for the separate RemoteFM1 map (keys on channel 16, buttons on channel 15, encoders CC16–22, MASTER CC7/39). The user selects one MIDI input and one output; USB and BLE are not automatically combined and there is no silent failover. MIDI learn can map observed CC/note messages to permitted buttons/encoders.

The MIDI OUT switch sends virtual keys and sequencer/arpeggiator notes to the selected output on the chosen Note Channel (off by default). The Note Channel must match FM-1 GLO → Note Channel. A separate KEY LED MIRROR sends V16 LED notes 0–26 on the selected Effect Channel; this feature is off by default. TEST-NOTE is available only for an output recognized as an FM-1. **Not verified on physical hardware:** the RemoteFM1 map and V16 key-LED behavior are source-supported but have not yet been tested on the owner's FM-1; RemoteFM1 SysEx/240×240 display feedback is not implemented. Tests: `tests/fm1link.test.js` and `tests/fm1link.integration.test.js`.

**Platforms:** Chrome/Edge on Android and computer (USB direct; pair Bluetooth MIDI in the operating system first). **iPhone Safari does not have Web MIDI**: the player works by touch there; using the FM-1 on iOS requires a browser app with Web MIDI (not tested) or the later native app.
