# Testmatrix voor echte apparaten (nog niets hiervan is uitgevoerd)

Kopieer naar `feedback/results/<apparaat>_<datum>.md` en vul in: ✔ / ✘ / n.v.t. + opmerking.

| # | Test | iPhone Safari | iPhone PWA (startscherm) | Android Chrome | Android PWA |
|---|---|---|---|---|---|
| 1 | Tik "start": hoor je geluid? (stille-modus-schakelaar AAN en UIT) | | | | |
| 2 | Toets F3 en G5 spelen; 3 vingers tegelijk; glissando over toetsen | | | | |
| 3 | Rotatie portret ↔ landscape: schaal, notch/safe-area, knoppen bereikbaar | | | | |
| 4 | Knoppen slepen (omhoog = meer), ook in portret | | | | |
| 5 | Latency gevoelsmatig (<30 ms ok?) en gekraak bij patch 07 en 12 | | | | |
| 6 | SEQ: patch 04, PLAY, 1 minuut: loopt het strak, ook met scherm 10 s uit? | | | | |
| 7 | ARP: 3 toetsen vasthouden, ARP aan (EDIT niet nodig: ARP-knop, knop 4) | | | | |
| 8 | Alle 13 patches: klinkt het ongeveer als de beschrijving in `docs/PATCH_LIBRARY.md`? | | | | |
| 9 | Web MIDI-knop (Android: USB-keyboard of FM-1 als MIDI-bron) | n.v.t. (verwacht) | n.v.t. | | |
| 10 | Batterijverbruik na 10 min spelen | | | | |
| 11 | Schermtekst leesbaar op telefoongrootte? (kabelkleuren, 7–9 px-tekst) | | | | |

## FM-1 als hardwarepaneel (nieuw in v0.6; nog niet op hardware gedaan)
Status van de eigenaar: **Bluetooth/BLE-MIDI is niet getest.** De bijbehorende cellen hieronder zijn niet ingevuld; er is geen Bluetooth-testresultaat.

| # | Test | Android Chrome (USB-C) | Android Chrome (BLE-MIDI) | Computer Chrome (USB) | Computer Chrome (BLE) |
|---|---|---|---|---|---|
| 12 | Knop "FM-1 / MIDI": verschijnt de FM-1 in de lijst (★)? Poortnaam noteren | | | | |
| 13 | Toets F3 en G5 op de FM-1: speelt de webspeler dezelfde noot? | | | | |
| 14 | Alle 14 knoppen: reageert de juiste functie? (OCT−, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC) | | | | |
| 15 | Draai elke encoder en kijk in de monitor: welke CC, welke waarden (absoluut of relatief)? Zet volgorde en modus goed | | | | |
| 16 | MASTER-potmeter: volgt het webvolume? | | | | |
| 17 | Wat stuurt de FM-1 bij Bluetooth-verbinding (extra berichten)? Plak de monitorregels | | | | |
