# Real-Device Test Matrix (None of These Tests Has Been Run Yet)

Copy to `feedback/results/<device>_<date>.md` and fill in: ✔ / ✘ / N/A + notes.

| # | Test | iPhone Safari | iPhone PWA (Home Screen) | Android Chrome | Android PWA |
|---|---|---|---|---|---|
| 1 | Tap "start": do you hear sound? (silent-mode switch ON and OFF) | | | | |
| 2 | F3 and G5 keys play; 3 fingers simultaneously; glissando across keys | | | | |
| 3 | Portrait ↔ landscape rotation: scaling, notch/safe area, controls remain reachable | | | | |
| 4 | Drag controls (up = more), including in portrait | | | | |
| 5 | Perceived latency (<30 ms acceptable?) and crackling on patches 07 and 12 | | | | |
| 6 | SEQ: patch 04, PLAY, 1 minute: does it stay tight, including with screen off for 10 s? | | | | |
| 7 | ARP: hold 3 keys, enable ARP (EDIT not required: ARP button, knob 4) | | | | |
| 8 | All 13 patches: do they sound approximately like their descriptions in `docs/PATCH_LIBRARY.md`? | | | | |
| 9 | Web MIDI button (Android: USB keyboard or FM-1 as MIDI source) | N/A (expected) | N/A | | |
| 10 | Battery use after 10 minutes of playing | | | | |
| 11 | Is display text readable at phone size? (cable colors, 7–9 px text) | | | | |

## FM-1 as a Hardware Control Surface (new in v0.6; not yet tested on hardware)
| # | Test | Android Chrome (USB-C) | Android Chrome (BLE-MIDI) | Desktop Chrome (USB) | Desktop Chrome (BLE) |
|---|---|---|---|---|---|
| 12 | "FM-1 / MIDI" button: does the FM-1 appear in the list (★)? Record port name | | | | |
| 13 | Press F3 and G5 on the FM-1: does the web player play the same note? | | | | |
| 14 | All 14 buttons: does the correct function respond? (OCT−, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC) | | | | |
| 15 | Turn each encoder and inspect the monitor: which CC, which values (absolute or relative)? Set order and mode correctly | | | | |
| 16 | MASTER knob: does web volume follow it? | | | | |
| 17 | What does the FM-1 send over Bluetooth (additional messages)? Paste monitor lines | | | | |
