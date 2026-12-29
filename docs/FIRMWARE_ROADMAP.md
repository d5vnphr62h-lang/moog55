# Firmware Roadmap (Updated 2026-12-15)

**Status: none of the work below has been performed or tested on physical FM-1 hardware.** Everything below is a plan or research.

## Facts (sources: manual and repositories; see `REFERENCES.md`)
- JieLi **AC791N** SoC (WL82), two pi32v2 cores, clock ≈ 240 MHz (reverse-engineered, fm1-emu). Flash XIP at 0x02000000. **RAM and flash sizes are not documented.**
- Display **240×240** (confirmed by manual + fm1-emu; the old "uncertain" status is obsolete). Factory firmware engine = Dexed/msfa-derived 6-operator FM, **12 voices**.
- 27 keys (F3–G5), USB-C, 3.5 mm MIDI-in, BLE-MIDI, 2000 mAh battery.
- The official SDK (`m-vave/fm1_open`) builds **the same C code** as WASM (web preview) and as pi32v2 firmware (`FM1_OFFICIAL_OPEN.fwsc`). Toolchain: Jieli PI32v2 clang 4.0.1 (`FM1_PI32_TOOLCHAIN`), WASI SDK 27 for web; build is Windows-oriented (`build.bat --web | --package`). **Not yet attempted locally.**

## Approach: One C Codebase, Use Adapters
1. **Patch format and model are already usable:** `patches/*.json` + `web/model.js` describe modules, cables and parameters. The engine is C11 (`dsp-c/m55_dsp.c`). The JS engine has extensions (glide, mix, noiseMix, LFO waveform/PMD/AMD, bend) that are **not yet in C**; port these to C first with the same parity test (`tests/parity.js`).
2. Apply the C fixes (`review/m55_dsp_fixes.patch`) — H1 (C++ header), H2 (filter saturation at low sample rate), M1 (voice stealing), M2 (click).
3. Put `m55_dsp` behind the SDK API (voice callback, audio buffer, keys/encoders) and first build the **WASM variant** → run in the web workbench or fm1-emu. This is the hardware-free test.
4. Measure CPU in the emulator as an indication (**not** hardware proof). The C engine costs 14.6% of one host core for 8 voices (6.8× real time, measured on x86); on a ~240 MHz core without a known FPU this is almost certainly too heavy → LUT/fixed-point, fewer voices.
5. Display: reimplement the diagram from `web/lcd.js` logic in C (RGB565, 240×240); routing logic is straightforward geometry.
6. Only then use a sacrificial FM-1: first make a flash dump and prepare a recovery path (FM-1 Transporter RP2040, jl-uboot-tool, MvaveFM1Unbricker). **No recovery after a failed OTA has been demonstrated.**

## Flashing from a Phone
| Route | Current status |
|---|---|
| Android + Chrome (WebMIDI/WebUSB) | Already available in community installers (fm1-custom-fw hub). Fastest route. |
| iPhone: Safari | **Not possible**: no Web MIDI (caniuse), no WebUSB. |
| iPhone: WebMIDI browser app (App Store) | Apps exist; **SysEx and flashing unconfirmed** → first test with a harmless SysEx message. |
| iPhone: custom native CoreMIDI app | Most reliable; requires Apple developer account; port protocol from fm1_open / FM-1-RE. |

## Phases
P0 patch and web layer (✔ v0.5) · P1 update C engine + parity · P2 SDK-WASM build in workbench/fm1-emu · P3 display/UI in C · P4 CPU optimization · P5 hardware (sacrificial device) · P6 phone installer.

## Hard Rules
27 keys = piano keys · display 240×240 · no SD card · no hardware claims without target build + hardware test · always distinguish executed from inspected.

## Open Questions
Owner's FM-1 variant (flash chip)? RAM/flash budget? May the patch library replace the 128 FM presets or must it coexist with them (flash space)? License: `fm1_open` is GPL-3.0 — our firmware would therefore also be GPL.
