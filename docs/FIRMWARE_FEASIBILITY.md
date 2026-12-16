# Firmware-haalbaarheid na lezen van de SDK en de emulator (2026-12-16)
Bronnen, 🔵 = gelezen, niets gebouwd of gedraaid: `m-vave/fm1_open` (V14, shallow clone) en `joakimeriksson/fm1-emu`. Build en hardware zijn niet gedaan.

## Wat de SDK zegt
- **Audio:** vast formaat, 44 100 Hz, blokken van 128 frames, stereo (`sdk/include/fm1_block.h`). M55 draait nu op 48 kHz/WebAudio; de C-engine neemt de samplerate als parameter, maar het filter (D1/D5) is voor 22,05–96 kHz getest, 44,1 kHz is gedekt.
- **Float is toegestaan:** de eigen synth in `third_party/synth` gebruikt `float`, met eigen `dsp_exp2`/`dsp_sin` in plaats van libm. M55 gebruikt `tanh`, `exp`, `pow`, `tan` → vervangen door benaderingen of tabellen.
- **Code in RAM:** tijdkritische functies krijgen `FM1_DSP_CODE`; audio-ISR en control-task zijn gescheiden, geen blokkerende of opslag-aanroepen in MIDI/SysEx-callbacks (max. 1024 byte SysEx).
- **Bestaande infrastructuur:** 8 sporen, 64 stappen, 8 stemmen per bron, bronnen DX7/303/808/PSG/Pluck/Sample; sequencer-opties met chord-, gate-, kans- en tie-bits; MIDI via DIN, USB, BLE (in én uit); updateprotocol en herstelfirmware (`FM-1_015.fwsc`, Apache-2.0).
- **Build:** alleen Windows x64 met JieLi-toolchain 2.5.3 (PI32v2 clang 4.0.1), manifest-controle op 22 bestanden. De engine zelf is een binaire SDK (`libfm1_engine.a`) met aparte voorwaarden; APP-code is GPLv3 met linking-uitzondering.
- **Web/WASM:** dezelfde C-bronnen bouwen met WASI SDK 27 naar een browser-preview.

## Wat de emulator toevoegt
- Draait community-firmwares ongewijzigd in browser/desktop/DAW; geheugenmodel met **1 MiB RAM**; `FM1_STRICT` (uitgelijnde toegang, cycli per instructie) en `--bench` die onderlopende audioblokken telt. Dat is de goedkoopste route om een M55-firmware te testen vóór echte hardware. 🔵 Nog niet geprobeerd.
- FM-1 Firmware Hub (thefirmwarehub.com) levert de pakketten; een eigen firmware komt als `.fwsc`.

## Gevolg voor M55
1. **Aanpak:** geen port van de Moog-engine naar de stock-engine, maar een eigen M55-firmware naast de stock (zoals FM-1 SID, een volledig eigen firmware). De stock blijft herstelbaar via de update-tool; het M-VAVE-herstelpad bestaat (OTA-bewijs uit een mislukte flash ontbreekt nog).
2. **Engine-werk vóór de eerste build:** (a) D1–D5 en JS-extra's (glide, mix, noiseMix, EXT, LFO-vorm) naar C met parity; (b) vervang `tanh/exp/pow/tan`; (c) 44,1 kHz/128-blok; (d) CPU-budget meten: op de host 18,7 % van één kern voor 8 stemmen, maar de SoC-snelheid (~240 MHz, 2 kernen) is niet vergelijkbaar → meten met `fm1-live --bench`.
3. **Sequencer:** 16 patronen × 16 stappen en de 960-modus passen op het bestaande SEQ-model (64 stappen, 8 sporen); opslag via projectformaat, niet gelezen hoe.
4. **Licentie:** GPLv3 met uitzondering; bij verspreiding bronarchief + notices bewaren.

## Eerstvolgende stappen (mijn voorstel)
A. Eigen DSP in C opnieuw bouwen met float-benaderingen en testen op de host, B. emulator bouwen en M55 in de emulator draaien (vereist Rust-toolchain; netwerk nodig), C. pas daarna toolchain op Windows door de eigenaar.
