# M55 / RemoteFM1 .rfm1 / AUv3 Feasibility Report

**Audit date:** 2026-12-18  
**Status:** source audit completed for the documented interfaces; no M55 .rfm1 build, real GarageBand host test or owner-device panel test has been performed.  
**Related:** Issue #73; PR #74.

## 1. Executive conclusion

| Question | Finding |
|---|---|
| Can RemoteFM1 run .rfm1 firmware in its iOS app? | **Yes, implemented by RemoteFM1 M7**, according to its iOS plan. |
| Can the same core run inside RemoteFM1's AUv3 instrument? | **Yes, implemented and simulator-tested** for existing cores; the app's AUv3 has host MIDI in, core MIDI out and flash state in fullState. |
| Can current M55 engine be dropped in unchanged? | **No.** It does not implement fm1core ABI 6 and its audio interface is mono float, not stereo int16. |
| Is an adapter technically plausible? | **Yes.** The current C engine has a render function and bounded event queue; a host adapter can translate panel, MIDI, audio and flash/state. |
| Is GarageBand iOS end-to-end proven? | **No.** The RemoteFM1 plan explicitly leaves real GarageBand/AUM host testing open; its fallback MIDI-routing path is reported to work in AUM but not GarageBand. |
| Is the current .rfm1 build chain licence-neutral? | **No.** FM1VST's ABI and WebAssembly shim are GPL-3.0-only; the RemoteFM1 iOS host is GPL-3.0. |
| Is a separate native M55 AUv3 needed immediately? | **No.** First decide the licence route and test the existing RemoteFM1 host. A separate AUv3 is a fallback if GPL integration is unacceptable or host limitations block the route. |

**Recommendation:** do not start a new AUv3 yet and do not port the DSP. First settle the project licence boundary, then build a minimal isolated fm1core adapter prototype against a pinned FM1VST/RemoteFM1 toolchain. Keep native FM-1 firmware as a parallel, independent milestone.

## 2. Exact upstream revisions inspected

| Repository | Main commit inspected | Key source files |
|---|---|---|
| d5vnphr62h-lang/moog55 | 6599fbe2ca55b19b6f9aac30f1c9566a55d63430 | engine-c/m55_dsp.h, engine-c/m55_dsp.c, web/fm1link.js, docs/FM1_MIDI_TWOWAY_BLE.md |
| Quixotic7/RemoteFM1 | 3c11686e7ec671e5f39c6c30eeddf458767f0705 | proto/rfm1.h, firmware/src/rfm_app.c, host/src/panel.c, host/include/rfm/panel.h, LICENSING.md |
| Quixotic7/RemoteFM1IOS | bb83b0aa9cee44ab6167ea6430046566e2a5a3aa | README.md, PLAN.md, cores/fizz/core.cmake, RFMKit |
| Quixotic7/FM1VST | b76c291adecb616d6e66bad3b4e080fc0e947db2 | core-api/fm1core.h, core-glue/common/rfm1_shim.c, cmake/FM1Rfm1.cmake, docs/RFM1-FORMAT.md |

The RemoteFM1 iOS README and PLAN are not perfectly aligned: the README retains a broad “not yet tried” statement, while PLAN records more recent iPhone work (RemoteFM1 Bluetooth, imported .rfm1 cores and USB audio after render-ahead) but still marks a real AUM/GarageBand host test as outstanding. Treat the detailed PLAN as a progress report, not independent proof of our exact M55 chain.

## 3. RFM1 / fm1core ABI contract

### 3.1 Native core descriptor

FM1VST core-api/fm1core.h (SPDX GPL-3.0-only; blob a7c985841260ed8b0897098cd85b2393acd766bf) defines ABI 6 and the exported symbol:

- fm1core_get(uint32_t abi_version) → const fm1core_t *

The descriptor includes:
- stable id/name/version/source URL and licence expression;
- fm1panel_t pointer and physical keymap;
- options, boot_options and init;
- tick(ms), frame(), idle() and audio(stereo int16 buffer, frames);
- MIDI input/output packet hooks;
- shutdown/halted;
- flash_stage, flash image, dirty counter and flash_sync;
- optional parameter map and knob_target/param_epoch;
- credits and third-party notices.

The ABI's threading contract is strict: all entry points and panel reads/writes for one core are called by one thread at a time and in order. The host owns the device clock: tick once per millisecond, frame every 15 ms (and at ms 0), otherwise idle; audio is rendered in 128-frame blocks at 44.1 kHz. No core-owned threads or timers.

### 3.2 Panel data layout

fm1panel_t contains:
- 27-key and 14-button bitmasks, plus tap bitmasks for presses shorter than 1 ms;
- seven relative encoder detent counters and MASTER 0..1023;
- per-key velocity and aftertouch;
- 11×4 LED brightness values and PLAY green LED;
- 240×240 RGB565 LCD framebuffer and write counter;
- button/encoder role maps and readiness state.

This maps cleanly to the user's requirement for the physical FM-1 as the panel. It is not a generic MIDI-only API: it carries direct panel state and a return framebuffer.

### 3.3 .rfm1 wrapper

FM1VST docs/RFM1-FORMAT.md (blob f70bef012278a4d1c2816054c44e2dae987f871b) defines .rfm1 format version 1 as a WebAssembly build of the fm1core ABI. The module exports flat wrappers such as rfm1_get, rfm1_init, rfm1_tick, rfm1_audio, rfm1_midi_in, rfm1_midi_out_take, rfm1_flash_stage and rfm1_flash. The wrappers exist because an interpreter cannot call wasm function-table pointers in the descriptor; the host reads descriptor data and calls flat exports.

The format allows a fixed exported Wasm memory of 1–32 MiB (8 MiB typical), with no memory.grow. Imports are restricted to a small WASI subset. No filesystem, network, randomness or threads. The iOS app runs imported .rfm1 files through wasm3.

### 3.4 Critical limitation: parameter map in .rfm1 v1

The .rfm1 format v1 explicitly says the Tier 2 parameter functions in fm1core_t are not reachable; the host ignores params. Physical panel control still works through fm1panel_t and the core's panel callbacks, but do not assume the .rfm1 host can expose M55's full parameter map as AUv3 parameters or GarageBand automation through that descriptor.

RemoteFM1 AU has its own “Knobs from MIDI” learn/mapping path. That can map incoming host MIDI to panel controls, but the actual GarageBand routing and parameter exposure must be tested separately.

## 4. Mapping the current M55 C engine to fm1core

Current M55 engine header: engine-c/m55_dsp.h (blob 0222781637a15b40de69d75378d94cf869d1abde). Current renderer: engine-c/m55_dsp.c (blob dbe4d3ba3a9c9ae1b3ef4b513b6d07a0112119fa).

| fm1core / FM-1 requirement | Current M55 capability | Adapter work |
|---|---|---|
| init(sample_rate) | m55_engine_init(m55_engine_t *, float) | call at 44100 Hz; initialise defaults and patch bank |
| audio(stereo int16, frames) | m55_engine_render_f32(..., float *mono, frames) | render mono float, convert safely to interleaved stereo int16; clamp and test headroom |
| 128-frame block at 44.1 kHz | renderer accepts arbitrary num_frames | process host blocks without assuming worklet timing; benchmark worst-case 128 frames |
| tick/frame/idle | no device clock/panel lifecycle | add adapter clock and 15 ms frame cadence; keep panel/UI outside DSP render |
| MIDI in/out | m55_engine_push_event accepts NOTE_ON/OFF/PARAM/BEND/EXT; no core MIDI packet API | decode MIDI packets into M55 events; add explicit output policy only if M55 needs MIDI out |
| panel keys/buttons | no fm1panel_t integration | diff key/button bitmasks, convert to note/gate and semantic button actions; preserve velocity and owner tokens |
| encoders / MASTER | no physical panel adapter in engine-c | map panel detents and 0..1023 MASTER to the common M55 control IDs |
| LCD / LEDs | web/lcd.js is browser-side; no C framebuffer adapter | render a 240×240 RGB565 display and 11×4 LED state in the core adapter |
| flash image | current patch bank has 12 factory + 4 user slots plus separate INIT workbuffer in project design; no fm1core flash image adapter | define bounded binary flash schema, versioning, CRC, migration and save/restore |
| params / knob_target | M55 patch/module model exists, but RFM1 v1 ignores Tier 2 params | direct panel control first; AU parameter automation needs a separate tested route |

No direct drop-in exists. A narrow adapter is technically feasible without rewriting the DSP. The highest-risk work is not the audio conversion; it is correct FM-1 panel semantics, LCD rendering, flash persistence, CPU budget and the licensing of the host ABI.

## 5. Audio and performance constraints

- FM1VST ABI: 44,100 Hz, 128 frames, stereo signed 16-bit interleaved output.
- Current M55 C renderer: mono float output and configurable sample rate.
- Required adapter: initialise at 44.1 kHz; render each block; duplicate mono to L/R (or deliberately pan if later required); clamp/convert to int16; avoid allocation, locks, logging and transport I/O in render.
- Current M55 DSP uses math functions including powf, sinf, expf, tanf, tanhf and sqrtf. Wasm3 does not provide SIMD or threads. Compile and benchmark; do not infer performance from the existing ChoralRoot/FIZZ measurements.
- RFM1 fixed memory: 8 MiB typical, max 32 MiB. The M55 engine's actual linked memory, stack, static tables, patch bank and framebuffer must be measured after Emscripten build.
- The FM1VST ABI's one-thread rule differs from a generic multi-thread audio engine. The adapter must serialise tick/frame/idle/audio and must not call engine functions concurrently from MIDI or UI threads. Use bounded queues if a host callback arrives off the core thread.

## 6. RemoteFM1 iOS AUv3 / GarageBand findings

RemoteFM1IOS README and PLAN describe an existing native iOS app plus AUv3 instrument:
- AU host MIDI input is delivered to the core;
- core MIDI output is sent back through the AU MIDI output;
- firmware flash/state is stored in AU fullState;
- instances and standalone app share one physical FM-1 through a lease;
- app/AU include MIDI input selection, Keys from MIDI and MIDI learn for seven encoders, MASTER and fourteen buttons;
- AU can follow host tempo/transport and return audio to its instrument track.

The exact GarageBand limitation is important. RemoteFM1IOS PLAN section 5 says:
- CoreMIDI from inside an AUv3 extension is not confirmed by Apple's documentation;
- fallback A is the standalone app as a bridge through an App Group shared-memory ring;
- fallback B is host MIDI routing from AU MIDI out to FM-1 and FM-1 back to AU MIDI in; the plan says it works in AUM, not GarageBand;
- simulator MIDI endpoints are absent, so whether the extension can see the FM-1 and run a real panel session still needs device validation.

The plan reports some real-iPhone progress for RemoteFM1 Bluetooth, imported .rfm1 cores and USB audio after render-ahead. It does **not** report a real GarageBand/AUM host test of the complete M55-like route. The README's broader “not yet tried” note is stale or less specific; record the documentation discrepancy and validate our own chain.

**Candidate GarageBand chain:**
1. FM-1 runs RemoteFM1 firmware.
2. RemoteFM1 iOS app/AU obtains the physical panel session (direct CoreMIDI in extension if it works; otherwise standalone app bridge).
3. M55 runs as a compatible core in RemoteFM1.
4. GarageBand hosts the RemoteFM1 AUv3, sends host MIDI/transport, receives the core's audio and stores AU state.
5. The physical FM-1 panel controls M55 through RemoteFM1's session, not through an assumption that GarageBand routes every panel event as AU MIDI.

This is promising, not proven. The AUv3's host MIDI learn and physical RemoteFM1 panel session are two different input paths and must be tested independently.

## 7. Audio to the FM-1 speaker

Three routes must be kept separate:

1. **USB audio:** RemoteFM1 PLAN reports clean audio through the FM-1 after render-ahead on the developer's iPhone. This is the preferred candidate for GarageBand audio to the built-in speaker, but simultaneous BLE-MIDI panel control + USB audio on the owner's phone/FM-1 remains unverified.
2. **BLE-MIDI panel + USB audio:** likely a useful split transport, but requires a physical concurrency test for enumeration, clocking, power, dropouts and duplicate MIDI.
3. **RemoteFM1 BLE audio mode:** RemoteFM1 protocol 0.3.6 defines mono IMA ADPCM at 11.025–22.05 kHz with a 40–250 ms playback buffer; screen tiles are disabled during this mode. This is experimental low-bandwidth audio, not a substitute for class-compliant USB audio or a low-latency synth path.

Do not claim any concurrent path until tested on the owner's device.

## 8. File-level licence findings

| Component | Current licence evidence | Implication |
|---|---|---|
| RemoteFM1 proto/rfm1.h | MPL-2.0 SPDX | reusable with MPL file obligations |
| RemoteFM1 firmware/src and portable host/src/panel.c, host/include/rfm/panel.h, portable codec/session/screen | MPL-2.0 per LICENSING.md and SPDX | candidate panel transport code; keep notices and file-level obligations |
| RemoteFM1 docs/PROTOCOL.md and much of its tools/web host | GPL-3.0-only | do not copy into an M55 component without an explicit decision |
| RemoteFM1IOS app and AUv3 source | repository LICENSE is GPL-3.0 | using its app/extension is a GPL dependency |
| FM1VST core-api/fm1core.h | GPL-3.0-only SPDX | native core ABI dependency |
| FM1VST core-glue/common/rfm1_shim.c | GPL-3.0-only SPDX | compiled into .rfm1 by FM1Rfm1.cmake |
| FM1VST cmake/FM1Rfm1.cmake | GPL-3.0-only SPDX | .rfm1 build workflow dependency |
| .rfm1 FIZZ example | package expression MPL-2.0 AND GPL-3.0-only AND MIT AND FTL AND OFL-1.1 | demonstrates the combined dependency set in a published core |
| M55 project | no root LICENSE file found at inspected main; inspected engine-c and web files have no SPDX header | owner must decide/document distribution licence before integrating third-party code |

The MPL RemoteFM1 panel library is separable from the GPL iOS app and FM1VST .rfm1 shim. A standalone web/native control adapter can use the MPL panel components without taking the entire GPL app. But a core built for the existing RemoteFM1 AUv3 currently uses the GPL FM1VST ABI/shim chain. This needs an explicit licence decision. This report is a technical inventory, not legal advice.

## 9. Decision matrix

| Route | Engineering effort | Full FM-1 controls | GarageBand audio/MIDI | Licence risk |
|---|---|---|---|---|
| RemoteFM1 existing AUv3 + M55 .rfm1 | Medium/high adapter and Wasm build | Strongest candidate via RemoteFM1 panel session | AU host exists; real GarageBand panel/MIDI chain untested | High: GPL app + GPL ABI/shim |
| RemoteFM1 existing AUv3 + native M55 core | Medium adapter, native iOS build | Same panel session | AU host exists; real host untested | High: GPL app + GPL core ABI |
| Own M55 iOS AUv3 + MPL RemoteFM1 panel library | High; own Swift/AudioUnit/CoreMIDI bridge | Can be full if native panel bridge works | Own AUv3 can be designed for GarageBand; still requires iPhone test | Lower external-code risk; own project licence must be defined |
| Webplayer desktop/Android + RemoteFM1 | Medium; implement SysEx/session and panel feedback | Full panel protocol possible | Not GarageBand; browser host | MPL panel library can be separated |
| Stock V16 + GarageBand | Low | Keyboard MIDI baseline; encoder/button output not documented | Direct controller input; M55 itself still needs an AUv3/core host | Low external-code integration |
| Native M55 firmware | High; hardware SDK/audio/MIDI/storage | Full native controls and display | FM-1 can separately act as MIDI controller if endpoints are implemented; not itself an AUv3 | M-VAVE SDK and firmware terms need separate audit |

## 10. Next implementation gates

1. **Owner licence decision:** is the M55 distribution allowed to become GPL-3.0-compatible for use of the existing RemoteFM1 AUv3/FM1VST ABI, or must M55 preserve a separate licence boundary? Do not copy GPL code before this is decided.
2. **Minimal adapter prototype:** implement fm1core ABI hooks around the existing C renderer on a private branch, initially no LCD and no flash writes; validate audio conversion and 27-key input with host tests.
3. **Panel prototype:** add one encoder, one button, MASTER and PANEL_R resync; then add the rest of the 14 buttons/seven encoders.
4. **Flash/state:** design a versioned M55 patch-bank image for the host-owned flash, preserving 12 factory + 4 user slots and the separate INIT buffer.
5. **Real host/device:** load the core in RemoteFM1 standalone and AUv3, then GarageBand on an actual iPhone; test physical RemoteFM1 FM-1 panel, host MIDI, USB audio and state restore separately.
6. **Keep native firmware parallel:** do not let the RemoteFM1/AUv3 path block the first standalone flashable M55 firmware.

