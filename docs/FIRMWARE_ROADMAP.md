# Firmware-roadmap (bijgewerkt 2026-12-15)

**Status: niets hiervan is op echte FM-1-hardware gedaan of getest.** Alles hieronder is plan of onderzoek.

## Feiten (bron: handleiding en repo's, zie `REFERENCES.md`)
- SoC JieLi **AC791N** (WL82), twee pi32v2-kernen, klok ≈ 240 MHz (reverse-engineered, fm1-emu). Flash XIP op 0x02000000. **RAM- en flashgrootte niet gedocumenteerd.**
- Scherm **240×240** (handleiding + fm1-emu bevestigen; de oude "onzeker" is vervallen). Engine van de fabrieksfirmware = Dexed/msfa-afgeleide 6-operator FM, **12 stemmen**.
- 27 toetsen (F3–G5), USB-C, MIDI-in 3,5 mm, BLE-MIDI, accu 2000 mAh.
- De officiële SDK (`m-vave/fm1_open`) bouwt **dezelfde C-code** als WASM (web-preview) en als pi32v2-firmware (`FM1_OFFICIAL_OPEN.fwsc`). Toolchain: Jieli PI32v2 clang 4.0.1 (`FM1_PI32_TOOLCHAIN`), WASI SDK 27 voor web; build is Windows-gericht (`build.bat --web | --package`). **Nog niet lokaal geprobeerd.**

## Aanpak: één C-codebase, adapteren
1. **Patchformaat en model zijn al bruikbaar**: `patches/*.json` + `web/model.js` beschrijven modules, kabels, parameters. De engine is C11 (`dsp-c/m55_dsp.c`). De JS-engine heeft extra's (glide, mix, noiseMix, LFO-golf/PMD/AMD, bend) die **nog niet in C zitten**; port die eerst naar C met dezelfde parity-test (`tests/parity.js`).
2. Pas de C-fixes toe (`review/m55_dsp_fixes.patch`) — H1 (C++-header), H2 (filterverzadiging bij lage samplerate), M1 (voice-steal), M2 (klik).
3. Hang `m55_dsp` achter de SDK-API (voice-callback, audio-buffer, toetsen/encoders) en bouw eerst de **WASM-variant** → draai in de web-workbench of in fm1-emu. Dat is de hardware-vrije test.
4. Meet CPU in de emulator als indicatie (**geen** bewijs voor hardware). De C-engine kost 14,6 % van één host-core bij 8 stemmen (6,8× realtime, gemeten op x86); op een ~240 MHz-kern zonder bekende FPU is dat vrijwel zeker te zwaar → LUT/fixed-point, minder stemmen.
5. Scherm: render het diagram uit `web/lcd.js`-logica opnieuw in C (RGB565, 240×240); de routelogica is eenvoudig geometrie.
6. Pas dán een opoffer-FM-1: eerst flash-dump, herstelroute klaar (FM-1 Transporter RP2040, jl-uboot-tool, MvaveFM1Unbricker). **Er is geen aangetoond herstel na een mislukte OTA.**

## Flashen vanaf een telefoon
| Route | Stand van zaken |
|---|---|
| Android + Chrome (WebMIDI/WebUSB) | Bestaat al in community-installers (fm1-custom-fw hub). Snelste route. |
| iPhone: Safari | **Kan niet**: geen Web MIDI (caniuse), geen WebUSB. |
| iPhone: WebMIDI-browser-app (App Store) | Bestaan; **SysEx en flashen onbevestigd** → test eerst met een onschuldig SysEx-bericht. |
| iPhone: eigen native CoreMIDI-app | Betrouwbaarste; vereist Apple-ontwikkelaarsaccount; protocol porten uit fm1_open / FM-1-RE. |

## Fasen
P0 patch- en weblaag (✔ v0.5) · P1 C-engine bijwerken + parity · P2 SDK-WASM-build in workbench/fm1-emu · P3 scherm/UI in C · P4 CPU-optimalisatie · P5 hardware (opoffer-toestel) · P6 telefoon-installer.

## Harde regels
27 toetsen = pianotoetsen · scherm 240×240 · geen SD · geen hardwareclaims zonder target-build + hardwaretest · altijd onderscheid uitgevoerd/gelezen.

## Open vragen
FM-1-variant van de eigenaar (flashchip)? RAM/flash-budget? Mag de patchbibliotheek de 128 FM-presets vervangen of moet ze ernaast bestaan (flash-ruimte)? Licentie: `fm1_open` is GPL-3.0 — onze firmware wordt dan ook GPL.
