# Reuse of RemoteFM1 (Quixotic7/RemoteFM1)

Status 2026-12-17. 🔵 = inspected in RemoteFM1 source code (HEAD 3c11686), not tested on hardware. None of this has been tried by us on a physical FM-1.

## What RemoteFM1 Is
FM-1 firmware that sends keys, buttons, encoders and MASTER to a host as ordinary MIDI, and displays host feedback on the LEDs and 240×240 screen. The host runs the actual firmware at full speed: remotefm1.com website, iOS app + AUv3, Android APK, FM1VST (Mac VST3/AU). Firmware is packaged as `.rfm1` (C to WebAssembly via FM1VST core ABI 6, `core-api/fm1core.h`), as a `.fm1web` core or as `.fwsc` in the emulator. An author adds a `RemoteFM1Metadata.json` (card, skin, button and knob labels). See `docs/NATIVE-AUTHORS.md` there.

## Licenses (`LICENSING.md` in RemoteFM1) — Determines What We May Copy
| Component | License | For this project |
|---|---|---|
| `firmware/` (app), `proto/rfm1.h`, portable host core `host/src/{codec,session,panel,screen,tiles_ref,fake}.c` + headers in `host/include/rfm/`, `host/tests/`, `web/site/js/{midi-map,omx27,omx27-views,omx-link}.js` | MPL-2.0 | Reusable file by file (the file remains MPL; the rest of our code does not). |
| Rest of the site, macOS backends, `tools/`, docs | GPL-3.0-only | **Do not copy** unless the owner chooses a license for this repository. |
| JieLi BT libraries; fm1-base (C. Vestal), felucca-bsp | Apache-2.0 binary / MPL-2.0 | Only under their own terms. |

The license for this repository has not yet been chosen (owner decision). Until then: **implement** the protocol from its specification (facts are not protected by copyright); reuse MPL files only while preserving their headers.

## Verified Protocol Facts (🔵, `proto/rfm1.h`, `docs/PROTOCOL.md` §4)
- Keys: `9F/8F 53+k` on channel 16, velocity 100 (individual velocity with TOUCH). Poly aftertouch `AF` only with TOUCH.
- Buttons: channel 15, note = ID: 0 OCT-, 1 OCT+, 2 FX, 3 SEL, 4 ENV, 5 LFO, 6 EDIT, 7 GLO, 8 HOME, 9 SAVE, 10 ARP, 11 SEQ, 12 PLAY, 13 REC.
- **Encoders are relative**: `BE 16+e 64+d` (e = 0..6), never d = 0; values greater than 63 are split. Order per `docs/BUTTON-LABELS.md`: SELECT, ALGORITHM, PRESETS, KNOB 1..4. Whether matrix index e follows exactly this order was not independently inspected: the first hardware test must confirm it.
- MASTER 14-bit: CC 7 (high) + CC 39 (low), `v14 = adc << 4`.
- Host to device (SysEx): `SESSION 0x10`, `LEDS 0x11` (45 B: lit/mid/dim/faint × 11 columns + flags), `TILES 0x12` (frame, flags, rectangles of 16×16 tiles: RAW/FILL/PAL/RLE/COPY). Device replies `FRAME_ACK 0x52` and every 500 ms `PANEL_R 0x53`.
- Transport: USB-MIDI SysEx, USB bulk (WebUSB, approx. 830 KB/s), BLE-MIDI SysEx (approx. 5.5 KB/s), Wi-Fi TCP 7740.

## Implications for Our `web/fm1link.js`
Corrected in this commit: default encoder mode `rel64` (64+d) and order select, algorithm, presets, k1-k4 (previously absolute and presets/algorithm swapped). A test was added. The UI monitor remains configurable for mode and order in case hardware differs.

## Options (Recommendation: A, Then B)
**A. Package M55 as `.rfm1` firmware.** Compile our C engine (`engine-c/`) to WebAssembly, plus FM1VST glue (family `custom` or `fm1base`) and a `RemoteFM1Metadata.json`. M55 then runs in the RemoteFM1 iOS app/AUv3 (also addressing the GarageBand question), Android, web and Mac, with the physical FM-1 as its control surface. Requires: inspect `fm1core.h` from the FM1VST repository (not yet done), engine without libm (task T1 in `COPILOT_TAKEN.md`) and a small ABI adapter. No firmware flash required.
**B. Implement the RemoteFM1 host protocol in our web player.** Send SESSION + LEDS + TILES so the physical FM-1 display and LEDs show our panel. First via USB-MIDI SysEx (Web MIDI with `sysex: true`); iOS Safari has no Web MIDI, so there the route is through the RemoteFM1 app (option A).
**C. Custom standalone firmware (fm1-base/fm1_open).** Only after A/B work and the recovery path (`FM-1_015.fwsc`) has been tested on a physical FM-1. Do not start before that gate.

## Still to Read for A/B
`docs/PROTOCOL.md` §1-3 and §5-10, `web/engine/API.md`, `WEB-PLAN.md`, FM1VST `core-api/fm1core.h` and `core-glue`, `Quixotic7/RemoteFM1FW`.
