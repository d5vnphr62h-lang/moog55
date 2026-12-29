# Reference Index (Adapt, Do Not Rewrite)

Everything below was **found through search results or retrieved pages on 2026-12-14**. Not all content was read in depth; check licenses yourself in the repository before reusing code. ⚠ = GPL-3.0: derivative code is also GPL.

Note: the FM-1 manufacturer is **M-VAVE** (not "M5"). The official SDK is under `m-vave/fm1_open`.

## 1. Official (M-VAVE)
| What | Where | Use for this project |
|---|---|---|
| SDK + app example `fm1_open` ⚠ GPL-3.0 (SDK binaries are proprietary) | github.com/m-vave/fm1_open (directories: app, sdk, third_party/synth, tools, web) | **Primary firmware route**: the same C code builds as WASM (web preview) and as pi32v2 firmware. Our `dsp-c/m55_dsp.c` is C11 and can be placed behind the SDK API. |
| Workbench / web preview | open.m-vave.com (fm1-workbench) | Firmware preview in the browser, before hardware. |
| FM-1 manual | m.media-amazon.com/images/I/A1WOydif9HL.pdf | Source for all button/display semantics (see `docs/FM1_VS_M55_MAPPING.md`). |
| Downloads | m-vave.com/download (firmware V15 `FM-1.fwsc`) | Recovery firmware. |

## 2. Emulators, Remotes and Editors (Existing Web Players)
| What | Repository | Notes |
|---|---|---|
| fm1-emu (MIT) | joakimeriksson/fm1-emu | Runs firmware unchanged in the browser (240×240, .fwsc, pi32v2 via AArch64/WASM). **Test firmware here before touching hardware.** |
| fm1-emulator (Rust) ⚠ | simonjohansson/fm1-emulator | Alternative emulator. |
| RemoteFM1 ⚠ | Quixotic7/RemoteFM1 | Protocol: keys MIDI channel 16 (`9F 53+k 100`, k=0..26, key 0 = F3 = note 53), buttons channel 15 (`9E b 127`), encoders CC16+e, MASTER CC7/CC39, LED-SysEx cmd 0x11, display tiles cmd 0x12 (RGB565 240×240), header `F0 7D 52 46 …`. |
| fm1-workbench-public ⚠ | thegiantsnail/fm1-workbench-public | Workbench source code. |
| Virtual-FM-1 | jbschooley/Virtual-FM-1 | Web/virtual FM-1. |
| fm1-relay-studio | Philip-Bos/fm1-relay-studio | Relay-based studio. |
| Editors | fm1-editor.com, fm1-utility.pages.dev, stanleygurvich.github.io/RELAY_FM1_EDITOR | Patch/librarian behavior, SysEx examples. |

## 3. Firmware Hub and Custom Firmware
| What | Repository | Notes |
|---|---|---|
| Hub (~90 firmwares, browser installers, `fm1_flasher.py`) | genkigenki/fm1-custom-fw (fork of aroum/fm1-custom-fw) | Overview of existing work; WebMIDI installer as an example for our Android route. |
| Index | cicloid/awesome-fm-1 | Starting point for everything. |
| Felucca ⚠ | hugelton/Felucca | Has `BUILDING.md` with the pi32v2 toolchain. Best build example. |
| SLOOP, X0X, Melodee | (see awesome-fm-1) | Example firmware. |
| fm1-nes | Keitark/fm1-nes | `GETTING_STARTED.md` = SDK integration example. |
| FM-1-RE (WTFPL) | AL-255/FM-1-RE | Reverse engineering; `docs/io/11-ota-protocol.md` describes OTA. |
| jielie / jl-uboot-tool / ghidra-jieli | kagaimiq/* | JieLi chip tools (AC791N). |

## 4. Documentation and Recovery
| What | Where |
|---|---|
| SysEx protocol, factory presets | KingParamount/fm1-factory-presets |
| FM-1 MIDI Guide | m-vave-fm1-midi-guide.up.railway.app (fetch refused: not read) |
| FM-1 Transporter (RP2040 recovery) | kurogedelic |
| Voice reader / firmware patcher | czietz/fm1-read-voice, czietz/fm1-firmware-patcher |
| Unbricker | MvaveFM1Unbricker |

**Flashing (current status):** stock OTA = SysEx over USB-MIDI (M-UPGRADE); normal VID:PID 4c4a:c755, OTA mode 4d4a:4155; handshake `F0 00 32 45 00 00 00 40 7F F7`, upgrade command `F0 22 24 35 7F F7` (according to FM-1-RE; not tested by us). **No recovery after a failed update has been demonstrated** — see `docs/FIRMWARE_ROADMAP.md`.

## 5. iPhone
- Safari on iOS supports **no Web MIDI** (caniuse, 2026-12-14); neither does WebUSB (from existing knowledge).
- App Store apps "Web MIDI Browser" (id953846217) and "MIDIWeb Browser" (id6757226617) exist; **SysEx support and FM-1 flashing are unconfirmed** (app page not retrieved).
- Realistic iPhone routes: (A) custom native CoreMIDI app porting the OTA protocol from fm1_open/FM-1-RE; (B) a WebMIDI-capable iOS browser app + USB-C, after a SysEx test with a harmless message. Android: Chrome with WebMIDI/WebUSB is the fast route.

## 6. Historical Patch Source
- Polyphony, October 1976, Patches section: https://www.muzines.co.uk/articles/patches/8948 (read 2026-12-14). **Does not name a synthesizer model**; the Choir patch names a "4730" VCF (not a Moog name). Therefore: settings are HISTORICAL; mapping to System 55 is a reconstruction.
- Jarre (Bob Moog Foundation) and Karn Evil 9 (Sound On Sound): mentioned by the user, **no URL supplied, not checked**.

## 7. Stock V16 and Transport Evidence (Checked 2026-12-17)

- **Stock firmware V16:** M-VAVE's official FM-1 product page lists V16 (2026-10-21) and advertises USB Type-C, BLE-MIDI and 3.5 mm MIDI IN as simultaneously active. Product page: https://www.m-vave.com/product?id=fm-1
- **Manufacturer manual:** https://manuals.plus/m/fed77eccf0549da2237168c69eb42e9a00fb34239d9440cbeae1bbc9143dd9ea.pdf. Section 09 documents standard USB-MIDI, BLE-MIDI, MIDI IN, physical keyboard/arp/sequencer note output, and note/pitch-bend/CC/DX7 voice-bank SysEx input. It does not document panel encoder/button/MASTER MIDI output.
- **Important firmware distinction:** https://github.com/m-vave/fm1_open is the separate FM1 Open V14 firmware line. Its source is not stock V16 and must not be used to assert stock V16 behavior.
- **RemoteFM1:** https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h and https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md define a separate custom-firmware panel protocol (keys ch16 notes 53–79, buttons ch15 notes 0–13, encoders CC16–22 rel64, MASTER CC7/39, optional SysEx LED/screen protocol). These mappings are not presumed to apply to stock V16.
- **BLE-MIDI standard:** MIDI Association specification page https://midi.org/midi-over-bluetooth-low-energy-ble-midi. Standard GATT service and characteristic UUIDs are documented by Android's MIDI service source: service `03B80E5A-EDE8-4B33-A751-6CE34EC4C700`, characteristic `7772E5DB-3868-4112-A1A9-F2669D106BF3`. A physical FM-1 advertisement still needs to be captured to confirm its actual service.
- **Web MIDI:** MDN https://developer.mozilla.org/en-US/docs/Web/API/Web_MIDI_API and browser support https://caniuse.com/midi. The API requires a secure context and permission; Safari on iOS is unsupported. Web MIDI does not expose a reliable transport-kind field, so USB/BLE labels derived from port names are hints only.

No stock V16 panel-event capture or USB/BLE test has been performed on the owner's physical FM-1. See `docs/FM1_MIDI_TWOWAY_BLE.md` for the transport matrix and test protocol.

### Stock V16 MIDI Control Addendum

- M-VAVE official FM-1 V16 release notes (2026-10-21): https://forum.m-vave.com/topic/23. The release notes document external FX control on Effect Ch via CC70–93; CC1/2/4 modulation; CC7 master volume; CC11 expression; CC121 expression reset; and external keyboard LED control using Note On/Off notes 0–26 on Effect Ch. The notes explicitly state these LED messages do not trigger the synth.
- This is inbound control of the stock FM-1, not evidence that the physical encoders or buttons transmit MIDI. M55 Pocket's optional key-LED mirror is ordinary MIDI, not RemoteFM1 SysEx.
