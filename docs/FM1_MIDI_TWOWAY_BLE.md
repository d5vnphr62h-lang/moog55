# Tweerichtings-MIDI tussen webspeler en fysieke FM-1 (Bluetooth en USB)

Datum 2026-12-17, branch `claude/midi-twoway-fm1-2026-12-17`. Labels: 🟢 echt uitgevoerd (host-test), 🔵 in bron/documentatie gelezen, ❓ onbekend tot een meting op de FM-1. **Niets hiervan is op een echte FM-1, iPhone of Android getest.**

## 1. Waarom het nu eenrichtingsverkeer is
Opstelling van de eigenaar: iPhone, Safari, webspeler; geluid komt uit de FM-1-speaker; FM-1-knoppen bedienen de webspeler niet.
1. **iOS Safari heeft geen Web MIDI** 🔵 (caniuse noemt Safari niet; de eigen documentatie meldt het ook). De `FM-1 / MIDI`-knop kan daar dus niets zien, wat de FM-1 ook stuurt. Het geluid via de FM-1-speaker is een audioroute, geen MIDI.
2. **De standaardfirmware (V16) stuurt waarschijnlijk geen knopbewegingen als MIDI** ❓. De open M-VAVE-bron (`m-vave/fm1_open`) is een **aparte open vertakking (Open V14), niet de gesloten V16-firmware** (matrixsynth, 20 okt 2026) en bewijst dus niets over V16; ze beschrijft voor die vertakking: invoer via DIN/USB/BLE, uitvoer via USB/BLE van de **sequencer/arp-noten per track** (kanaal instelbaar) en optioneel de **fysieke toetsen** (KEY OUT). Er staat geen encoder-naar-CC-uitvoer in. V16 zelf is gesloten bron. De V16-release-notes (via matrixsynth en synthanatomy, okt 2026) noemen alleen **inkomende** MIDI-besturing (FX via CC70-93 op het Effect-kanaal, CC7, CC11, externe toetsen-LED's), geen encoder-uitvoer; dit moet gemeten worden.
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

## 4. Wat nu in de code zit (🟢 host-tests; `node tests/fm1link.test.js` 14/14, `sh tests/run_all.sh`)
Eén transportlaag in `web/fm1link.js`, geen tweede mapping. Hergebruikt de bestaande decoder.
- **Poorten:** `connect()` scant ingangen en uitgangen (Web MIDI maakt USB en BLE niet onderscheidbaar: beide zijn gewoon poorten; de naam is het enige herkenningsteken). `statechange` scant opnieuw; ingangen worden opnieuw gekoppeld.
- **Uitgang kiezen, nooit broadcast:** `send()` schrijft alleen naar de gekozen uitgang (`selectOut(id)`); zonder keuze gaat er niets uit en staat er een logregel. Automatisch kiezen gebeurt alleen als er precies één FM-1-uitgang is. Een verdwenen of losgekoppelde uitgang wordt niet beschreven. Een bewuste broadcast bestaat apart (`sendAll`), de UI gebruikt die niet. **TEST-NOOT** gaat alleen naar de gekozen uitgang en alleen als die een FM-1 is.
- **Dubbele verbinding:** komt hetzelfde bericht binnen 4 ms van een andere poort, dan telt het één keer (`DEDUPE_MS`); twee keer vanaf dezelfde poort blijven twee gebeurtenissen.
- **Platformdetectie:** `platformInfo(userAgent, touchPoints)` herkent Safari, Chrome (CriOS), Firefox (FxiOS) en Edge (EdgiOS) op iOS en iPadOS met desktop-UA, en meldt `webkitOnly`. De melding in de speler noemt nu alle iOS-browsers.
- **MIDI-learn** met whitelist (alleen namen uit `ENC_NAMES`/`BUTTONS`); een geleerde koppeling gaat voor op de RemoteFM1-kaart.
- **Veiligheid:** alle poortnamen, logregels en leerdoelen worden voor `innerHTML` geëscaped (`FM1LINK.esc`). De browsertest zet een poortnaam met `<img onerror>` neer en eist dat er geen DOM-knoop en geen scriptuitvoering ontstaat; ik heb bewezen dat die test faalt als de escaping ontbreekt.
- **Niet gebouwd:** LED/scherm-SysEx naar de FM-1, een iOS-route zonder externe browser-app, WebUSB, profielherkenning, Wi-Fi.

## 4a. Eigenaarstest met firmware V16 (gemeld 2026-12-17, niet door ons herhaald)
Gemeld: op de webspeler konden knoppen, draaiknoppen (knobs) en toetsen bespeeld worden; het geluid kwam uit de FM-1; er kwam **geen enkele terugkoppeling van de FM-1 naar de webspeler**; de FM-1 speelde "gewoon" zijn eigen firmwaregeluiden. In de Bluetooth-instellingen van de iPhone stond de FM-1 als **verbonden**. Onduidelijk of er een echte Bluetooth-verbinding tussen FM-1 en webspeler was.
Onze lezing (hypothesen, ❓):
1. **"Verbonden" in iOS-instellingen is een koppeling op OS-niveau.** Een pagina in een iOS-browser kan die verbinding niet gebruiken: Web MIDI ontbreekt (zie §3a), dus er bestond geen MIDI-pad van de pagina naar de FM-1 of terug. Dat verklaart "geen terugkoppeling" volledig, ongeacht wat de FM-1 stuurt.
2. **Welk geluid hoorde je?** Twee mogelijkheden die je met één proef scheidt: (a) audio van de pagina via een audioroute naar de FM-1-luidspreker, dan hoor je de M55-klank; (b) de FM-1 speelt zijn eigen klanken (toetsen op de FM-1 zelf, of MIDI-noten die de FM-1 bereikten). Proef: sluit het browsertabblad (of zet het geluid uit) en speel op de FM-1: blijft het geluid, dan is het (b). Laat het tabblad spelen en raak de FM-1 niet aan: hoor je de patch (naam in de speler), dan is het (a). Noteer de route (USB-C of Bluetooth-audio) en de klank.
3. Dat "knoppen en toetsen bespeeld konden worden" betekent waarschijnlijk de **schermbediening op de iPhone** (aanraking), geen fysieke FM-1-bediening. Dit moet de eigenaar bevestigen.
Voor het ontwerp verandert dit niets: een test met Web MIDI-capabele browser en de meting uit §5 beslist. Wat de FM-1 aan de iPhone laat zien is geen bewijs voor of tegen MIDI-uitvoer van V16.

## 3a. Chrome op iOS versus Chrome op Android
- **Chrome op iOS is Safari-techniek.** Apples regels eisen dat browser-apps op iOS WebKit gebruiken; Chrome en Edge delen daardoor de motor van Safari, Firefox kan Gecko niet inzetten (bron: 9to5Google, 2 feb 2024, https://9to5google.com/2024/02/02/google-chrome-blink-ios-browser-engine/). Web MIDI zit in Chrome's eigen motor (Blink), niet in WebKit. **Verwachting: Chrome op iOS biedt geen Web MIDI.** Dat is afgeleid, niet door ons op een toestel getest: de eerste proef is `navigator.requestMIDIAccess` bestaat of niet (de monitor meldt dit nu als "iOS" met `platform.browser = chrome-ios`).
- **EU-uitzondering bestaat maar werkt (nog) niet in de praktijk.** iOS 17.4 stond alternatieve motoren in de EU toe, maar volgens MacRumors (24 nov 2026) heeft geen browser zijn EU-gebruikers daadwerkelijk kunnen overzetten (https://macrumors.com/2026/11/24/google-ios-eu-browser-rules). Reken er niet op.
- **Chrome op Android** heeft Web MIDI (Chrome Android 80+, caniuse https://caniuse.com/webmidi) en vraagt sinds Chrome 124 een toestemming (https://developer.chrome.com/blog/web-midi-permission-prompt). **Of Android een BLE-MIDI-apparaat als Web MIDI-poort toont is niet bevestigd**; USB-C is de veiliger eerste test.
- **Apps met Web MIDI op iOS:** "Web MIDI Browser" (App Store, Takashi Mizuhiki) noemt Bluetooth-MIDI-activering in zijn beschrijving; "MIDIWeb Browser" (5of12) noemt USB en Bluetooth. Beide ❓ niet door ons getest. Een webpagina in zo een browser werkt dus waarschijnlijk, zonder dat wij iets hoeven te veranderen, behalve de permissies.
- Een betrouwbare native iOS-route (CoreMIDI-brug of AUv3 via RemoteFM1) is een apart project en is hier niet gebouwd.

## 4b. Compatibiliteitsmatrix (ingang = FM-1 naar speler, uitgang = speler naar FM-1)
Status per cel: 🔵 uit bron/specificatie afgeleid, ❓ niet getest, ✗ niet beschikbaar.
| Omgeving | Web MIDI | USB-C | Bluetooth (BLE-MIDI) |
|---|---|---|---|
| Android Chrome | 🔵 ja (permissie) | ❓ verwacht ingang+uitgang | ❓ afhankelijk van OS-koppeling |
| Desktop Chrome/Edge | 🔵 ja | ❓ | ❓ via OS-koppeling |
| iOS Safari | ✗ | ✗ | ✗ (OS toont "verbonden", de pagina niet) |
| iOS Chrome/Firefox/Edge | ✗ verwacht (WebKit) ❓ | ✗ | ✗ |
| iOS "Web MIDI Browser" / "MIDIWeb Browser" | 🔵 volgens de beschrijving | ❓ | ❓ |
Verder voor alle cellen: of **V16 überhaupt encoders en knoppen als MIDI stuurt** is ❓; de RemoteFM1-firmware doet dat wel 🔵.

## 4c. Geverifieerde feiten en open hardwarevragen
Geverifieerd in bron/specificatie (🔵): RemoteFM1-protocol (toetsen kanaal 16, knoppen kanaal 15, encoders `64+d`, MASTER 14-bit, SysEx LEDS/TILES) uit `proto/rfm1.h`; standaardfirmware (open V15-bron) accepteert DIN/USB/BLE-MIDI-invoer, stuurt USB/BLE-uitvoer van sequencer/arp-noten en optioneel fysieke toetsen; Chrome op iOS gebruikt WebKit; Web MIDI Chrome Android 80+.
Open (❓, alleen met echte FM-1): (1) wat V16 stuurt bij encoders/knoppen/MASTER; (2) of V16 USB-MIDI en BLE-MIDI bidirectioneel aanbiedt en onder welke poortnamen; (3) of Android Chrome de BLE-poort ziet; (4) of een iOS Web MIDI-app de BLE-poort ziet en hoe snel de reconnect gaat; (5) de audioroute van de eigenaarstest (§4a); (6) latentie van noten uit de speler naar de FM-1; (7) of de FM-1 zijn eigen klank doorspeelt (dubbel geluid).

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
6. iPhone: open de pagina eerst in Safari en in Chrome voor iOS en tik `FM-1 / MIDI`; noteer de melding (verwacht: geen Web MIDI, met de naam van de browser). Installeer daarna een browser met Web MIDI (zie §3a), open dezelfde pagina en herhaal stap 1-3 over Bluetooth en, als de iPhone USB-C heeft, over USB.
7. Kies in de monitor de FM-1-uitgang (knop `uitgang`), druk TEST-NOOT en noteer of de FM-1 een noot speelt en op welk kanaal/track; herhaal met uitgang ongekozen (verwacht: niets).
8. Audioroute (§4a): beantwoord de twee proeven en noteer USB-C of Bluetooth.

## 6. Keuzes na de meting
- **A. Standaardfirmware, MIDI-learn:** snelst; alleen wat V16 daadwerkelijk stuurt. Geen terugkoppeling naar scherm/LEDs.
- **B. RemoteFM1-firmware op de FM-1:** echte tweerichtingsbesturing (alle knoppen, encoders, MASTER en later scherm/LEDs) en dezelfde firmware werkt met hun iOS-app/AUv3. **Voorwaarde:** een geteste terugweg naar V16. De open bron noemt alleen "terug naar origineel V15" 🔵; houd het V16-pakket van M-VAVE bewaard en test herstel voordat je iets flasht. Dit bestand beveelt geen flash aan.
- **C. Eigen M55-firmware** (fm1-base): later, zie `docs/FIRMWARE_READINESS_2026-12-17.md`.
