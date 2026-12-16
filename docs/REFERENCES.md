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
