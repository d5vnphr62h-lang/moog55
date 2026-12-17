# Tweerichtings-MIDI tussen webspeler en fysieke FM-1 (Bluetooth en USB)

Datum 2026-12-17, branch `claude/midi-twoway-fm1-2026-12-17`. Labels: 🟢 echt uitgevoerd (host-test), 🔵 in bron/documentatie gelezen, ❓ onbekend tot een meting op de FM-1. **Niets hiervan is op een echte FM-1, iPhone of Android getest.**

## 1. Waarom het nu eenrichtingsverkeer is
Opstelling van de eigenaar: iPhone, Safari, webspeler; geluid komt uit de FM-1-speaker; FM-1-knoppen bedienen de webspeler niet.
1. **iOS Safari heeft geen Web MIDI** 🔵 (caniuse noemt Safari niet; de eigen documentatie meldt het ook). De `FM-1 / MIDI`-knop kan daar dus niets zien, wat de FM-1 ook stuurt. Het geluid via de FM-1-speaker is een audioroute, geen MIDI.
2. **De standaardfirmware (V16) stuurt waarschijnlijk geen knopbewegingen als MIDI** ❓. De open M-VAVE-bron (`m-vave/fm1_open`, 🔵 README en `app/midi_router.c`) beschrijft: invoer via DIN/USB/BLE, uitvoer via USB/BLE van de **sequencer/arp-noten per track** (kanaal instelbaar) en optioneel de **fysieke toetsen** (KEY OUT). Er staat geen encoder-naar-CC-uitvoer in. V16 zelf is niet als open bron gepubliceerd (alleen V15), dus dit moet gemeten worden.
3. **Onze `fm1link.js` leest het RemoteFM1-protocol** (toetsen kanaal 16, knoppen kanaal 15, encoders CC16-22 als `64+d`, MASTER CC7/39). Dat stuurt alleen de **RemoteFM1-firmware** (🔵 `proto/rfm1.h`), niet de standaardfirmware.

Conclusie: met standaardfirmware V16 komen hooguit toetsnoten binnen; knoppen en encoders vragen ofwel een meting plus MIDI-learn (nu aanwezig), ofwel de RemoteFM1-firmware.

## 2. Wat de FM-1 kan ontvangen (webspeler naar FM-1) 🔵
Standaardfirmware: noten, Program Change en CC op de track-kanalen (1-7 en 10), plus MIDI-klok. Daarmee bedien je **de eigen klanken van de FM-1**, niet de M55-engine, en zeker niet het FM-1-scherm of de LEDs. Spiegelen van de virtuele FM-1 naar het echte scherm en de LEDs bestaat alleen in RemoteFM1 (SysEx `LEDS 0x11`, `TILES 0x12`, `SESSION 0x10`; Web MIDI met `sysex: true`). Dat is nog niet gebouwd (taak R4).
Let op dubbel geluid: stuurt de webspeler noten naar de FM-1 terwijl die zijn eigen synth speelt en de iPhone ook via de FM-1 klinkt, dan hoor je twee bronnen. Zet LOCAL/track op uit of stuur niet.

## 3. Bluetooth-MIDI: wie ziet de FM-1?
| Omgeving | Web MIDI | BLE-MIDI naar FM-1 |
|---|---|---|
| iPhone Safari | nee 🔵 | n.v.t. |
| iPhone met "Web MIDI Browser" (App Store, Takashi Mizuhiki) of "MIDIWeb Browser" | ja volgens hun beschrijving; de eerste noemt Bluetooth MIDI expliciet | ❓ niet getest |
| Android Chrome | Chrome Android 80+ 🔵 | ❓ BLE-MIDI moet eerst door het OS/een app gekoppeld zijn; niet getest |
| Desktop Chrome/Edge | ja 🔵 | ❓ via OS-koppeling (macOS Bluetooth-MIDI-configuratie); niet getest |
| USB-C | ja op desktop/Android | ❓ de FM-1 als USB-MIDI-apparaat; niet getest |
Bandbreedte: RemoteFM1 meet ca. 5,5 KB/s voor SysEx over BLE en ca. 830 KB/s via USB-bulk 🔵. Schermspiegeling hoort dus bij USB; BLE volstaat voor noten en CC.
Chrome vraagt sinds versie 124 een toestemming voor Web MIDI 🔵; `fm1link.connect()` roept `requestMIDIAccess` aan na een klik, dat is dus in orde.

## 4. Wat nu in de code zit (tests aanwezig; verificatiestatus onderaan)
- **MIDI-uitgang:** `FM1LINK.noteOn/noteOff/cc/send` kan naar alle of alleen als FM-1 herkende poorten sturen. De MIDI-uitgang is standaard FM-1-only en kiest maximaal één als FM-1 herkende uitgang om onbedoelde broadcast en dubbele USB/BLE-noten te voorkomen. Alleen een expliciete `onlyFm1=false` maakt broadcast mogelijk. TEST-NOOT gebruikt de veilige standaard; onbekende poortnamen krijgen geen testnoot.
- **MIDI-learn:** `FM1LINK.learn('k1')` of via de monitor: het eerstvolgende CC (voor encoders) of de eerstvolgende noot/CC (voor knoppen) wordt gekoppeld; alleen vooraf toegestane encoder-/knopnamen worden geaccepteerd. Een geleerde encoder slaat de op dat moment geselecteerde modus (ABS/REL/REL64) op; wijzig de modus dus vóór het leren, of wis en leer opnieuw. Opgeslagen mappings en encoder-volgorde worden gevalideerd. Web MIDI `Uint8Array`-berichten worden ondersteund; poortnamen en logregels worden ge-escaped voordat de monitor ze toont.
- **Tests:** unit tests en `tests/fm1link.integration.test.js` voor MIDI-learn, Uint8Array, outputselectie, port scans, statechange, permissies en escaping. De unit- en integratietests zijn in een geïsoleerde JavaScript-harness uitgevoerd; de volledige `sh tests/run_all.sh` is na de laatste veiligheidswijzigingen nog niet opnieuw uitgevoerd.
- **Niet gebouwd:** LED/scherm-SysEx naar de FM-1, een iOS-route zonder externe browser-app, automatische profielherkenning.

## 5. Meetprotocol (10 minuten, op Android Chrome of desktop Chrome met de FM-1 via USB-C; daarna Bluetooth)
1. Open de webspeler, tik `FM-1 / MIDI`, geef toestemming. Controleer dat een poort met ★ of de naam "FM-1" verschijnt (zo niet: noteer de exacte poortnamen).
2. Draai elke encoder een klik rechtsom en een klik linksom; druk elke functieknop; druk een paar toetsen; verplaats MASTER. Noteer per actie de ruwe regel uit de monitor (bv. `bf 66 41`).
3. Vul de tabel in (kopieer naar `feedback/inbox/<datum>_fm1-v16-midi-meting.md`):

| Actie | Ruwe bytes | Kanaal | Aantal berichten per klik | Opmerking |
|---|---|---|---|---|
| SELECT rechtsom |  |  |  |  |
| ALGORITHM / PRESETS / K1-K4 |  |  |  |  |
| MASTER |  |  |  |  |
| elke functieknop |  |  |  |  |
| toets (F3, G5) |  |  |  |  |
4. Ontvang je niets bij de encoders: noteer "niets", dat is het antwoord (standaardfirmware stuurt geen encoders). Ontvang je iets: gebruik `KNOP/TOETS LEREN` per bediening en bewaar de ruwe regels.
5. Herhaal over Bluetooth (FM-1 eerst koppelen in de OS/app-instellingen). Noteer of poortnaam, vertraging en verloren berichten verschillen.
6. Iphone: installeer een browser met Web MIDI (zie tabel), open dezelfde pagina, herhaal stap 1-3. Safari blijft zonder MIDI.

## 6. Keuzes na de meting
- **A. Standaardfirmware, MIDI-learn:** snelst; alleen wat V16 daadwerkelijk stuurt. Geen terugkoppeling naar scherm/LEDs.
- **B. RemoteFM1-firmware op de FM-1:** echte tweerichtingsbesturing (alle knoppen, encoders, MASTER en later scherm/LEDs) en dezelfde firmware werkt met hun iOS-app/AUv3. **Voorwaarde:** een geteste terugweg naar V16. De open bron noemt alleen "terug naar origineel V15" 🔵; houd het V16-pakket van M-VAVE bewaard en test herstel voordat je iets flasht. Dit bestand beveelt geen flash aan.
- **C. Eigen M55-firmware** (fm1-base): later, zie `docs/FIRMWARE_READINESS_2026-12-17.md`.


## 7. Repository CI

The repository now has `.github/workflows/ci.yml`. Pushes to `main` and pull requests targeting `main` run `sh tests/run_all.sh` on Ubuntu with Node.js 22. This validates host-side C/JavaScript behavior only; it does not prove USB, BLE, iOS or physical FM-1 compatibility.
