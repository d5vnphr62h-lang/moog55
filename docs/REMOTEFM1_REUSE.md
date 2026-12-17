# Hergebruik van RemoteFM1 (Quixotic7/RemoteFM1)

Status 2026-12-17. 🔵 = gelezen in de broncode van RemoteFM1 (HEAD 3c11686), niet op hardware getest. Niets hiervan is door ons op een echte FM-1 uitgeprobeerd.

## Wat RemoteFM1 is
Een firmware voor de FM-1 die toetsen, knoppen, encoders en MASTER als gewone MIDI naar een host stuurt, en op de LEDs en het 240x240-scherm toont wat de host terugstuurt. De host draait de eigenlijke firmware op volle snelheid: website remotefm1.com, iOS-app + AUv3, Android-APK, FM1VST (Mac VST3/AU). Firmwares komen als `.rfm1` (C-code naar WebAssembly via FM1VST core ABI 6, `core-api/fm1core.h`), als `.fm1web`-kern of als `.fwsc` in de emulator. Een auteur voegt een `RemoteFM1Metadata.json` toe (kaart, skin, knop- en knoplabels). Zie `docs/NATIVE-AUTHORS.md` daar.

## Licenties (LICENSING.md van RemoteFM1) - bepalend voor wat we mogen kopiëren
| Deel | Licentie | Voor ons |
|---|---|---|
| `firmware/` (app), `proto/rfm1.h`, `host/src/{codec,session,panel,screen,tiles_ref,fake}.c` + headers in `host/include/rfm/`, `host/tests/`, `web/site/js/{midi-map,omx27,omx27-views,omx-link}.js` | MPL-2.0 | Per bestand herbruikbaar (bestand blijft MPL, onze rest niet). |
| De rest van de site, macOS-backends, `tools/`, docs | GPL-3.0-only | **Niet kopiëren in de MPL-2.0 M55-kern.** Alleen een afzonderlijk GPL-component na aparte beoordeling. |
| JieLi BT-libs; fm1-base (C. Vestal), felucca-bsp | Apache-2.0 binair / MPL-2.0 | Alleen via hun eigen voorwaarden. |
Licentiebesluit 2026-12-17: M55-eigen kerncode valt onder MPL-2.0. De eigenaar heeft deze keuze aan ChatGPT gedelegeerd. Protocol **onafhankelijk implementeren** vanuit de specificatie; alleen expliciet als MPL gemarkeerde RemoteFM1-bestanden van een gepinde geschikte commit overnemen, met behoud van alle upstreamheaders en notices. GPL-3.0-only bestanden blijven buiten de MPL-kern. Zie `docs/LICENSING_POLICY.md` en PR #18: https://github.com/d5vnphr62h-lang/moog55/pull/18.

## Geverifieerde protocolfeiten (🔵, `proto/rfm1.h`, `docs/PROTOCOL.md` §4)
- Toetsen: `9F/8F 53+k` kanaal 16, velocity 100 (eigen velocity met TOUCH). Poly-aftertouch `AF` alleen met TOUCH.
- Knoppen: kanaal 15, noot = id: 0 OCT-, 1 OCT+, 2 FX, 3 SEL, 4 ENV, 5 LFO, 6 EDIT, 7 GLO, 8 HOME, 9 SAVE, 10 ARP, 11 SEQ, 12 PLAY, 13 REC.
- **Encoders zijn relatief**: `BE 16+e 64+d` (e = 0..6), nooit d = 0, meer dan 63 wordt gesplitst. Rolvolgorde volgens `docs/BUTTON-LABELS.md`: SELECT, ALGORITHM, PRESETS, KNOB 1..4. Of matrix-index e precies in die volgorde loopt is niet apart gelezen: eerste hardwaretest moet het bevestigen.
- MASTER 14-bit: CC 7 (hoog) + CC 39 (laag), `v14 = adc << 4`.
- Host naar apparaat (SysEx): `SESSION 0x10`, `LEDS 0x11` (45 B: lit/mid/dim/faint x 11 kolommen + flags), `TILES 0x12` (frame, flags, rechthoeken van 16x16-tegels: RAW/FILL/PAL/RLE/COPY). Apparaat antwoordt `FRAME_ACK 0x52` en elke 500 ms `PANEL_R 0x53`.
- Transport: USB-MIDI SysEx, USB bulk (WebUSB, ca. 830 KB/s), BLE-MIDI SysEx (ca. 5,5 KB/s), Wi-Fi TCP 7740.

## Gevolg voor onze `web/fm1link.js`
Gecorrigeerd in deze commit: standaard encodermodus `rel64` (64+d) en volgorde select, algorithm, presets, k1-k4 (voorheen abs en presets/algorithm omgewisseld). Test toegevoegd. De monitor in de UI blijft de modus en volgorde omschakelbaar, voor het geval hardware afwijkt.

## Opties (aanbeveling: A, daarna B)
**A. M55 als `.rfm1`-firmware verpakken.** Onze C-engine (`engine-c/`) naar WebAssembly, plus FM1VST-glue (familie `custom` of `fm1base`) en een `RemoteFM1Metadata.json`. Dan draait M55 in de RemoteFM1-iOS-app/AUv3 (beantwoordt ook de GarageBand-vraag), Android, web en Mac, met de echte FM-1 als paneel. Vereist: `fm1core.h` uit de FM1VST-repo lezen (nog niet gedaan), engine zonder libm (taak T1 in `COPILOT_TAKEN.md`) en een kleine ABI-adapter. Geen firmware flashen nodig.
**B. RemoteFM1-hostprotocol in onze webspeler.** Sessie + LEDS + TILES sturen, zodat het echte FM-1-scherm en de LEDs ons paneel tonen. Eerst via USB-MIDI SysEx (Web MIDI met `sysex: true`); iOS Safari heeft geen Web MIDI, dus daar loopt het via de RemoteFM1-app (optie A).
**C. Eigen standalone firmware (fm1-base/fm1_open).** Pas nadat A/B werken en het herstelpad (`FM-1_015.fwsc`) op een echte FM-1 getest is. Niet starten voor die poort.

## Nog te lezen voor A/B
`docs/PROTOCOL.md` §1-3 en §5-10, `web/engine/API.md`, `WEB-PLAN.md`, FM1VST `core-api/fm1core.h` en `core-glue`, `Quixotic7/RemoteFM1FW`.
