# Analyse: waarom de webplayer niets hoort van een FM-1 met V16 via Bluetooth (2026-12-20)

Legenda: 🟢 zelf gerekend of getest (host) · 🔵 uit de repo gelezen · ❓ niet bewezen. Alle FM-1-tests van de eigenaar: **stock V16, via Bluetooth** (geen USB), op Android (Chrome) en iOS (Safari).

## Kernbevinding
**De FM-1 is niet "alleen audio".** PR #114 (`docs/hardware/FM1_BLE_PLATFORM_FINDINGS_2026-12-20.md`, kop `d94d83e`) legt een nRF-Connect-opname vast van een V16-FM-1 op Android: standaard BLE-MIDI-service `03b80e5a-ede8-4b33-a751-6ce34ec4c700`, kenmerk `7772e5db-3868-4112-a1a9-f2669d106bf3` (NOTIFY, READ, WRITE, WRITE WITHOUT RESPONSE). Eén toets gaf `82-DC-90-41-5A` (Note On, kanaal 1, noot 65, velocity 90) en `99-92-80-41-64` (Note Off, zelfde noot).
- 🟢 Ik heb de pakketten gedecodeerd: timestamp 348 ms en 3218 ms, verschil **2870 ms**; het logverschil was 2879 ms (verschil 9 ms, binnen de ruis van een ontvangstlog). De framing is dus geldig BLE-MIDI en de bytes zijn echte MIDI.
- Gevolg: het "eenrichting"-probleem zit **niet** in de FM-1 maar in het pad **FM-1 → browser**. Dit weerlegt hypothese 1 en (voor toetsen) 3 in `docs/FM1_ONE_WAY_FINDING_2026-12-20.md`.
- Nog onbewezen ❓: knoppen en encoders (alleen één toets is vastgelegd) en elke schrijfrichting (host → FM-1; de WRITE-eigenschap staat wel in de GATT-tabel).

## Waarom de browser het niet ziet (hypothesen)
1. **Android Chrome:** Web MIDI toont een OS-gekoppelde BLE-MIDI-FM-1 niet noodzakelijk als poort. Dat de FM-1 "verbonden" staat in de Android-instellingen betekent alleen een OS-bond. ❓ Niet bevestigd voor dit toestel.
2. **iOS Safari (en andere iOS-browsers):** geen Web MIDI (🔵 eerder onderzocht). Ook Web Bluetooth ontbreekt in Safari ❓ (niet opnieuw geverifieerd).
3. De webplayer-profielstand `stock` leest kanaal 1-noten; de toetsen van V16 komen op kanaal 1 binnen (🟢 uit de opname). Kanaal 15/16 (RemoteFM1) is dus niet van toepassing op V16.

## Voorgestelde oplossing (code in deze branch)
- **`web/blemidi.js` + `tests/blemidi.test.js`**: een zuivere BLE-MIDI-parser/encoder met de opname als testcase (9 tests, 🟢 `node tests/blemidi.test.js` slaagt; in `tests/run_all.sh` opgenomen) en een dunne `connectWebBluetooth()` die rechtstreeks via **Web Bluetooth** op de MIDI-service abonneert, zonder de Web MIDI-poortlijst. ❓ `connectWebBluetooth` is **niet op hardware getest**; zonder `navigator.bluetooth` weigert hij netjes (`no-web-bluetooth`, test 🟢).
- Nog niet in de UI gekoppeld: dat is de volgende stap (knop "Verbind FM-1 via Bluetooth (Web Bluetooth)" die `FM1LINK.decode` voedt met `[status,d1,d2]`). Bewust niet in dezelfde stap, zodat de parser los te beoordelen is.
- Voor iOS: Web Bluetooth bestaat in Safari niet; mogelijke wegen zijn een browser-app die Web Bluetooth aanbiedt of een native CoreMIDI-brug ❓ beide ongetest.

## Metingen die dit beslissen (BLE, geen USB nodig)
1. Android Chrome: open `chrome://bluetooth-internals` niet nodig; gebruik de pagina met de nieuwe Web Bluetooth-knop (zodra gekoppeld) en de bestaande MIDI-lijst: wat toont Web MIDI, wat toont Web Bluetooth?
2. nRF Connect: druk **alle** knoppen en draai elke encoder; noteer de bytes (beslist of V16 knoppen/encoders zendt).
3. Een schrijftest naar het kenmerk (Note On `90 3C 64`): klinkt het/reageert het? Beslist de terugrichting. Gevaar: alleen standaard-MIDI schrijven, geen onbekende bytes.

Wat dit document **niet** claimt: een werkende Android-verbinding, een werkende schrijfrichting, of iOS-oplossing.

Claude-Session: https://claude.ai/code/session_01Wq7amFz137UvdFCkahi1JF
