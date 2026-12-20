# Bevinding 2026-12-20: de FM-1 werkt in de test alleen als luidspreker

Gemeld door de eigenaar na een test op een **Android-toestel met Chrome**: ook daar is er alleen eenrichtingsverkeer. De webplayer maakt het geluid en de FM-1 speelt dat af; knoppen, encoders en toetsen van de echte FM-1 besturen de webplayer niet. Eerder (2026-12-17) gold hetzelfde op een iPhone, waar Web MIDI sowieso niet bestaat. Dit document legt de bevinding vast; het is een melding van de eigenaar, geen meting van Claude (🟢 niets hierover zelf getest, geen hardware).

Legenda: 🔵 gelezen in bron · ❓ onbekend, vereist meting.

## Wat nu vaststaat en wat niet
| Uitspraak | Status |
|---|---|
| Met de geteste opstelling komt er geen bruikbare MIDI van de FM-1 bij de webplayer, ook niet op Android Chrome | gemeld door de eigenaar, reproduceerbaar volgens hem |
| De FM-1 is "alleen audio" als apparaat | **niet bewezen.** De test laat alleen zien dat de webplayer geen MIDI-poort van de FM-1 zag of ontving. Oorzaak onbekend ❓ |
| Firmware van de test | **stock V16** (bevestigd door de eigenaar 2026-12-20, 10:05). Verbinding (USB of BLE) en Android-/Chrome-versie nog te noteren ❓ |

## Mogelijke oorzaken (hypothesen, ongetest)
1. **FM-1 als USB-audio-apparaat zonder MIDI-interface** in de gebruikte USB-modus of firmware: Android ziet dan geen MIDI-poort. ❓
2. **BLE-MIDI niet zichtbaar voor Chrome op Android.** 🔵 Web MIDI in Chrome Android toont BLE-MIDI-apparaten niet altijd vanzelf; het apparaat moet door het besturingssysteem als MIDI-apparaat gekoppeld zijn. Niet door mij bevestigd voor dit toestel ❓.
3. **Stock V16 zendt geen encoder- of knop-MIDI**, alleen toetsen (zie `docs/FM1_UNIVERSAL_CONTROL_ARCHITECTURE.md` §2C): dan zou de FM-1 toetsen kunnen sturen maar geen knoppen. Past niet bij "niets komt aan". ❓
4. **Verkeerde of geen poort gekozen** in de webplayer (auto-select uit PR #54, kanaalinstellingen uit #75: RemoteFM1 gebruikt kanaal 15 en 16). ❓
5. **Toestemming** voor MIDI in Chrome niet verleend, of een andere app houdt de poort vast. ❓

## Onderscheidende metingen (zonder flashen, ~10 minuten)
Noteer telkens: toestel, Android-versie, Chrome-versie, FM-1-firmware (V16 of RemoteFM1 met versie), kabel of BLE.
1. **Een MIDI-monitor-app** (niet de webplayer) op hetzelfde toestel, FM-1 aan USB-C (OTG) en daarna via BLE. Zie je berichten bij toetsen, encoders, knoppen?
   - Ja in de app, nee in Chrome: probleem in Chrome/Web MIDI-pad (oorzaak 2, 4 of 5).
   - Nee in beide: de FM-1 stuurt in deze modus geen MIDI of heeft geen MIDI-interface (oorzaak 1 of 3).
2. **Chrome zelf:** de pagina `https://webmidi-examples.glitch.me/` of de MIDI-lijst van de webplayer: lijst Chrome welke ingangen en uitgangen?
3. **Desktop Chrome met USB-kabel** naar dezelfde FM-1: ziet Windows/Mac/Linux een MIDI-apparaat?
4. De RemoteFM1-firmware blijft een aparte, latere test (de eigenaar draait nu V16).
Met RemoteFM1-firmware is de MIDI-taal wel gedocumenteerd (toetsen kanaal 16, knoppen en encoders kanaal 15, SysEx); mislukt stap 1 daar, dan is het een verbindings- of modusprobleem, geen ontbrekende functie.

## Stand 2026-12-20 10:05
De eigenaar draait **V16**. Oorzaak 3 (V16 zendt geen encoder-/knop-MIDI) en oorzaak 1 (geen MIDI-interface in de gebruikte modus) zijn daarmee de eerste kandidaten, maar nog niet gemeten. Open: de MIDI-monitor-meting (stap 1) met verbindingstype genoteerd. Verder is er geen werk of besluit toegevoegd.

## Gevolgen voor het ontwerp (voorstel, geen besluit)
- De webplayer is dan het instrument; de FM-1 is luidspreker (USB-audio). Dit werkt vandaag al en blijft de terugval.
- **Echte bediening met de FM-1-toetsen/knoppen vraagt een van drie dingen:** (a) RemoteFM1-firmware op de FM-1 plus een host die het paneelprotocol spreekt; (b) de native M55-firmware (`firmware/app`) zodat de FM-1 zelf het instrument is en MIDI naar buiten kan; (c) pas na meting 1 een stock-V16-aanpak, alleen als V16 die berichten echt zendt.
- Stop met werk dat een werkende MIDI-brug van stock V16 veronderstelt tot meting 1 klaar is.

Claude-Session: https://claude.ai/code/session_01Wq7amFz137UvdFCkahi1JF
