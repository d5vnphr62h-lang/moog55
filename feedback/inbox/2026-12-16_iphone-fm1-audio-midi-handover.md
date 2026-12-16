# Sessieoverdracht: iPhone, FM-1-audio en MIDI
Datum: 2026-12-16 · Bron: eigenaarssessie en tekst uit `Som55_fm1_session_bundle_2026-12-16.zip`

## Status van het aangeleverde materiaal

De ZIP-binary was niet beschikbaar in de werkruimte. Deze notitie is gebaseerd op de door de eigenaar geplakte inhoud; de volledigheid en integriteit van het ZIP-bestand zijn niet gecontroleerd. De genoemde codefragmenten zijn niet automatisch onderdeel van deze repository en mogen niet als geïntegreerde implementatie worden behandeld.

## Eigenaarstest / apparaatcontext

- De eigenaar heeft de gepubliceerde webplayer geopend op een iPhone met iOS Safari.
- Audio van de webplayer is hoorbaar via de fysieke FM-1-speaker.
- Bedieningen op de fysieke FM-1 sturen de virtuele webplayer niet aan.
- De eigenaar bevestigt: Bluetooth/BLE-MIDI is niet getest.
- Dit bewijst een werkende audio-uitvoerroute in die opstelling, niet MIDI-invoer, parameter-synchronisatie of tweerichtingsbesturing.

## Wat de bundle-fragmenten vastleggen

| Fragment | Inhoud | Status / interpretatie |
|---|---|---|
| `fm1_audio_bridge.json` | `direction=virtual_fm1_to_physical_fm1`, `payload_type=audio_only`, `sync_hardware_parameters=false`, `send_midi_cc=false`, 48 kHz stereo. | Beschrijft expliciet alleen audio-uitvoer; geen teruggaande MIDI- of parameterverbinding. |
| `fm1_bidirectional_config.json` | Gewenste modus `bidirectional_control_and_audio_return`; noemt MIDI CC/NRPN/noten van FM-1 naar webplayer, maar ook `safari_webmidi_usb_supported=false` en `bluetooth_tested=false`. | Doel-/configuratiebeschrijving, geen bewijs dat deze route werkt of geïmplementeerd is. |
| `m55_fm1_midi_bridge.h` | C-header met voorbeeldbindingen CC74, CC71, CC1, CC73 en CC75 naar parameters. | Scaffold uit de aangeleverde tekst; niet geverifieerd met fysieke FM-1-berichten en niet aangetoond als geïntegreerd. Niet als echte FM-1-mapping gebruiken. |
| `m55_patch_patcher.py` | Voorbeeld-datatypen voor modules, kabels en patch-JSON. | Niet aangetoond als onderdeel van de bestaande patch-/enginepipeline. |
| `fm1_flash_preflight.sh` | Inventariseert aanwezigheid van enkele tools en toont een herinnering over backup/herstel. | Niet uitgevoerd. Het is geen preflight-resultaat of bewijs van herstelbaarheid; er is niet geflasht. |
| `lab_formulator.py` | Druk-, agar- en formuleberekeningen. | Niet relevant voor M55/FM-1; niet opnemen in de synthrepository. |

## Verificatie tegen de huidige M55-webcode

- `web/fm1link.js` vraagt Web MIDI aan met `navigator.requestMIDIAccess({ sysex: false })` en leest MIDI-invoerpoorten; het stuurt geen MIDI of SysEx terug naar de FM-1.
- De app verwerkt controllerinvoer via de knop **FM-1 / MIDI**. De bestaande projectdocumentatie meldt dat iPhone Safari geen Web MIDI ondersteunt.
- De bestaande decoder verwacht onder meer toetsen op MIDI-kanaal 16 en encoderberichten op CC16–22. De CC74/71/1/73/75-fragmenten uit de bundle zijn generieke voorbeelden en komen niet overeen met die encoderindeling.
- LED-/scherm-terugkoppeling naar het fysieke FM-1 is niet geïmplementeerd.
- Geen iPhone-MIDI-, BLE-MIDI-, USB-MIDI-, GarageBand- of fysieke FM-1-test is door deze sessie uitgevoerd.

## Vervolg voor contributors

1. Behandel de huidige iPhone/Safari-opstelling als audio-uitvoer zonder hardware-MIDI-invoer. Een hoorbaar audiosignaal bewijst geen teruggaande controllerverbinding.
2. Test fysieke MIDI-invoer eerst met een Web-MIDI-capabele omgeving (bijvoorbeeld desktop Chrome/Edge of Android Chrome) en leg de ruwe MIDI-monitorberichten vast. USB en Bluetooth zijn afzonderlijke, nog uit te voeren tests.
3. Gebruik geen CC-mapping uit het voorbeeldheaderbestand voordat die op het echte toestel gemeten is. Breng daarna gemeten berichten in lijn met `web/fm1link.js` en voeg decoder-/integratietests toe.
4. Voor iPhone Safari is een aparte native CoreMIDI-route of een daadwerkelijk Web-MIDI-capabele iOS-app/browser nodig; die opties zijn nog niet getest. AUv3/GarageBand blijft een afzonderlijk traject.
5. Voer geen firmwareflash uit op basis van de aangeleverde checklist. Geen backup-, herstel- of flashprocedure is hiermee gevalideerd.
