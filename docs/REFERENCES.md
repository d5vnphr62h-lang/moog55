# Referentie-index (adapteren, niet herschrijven)

Alles hieronder is **gevonden via zoekresultaten of opgehaalde pagina's op 2026-12-14**. De inhoud is niet allemaal diep gelezen; licenties moet je zelf controleren in de repo voordat je code overneemt. ⚠ = GPL-3.0: afgeleide code wordt dan ook GPL.

Opmerking: de fabrikant van de FM-1 is **M-VAVE** (niet "M5"). De officiële SDK staat onder `m-vave/fm1_open`.

## 1. Officieel (M-VAVE)
| Wat | Waar | Gebruik voor ons |
|---|---|---|
| SDK + app-voorbeeld `fm1_open` ⚠ GPL-3.0 (SDK-binaries zijn proprietair) | github.com/m-vave/fm1_open (mappen: app, sdk, third_party/synth, tools, web) | **Hoofdroute voor firmware**: dezelfde C-code bouwt als WASM (web-preview) én als pi32v2-firmware. Onze `dsp-c/m55_dsp.c` is C11 en kan achter de SDK-API worden gehangen. |
| Workbench / web-preview | open.m-vave.com (fm1-workbench) | Firmware-voorvertoning in de browser, vóór hardware. |
| Handleiding FM-1 | m.media-amazon.com/images/I/A1WOydif9HL.pdf | Bron van alle knop-/schermsemantiek (zie `docs/FM1_VS_M55_MAPPING.md`). |
| Downloads | m-vave.com/download (firmware V15 `FM-1.fwsc`) | Terugvalfirmware. |

## 2. Emulators, remotes, editors (webspelers die al bestaan)
| Wat | Repo | Opmerking |
|---|---|---|
| fm1-emu (MIT) | joakimeriksson/fm1-emu | Draait firmwares onveranderd in de browser (240×240, .fwsc, pi32v2 via AArch64/WASM). **Test hier je firmware vóór je hardware aanraakt.** |
| fm1-emulator (Rust) ⚠ | simonjohansson/fm1-emulator | Alternatieve emulator. |
| RemoteFM1 ⚠ | Quixotic7/RemoteFM1 | Protocol: toetsen MIDI-kanaal 16 (`9F 53+k 100`, k=0..26, toets 0 = F3 = noot 53), knoppen kanaal 15 (`9E b 127`), encoders CC16+e, MASTER CC7/CC39, LED-SysEx cmd 0x11, scherm-tiles cmd 0x12 (RGB565 240×240), header `F0 7D 52 46 …`. |
| fm1-workbench-public ⚠ | thegiantsnail/fm1-workbench-public | Workbench-broncode. |
| Virtual-FM-1 | jbschooley/Virtual-FM-1 | Web-/virtuele FM-1. |
| fm1-relay-studio | Philip-Bos/fm1-relay-studio | Relay-gebaseerde studio. |
| Editors | fm1-editor.com, fm1-utility.pages.dev, stanleygurvich.github.io/RELAY_FM1_EDITOR | Patch/librarian-gedrag, SysEx-voorbeelden. |

## 3. Firmware-hub en eigen firmware
| Wat | Repo | Opmerking |
|---|---|---|
| Hub (~90 firmwares, browser-installers, `fm1_flasher.py`) | genkigenki/fm1-custom-fw (fork van aroum/fm1-custom-fw) | Overzicht van wat er al is; WebMIDI-installer als voorbeeld voor onze Android-route. |
| Index | cicloid/awesome-fm-1 | Startpunt voor alles. |
| Felucca ⚠ | hugelton/Felucca | Heeft `BUILDING.md` met de pi32v2-toolchain. Beste bouwvoorbeeld. |
| SLOOP, X0X, Melodee | (zie awesome-fm-1) | Voorbeeldfirmwares. |
| fm1-nes | Keitark/fm1-nes | `GETTING_STARTED.md` = SDK-integratievoorbeeld. |
| FM-1-RE (WTFPL) | AL-255/FM-1-RE | Reverse-engineering; `docs/io/11-ota-protocol.md` beschrijft OTA. |
| jielie / jl-uboot-tool / ghidra-jieli | kagaimiq/* | JieLi-chiptools (AC791N). |

## 4. Documentatie en herstel
| Wat | Waar |
|---|---|
| SysEx-protocol, factory presets | KingParamount/fm1-factory-presets |
| FM-1 MIDI Guide | m-vave-fm1-midi-guide.up.railway.app (fetch geweigerd: niet gelezen) |
| FM-1 Transporter (RP2040-herstel) | kurogedelic |
| Voice-lezer / firmware-patcher | czietz/fm1-read-voice, czietz/fm1-firmware-patcher |
| Unbricker | MvaveFM1Unbricker |

**Flashen (stand van zaken):** stock-OTA = SysEx over USB-MIDI (M-UPGRADE); normaal VID:PID 4c4a:c755, OTA-modus 4d4a:4155; handshake `F0 00 32 45 00 00 00 40 7F F7`, upgrade-commando `F0 22 24 35 7F F7` (volgens FM-1-RE; niet door ons getest). **Er is geen aangetoond herstel na een mislukte update** — zie `docs/FIRMWARE_ROADMAP.md`.

## 5. iPhone
- Safari op iOS ondersteunt **geen Web MIDI** (caniuse, 2026-12-14); WebUSB evenmin (uit eigen kennis).
- App Store-apps "Web MIDI Browser" (id953846217) en "MIDIWeb Browser" (id6757226617) bestaan; **SysEx-ondersteuning en FM-1-flashen daarin zijn onbevestigd** (app-pagina niet opgehaald).
- Realistische iPhone-routes: (A) eigen native CoreMIDI-app die het OTA-protocol uit fm1_open/FM-1-RE porteert; (B) een WebMIDI-capabele iOS-browser-app + USB-C, na een SysEx-test met een onschuldig bericht. Android: Chrome met WebMIDI/WebUSB is de snelle route.

## 6. Historische patchbron
- Polyphony, oktober 1976, rubriek Patches: https://www.muzines.co.uk/articles/patches/8948 (gelezen 2026-12-14). **Noemt geen synthmodel**; de Choir-patch noemt een "4730"-VCF (geen Moog-naam). Daarom: instellingen HISTORICAL, vertaling naar System 55 = reconstructie.
- Jarre (Bob Moog Foundation) en Karn Evil 9 (Sound On Sound): door de gebruiker genoemd, **geen URL aangeleverd, niet gecontroleerd**.


## 7. Stock V16 and transport evidence (checked 2026-12-17)

- **Stock firmware V16:** M-VAVE's official FM-1 product page lists V16 (2026-10-21) and advertises USB Type-C, BLE-MIDI and 3.5 mm MIDI IN as simultaneously active. Product page: https://www.m-vave.com/product?id=fm-1
- **Manufacturer manual:** https://manuals.plus/m/fed77eccf0549da2237168c69eb42e9a00fb34239d9440cbeae1bbc9143dd9ea.pdf. Section 09 documents standard USB-MIDI, BLE-MIDI, MIDI IN, physical keyboard/arp/sequencer note output, and note/pitch-bend/CC/DX7 voice-bank SysEx input. It does not document panel encoder/button/MASTER MIDI output.
- **Important firmware distinction:** https://github.com/m-vave/fm1_open is the separate FM1 Open V14 firmware line. Its source is not stock V16 and must not be used to assert stock V16 behavior.
- **RemoteFM1:** https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h and https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md define a separate custom-firmware panel protocol (keys ch16 notes 53–79, buttons ch15 notes 0–13, encoders CC16–22 rel64, MASTER CC7/39, optional SysEx LED/screen protocol). These mappings are not presumed to apply to stock V16.
- **BLE-MIDI standard:** MIDI Association specification page https://midi.org/midi-over-bluetooth-low-energy-ble-midi. Standard GATT service and characteristic UUIDs are documented by Android's MIDI service source: service `03B80E5A-EDE8-4B33-A751-6CE34EC4C700`, characteristic `7772E5DB-3868-4112-A1A9-F2669D106BF3`. A physical FM-1 advertisement still needs to be captured to confirm its actual service.
- **Web MIDI:** MDN https://developer.mozilla.org/en-US/docs/Web/API/Web_MIDI_API and browser support https://caniuse.com/midi. The API requires a secure context and permission; Safari on iOS is unsupported. Web MIDI does not expose a reliable transport-kind field, so USB/BLE labels derived from port names are hints only.

No stock V16 panel-event capture or USB/BLE test has been performed on the owner's physical FM-1. See `docs/FM1_MIDI_TWOWAY_BLE.md` for the transport matrix and test protocol.


### Stock V16 MIDI control addendum

- M-VAVE official FM-1 V16 release notes (2026-10-21): https://forum.m-vave.com/topic/23. The release notes document external FX control on Effect Ch via CC70–93; CC1/2/4 modulation; CC7 master volume; CC11 expression; CC121 expression reset; and external keyboard LED control using Note On/Off notes 0–26 on Effect Ch. The notes explicitly state these LED messages do not trigger the synth.
- This is inbound control of the stock FM-1, not evidence that the physical encoders or buttons transmit MIDI. M55 Pocket's optional key-LED mirror is ordinary MIDI, not RemoteFM1 SysEx.
