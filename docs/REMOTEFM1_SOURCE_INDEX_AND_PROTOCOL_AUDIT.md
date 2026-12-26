# RemoteFM1 — bronindex en protocolverificatie voor M55 Pocket

**Status:** bronindex en auditcorrectie, 16 december 2026  
**Doel:** Claude, Gemini en andere bijdragers moeten RemoteFM1 zelfstandig uit de primaire repository kunnen inspecteren.  
**Primaire bron:** https://github.com/Quixotic7/RemoteFM1

> Lees deze bronbestanden rechtstreeks. Gebruik deze index niet als vervanging voor de broncode. Kopieer geen code voordat de licentie van het exacte bestand én de relevante commit is gecontroleerd.

## 1. Eerst lezen — essentiële bronbestanden

| Prioriteit | RemoteFM1-bestand | Wat het bewijst |
|---|---|---|
| 1 | [README.md](https://github.com/Quixotic7/RemoteFM1/blob/main/README.md) | Architectuur, transporten, .rfm1, firmware-auteursroute, MIDI-overzicht en standalone/MIDI REMOTE-modi. |
| 2 | [docs/PROTOCOL.md](https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md) | Normatieve protocolbeschrijving. Vooral §1 transport/framing, §2 HELLO/SESSION/TOUCH, §3 LEDS/TILES, §4 panel MIDI/PANEL_R en §8 standalone MIDI REMOTE. |
| 3 | [proto/rfm1.h](https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h) | Gedeelde protocolconstanten, 240×240, 27 toetsen, 14 knoppen, 7 encoders en command IDs. |
| 4 | [host/src/panel.c](https://github.com/Quixotic7/RemoteFM1/blob/main/host/src/panel.c) | Concrete host-side parser voor key-, button-, encoder- en MASTER-events; kanaalchecks, relatieve deltas en MASTER-pairing. |
| 5 | [host/include/rfm/panel.h](https://github.com/Quixotic7/RemoteFM1/blob/main/host/include/rfm/panel.h) | Eventtypen, panelstate en parser-/resync-interface. |
| 6 | [firmware/src/rfm_main.c](https://github.com/Quixotic7/RemoteFM1/blob/main/firmware/src/rfm_main.c) en [firmware/src/rfm_dev.c](https://github.com/Quixotic7/RemoteFM1/blob/main/firmware/src/rfm_dev.c) | Firmwarekant van panel-events en apparaat-/transportintegratie. |
| 7 | [host/src/screen.c](https://github.com/Quixotic7/RemoteFM1/blob/main/host/src/screen.c), [host/src/tiles_ref.c](https://github.com/Quixotic7/RemoteFM1/blob/main/host/src/tiles_ref.c) | Schermmodel en 16×16 tile-encoding. |
| 8 | [docs/BUTTON-LABELS.md](https://github.com/Quixotic7/RemoteFM1/blob/main/docs/BUTTON-LABELS.md) | Button-name descriptor en dynamische labels. |
| 9 | [LICENSING.md](https://github.com/Quixotic7/RemoteFM1/blob/main/LICENSING.md) | Licentie per directory/bestand en wijzigingsdatum; verplicht lezen vóór codehergebruik. |

## 2. Belangrijke correcties op de Gemini-audit

De README alleen is niet voldoende voor exacte protocolmapping. De protocolspecificatie en de host-parser geven aanvullende details.

### 2.1 Panel-mode MIDI (RemoteFM1-sessie)

Volgens docs/PROTOCOL.md §4:

- **27 toetsen:** MIDI Note On/Off op kanaal 16 (9F / 8F). Toetsindex k=0..26 wordt noot 0x53+k, dus F3 (MIDI 53) tot G5 (MIDI 79). Normale Note On-velocity is 100; met TOUCH-velocity kan de echte velocity worden gebruikt. Note Off is expliciet 8F 53+k 0.
- **14 knoppen:** Note On/Off op kanaal 15 (9E / 8E). Button-index 0..13 volgt OCT-, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC. Dit zijn geen CC 20–31 in panel mode.
- **7 encoders:** CC 16–22 op kanaal 15 (BE). De waarde is 64+d, waarbij d het getekende aantal detents is sinds het vorige event. d is nooit nul en grote bewegingen worden opgesplitst in berichten van maximaal ±63. Dit is dus een offset rond 64 in de panel-eventmodus; gebruik niet zonder meer de two's-complement-decoder uit een eigen testbundel.
- **MASTER:** CC 7 (MSB) gevolgd door CC 39 (LSB), op kanaal 15. De bronwaarde is v14 = adc << 4, met ADC 0..1023. De host hoort de MSB/LSB als een paar te verwerken; de parser in host/src/panel.c wacht op een MSB voordat hij de LSB accepteert en zet het resultaat om naar de 10-bit ADC-waarde.
- **PANEL_R:** periodieke volledige toestandssnapshot voor resynchronisatie. Dit is essentieel om gemiste MIDI-events te herstellen.

### 2.2 Niet verwarren met standalone “MIDI REMOTE”

docs/PROTOCOL.md §8 beschrijft een andere modus: het standalone-instrument zet het hele paneel om in gewone DAW-controllerberichten. Daar gelden aparte instelbare kanalen (CC CH en KEY CH), aparte CC-nummers voor knoppen en encoderbanken, en instelbare relatieve encoderformaten:

- REL 1/127: two's complement (+n = n, -n = 128-n).
- REL 65/63: offset (64+n).
- Knoppen zijn in die modus CC 20–31 en encoders CC 102–108; MASTER is CC 109.

Deze tabel mag niet worden gebruikt als mapping voor de RemoteFM1 host panel-mode. In panel mode zijn de knoppen notes op kanaal 15 en de encoders CC 16–22 met 64+d.

### 2.3 Kanaalinstellingen

De protocolbeschrijving voor panel mode noemt expliciet kanaal 16 voor keys en kanaal 15 voor buttons/encoders/MASTER. De instelbare CC CH / KEY CH uit §8 horen bij standalone MIDI REMOTE en mogen niet als bewijs worden gebruikt dat de host panel-mode standaardkanalen configureerbaar zijn.

### 2.4 Scherm- en LED-feedback

De host stuurt feedback naar het FM-1 via RemoteFM1 SysEx (USB-MIDI of Bluetooth MIDI) of vendor-bulktransport op ondersteunde hosts. Het scherm is 240×240 RGB565 en wordt als gewijzigde 16×16 tiles verzonden via TILES; LED-states gaan via LEDS. Protocol §1 beschrijft framing, pacing en Bluetooth-limieten; §2 HELLO/SESSION; §3 de LEDS/TILES-body en HOLD; proto/rfm1.h definieert command IDs en constants. Dit is geen MIDI CC-feedbackkanaal.

### 2.5 AUv3 / .rfm1 en firmware

De README beschrijft .rfm1 als firmwarecode gebouwd naar WebAssembly, gebruikt door RemoteFM1-hosts waaronder de iOS-app en AUv3-hostroute. Dat betekent niet dat een willekeurige HTML AudioWorklet, C-library of WASM-module automatisch een geldige .rfm1 is. Volg de RemoteFM1 firmware-author route en controleer de actuele ABI/buildvereisten in [RemoteFM1FW](https://github.com/Quixotic7/RemoteFM1FW) en [FM1VST](https://github.com/Quixotic7/FM1VST).

## 3. Licentiegrenzen — geen code kopiëren zonder controle

Volgens [LICENSING.md](https://github.com/Quixotic7/RemoteFM1/blob/main/LICENSING.md):

- proto/rfm1.h en RemoteFM1 firmware onder firmware/ zijn MPL-2.0.
- De portable host-core (host/src codec/session/panel/screen/tiles/fake, bijbehorende headers en tests) is MPL-2.0 vanaf 2026-10-30; oudere commits van die bestanden blijven GPL-3.0-only.
- docs/PROTOCOL.md, de rest van de host-backends en grote delen van website/tools zijn GPL-3.0-only.
- Licentie geldt per bestand en soms per commit. Controleer de exacte upstream commit en SPDX-regel vóór overname.
- Deze index linkt naar upstream materiaal; hij kopieert geen RemoteFM1-code of documentatie.

## 4. Opdracht aan AI- en menselijke bijdragers

1. Lees eerst de negen bronbestanden hierboven, minimaal README, PROTOCOL, proto/rfm1.h, host/src/panel.c en LICENSING.
2. Rapporteer per protocolclaim: bestand, functie/sectie, relevante regels of constants, en of het een default, optionele capability of standalone-only gedrag betreft.
3. Houd panel mode, standalone MIDI REMOTE, USB/Bluetooth transport, SysEx screen protocol en M55 DSP/MIDI mapping als afzonderlijke lagen.
4. Verifieer alle input tegen de bronparser en firmware-emissie; baseer geen mapping uitsluitend op README-samenvattingen of op de Gemini-bundel.
5. Behoud M55 Pocket als de eigen modulaire System 55-engine. RemoteFM1 is de FM-1 host-/panel-/transportbrug, niet de synthesizerarchitectuur.
6. Geen merges van de overgedragen Gemini C/WASM-bundel als kern. Gebruik de audit als lijst van defecten en ideeën; integreer alleen na tests en licentiecontrole.
7. Geen beweringen van hardware-, iPhone-, GarageBand-, AUv3- of flashsucces zonder reproduceerbare testresultaten op de genoemde doelomgeving.

## 5. Nog te verifiëren in M55 Pocket

- Protocoladapter die Note On én Note Off (inclusief velocity-zero), poly-aftertouch indien gebruikt, en alle 27 toetsindices correct afhandelt.
- Alle 14 knop-events op kanaal 15, inclusief press/release en transport-/modegedrag.
- Alle zeven encoders op CC 16–22 met 64+d, met tests voor −63, −1, +1, +63 en gesplitste bewegingen.
- MASTER CC 7/39 als gepaard 14-bit bericht, met verlies-/volgordegevallen en per-engine-instance state.
- PANEL_R reconciliation na gemiste events en bij reconnect.
- HELLO/SESSION lifecycle en eigenaarschap; geen twee host-instanties die tegelijk het scherm claimen.
- SysEx 7-in-8 framing, LEDS, TILES, HOLD, RGB565, tile-pacing en Bluetooth backpressure.
- Eén canonieke M55 DSP-engine; geen onafhankelijke, driftende C- en JS-synthesizers.
- Echte .rfm1 build, RemoteFM1 AUv3-hosttest en fysieke FM-1-test; daarna pas het afzonderlijke traject naar zelfstandige flashbare firmware.

## 6. Handige vaste links

- RemoteFM1 repository: https://github.com/Quixotic7/RemoteFM1
- Protocol: https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md
- Protocol header: https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h
- Host panel parser: https://github.com/Quixotic7/RemoteFM1/blob/main/host/src/panel.c
- Licensing: https://github.com/Quixotic7/RemoteFM1/blob/main/LICENSING.md
- Firmware-author metadata: https://github.com/Quixotic7/RemoteFM1FW/blob/main/docs/REMOTEFM1-METADATA.md
- M55 architecture proposal: https://github.com/d5vnphr62h-lang/moog55/blob/docs/remote-fm1-flashable-architecture/docs/REMOTE_FM1_MODULATION_FIRMWARE_PROPOSAL.md
