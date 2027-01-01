# M55 Pocket — first flashable FM-1 firmware plan

Updated: 2026-12-18

## Product decision

The webplayer interface is frozen as the reference design. Do not redesign, reposition, recolour or otherwise churn its controls. Future changes to the webplayer are limited to substantive synthesizer work: module behaviour, signal routing, DSP correctness and patch data.

The next product milestone is a **first flashable M55 firmware for the physical M-VAVE FM-1**. The first release is a practical instrument for owner testing, not feature parity with the complete webplayer.

## User acceptance target

The owner should be able to:

1. Install a project-built firmware image on an FM-1, with a verified backup and recovery path.
2. Play the M55 sound engine from the FM-1's physical 27-key keyboard.
3. Receive MIDI notes over USB and BLE, with no doubled notes when both transports are connected.
4. Hear the M55 engine from the FM-1's own audio output.
5. Connect the FM-1 to an iPhone and use it in a GarageBand workflow.

The GarageBand requirement has two distinct implementation routes:

- **FM-1 standalone sound source:** the M55 engine runs on FM-1; USB audio routing must be tested to determine whether GarageBand can record the FM-1 as an external audio input.
- **M55 as a GarageBand instrument:** build a separate iOS AUv3 instrument extension that shares the portable M55 C DSP. GarageBand for iPhone hosts AUv3; FM-1 can act as its USB/BLE MIDI controller. A firmware image is not itself an iOS Audio Unit.

Do not describe these routes as interchangeable. AUv3 is a parallel deliverable after the embedded DSP interface is stable; it must not block the first FM-1 firmware.

## Verified SDK entry point and constraints

The current public M-VAVE FM1 Open V14 repository documents:

- Windows x64 build environment.
- JieLi Windows toolchain 2.5.3, including PI32v2 clang 4.0.1.
- Firmware-only local build command:
  `./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:\\JL\\pi32'`
- The source + SDK kit checks 22 toolchain files against `sdk/manifest.json`.
- Firmware package build uses the matching source archive and `FM1_SOURCE_URL`; do not use a moving GitHub `tree/main` URL as a distribution source archive.
- M-VAVE application sources are GPLv3 with an FM1 SDK linking exception. The proprietary engine archive has a separate FM1-device-only binary grant; third-party terms remain applicable.

Primary upstream: https://github.com/m-vave/fm1_open

### Pinned baseline package

The public V14 release currently exposes this matching development kit:

- Archive: https://github.com/m-vave/fm1_open/releases/download/V14/FM1-Open-V14-Development-Kit.zip
- Release tag / source commit: V14 / 4d266850f8a46bd5154a0d495c1f60317156c9f7
- Archive size: 1,751,387 bytes
- Published SHA-256: `6324230590b8e332bc544128abd7b919a2efd5982db60ea9a11663d4ea820344`

Verify the downloaded archive against the published digest before extracting or building. Use the complete matching source + SDK kit; do not combine it with a different SDK/toolchain package.

### Audio integration finding

In upstream `app/board/audio.c`, the FM-1 audio interrupt calls:

```c
fm1_engine_render(rendered, FM1_BLOCK_FRAMES)
fm1_output_mix(rendered)
```

The comment explicitly says the library renders the instrument and the application mixes external audio. This is the first concrete integration point to investigate for the M55 renderer. The existing upstream `app/instrument.h` describes the official multi-source instrument API; it is not evidence of a documented arbitrary third-party DSP plug-in ABI.

The M55 integration must therefore prove how the custom renderer can be called from the real-time audio path without breaking the board audio DMA, USB/Bluetooth audio, MIDI, control task, or update/recovery functions. Do not assume the historical 44.1 kHz / 128-frame target until the current SDK headers and runtime constants confirm it.

### Initial M55 C target-port audit

A static inspection of the current main-branch C sources found:

- `engine-c/m55_dsp.c` uses `powf`, `sinf`, `expf`, `tanf`, `tanhf` and `sqrtf`. Confirm that the pinned PI32v2 toolchain links these symbols, then benchmark them in the audio path before deciding which need approximation or lookup tables.
- `engine-c/modules/m55_911.c` accumulates contour time in `double`. Evaluate replacing this with bounded `float` or fixed-point state if the target cost or ABI requires it; preserve contour timing and parity tests.
- The inspected DSP/module source files do not call `malloc`, `calloc`, `realloc`, `free`, `printf` or file I/O. This is a useful starting point for real-time integration, not proof that the full linked application is allocation-free.
- The 902 and 984 module helpers are small scalar functions; 911 is a standalone contour primitive. Production renderer wiring and EG-A/EG-B routing still need review against the active integration branch before porting.

Do not optimize from x86 host percentages alone. First obtain a target build and a measured per-block deadline on the actual PI32v2 runtime.

## MVP scope — deliberately narrow

### Include in first firmware

- M55 C DSP renderer integrated into the FM-1 audio callback.
- A conservative initial voice budget chosen from measurements on the PI32v2 target; do not assume eight voices until worst-case CPU and RAM tests pass.
- Core sound path: oscillators, mixer, noise, 904A-style ladder filter, VCA and envelope.
- A minimal set of stable factory patches drawn from the existing M55 patch definitions.
- Physical 27-key keyboard note-on/note-off and reliable voice release.
- USB MIDI and BLE MIDI input, with channel-aware ownership and duplicate suppression.
- Essential physical controls only: master level, patch selection and a safe panic/release action.
- Native 240×240 display feedback sufficient to identify the selected patch and operating state.
- Audio output through the FM-1's normal output path.
- Reproducible firmware-only build and a packaged install candidate.

### Defer until after owner testing

- Full 12+4 patch editing and persistent user-save adapter.
- Full patchgraph editor and virtual cable editing on device.
- Complete ARP, Pattern Sequencer and Moog 960 port.
- 904B, 914 and unsupported module buses.
- Advanced effects and full webplayer feature parity.
- iOS AUv3 implementation (parallel follow-up once DSP API stabilizes).

The agreed patchbank policy remains 12 protected factory patches + 4 user slots, with M55 INIT as a separate working buffer. The MVP may initially expose a smaller read-only subset, but must not redefine or corrupt that storage contract.

## Work packages and acceptance gates

### F0 — Reproducible upstream SDK baseline

- Obtain the matching official Source + SDK archive for the current FM1 Open release.
- Install the matching JieLi 2.5.3 / PI32v2 clang 4.0.1 toolchain on Windows x64.
- Build the unmodified firmware with the documented FirmwareOnly command.
- Record archive URL, source commit, manifest result, toolchain hash, build logs and output hash.
- Confirm the stock recovery image and the exact recovery procedure for the owner's hardware revision.

**Gate:** an unmodified official baseline builds reproducibly. No M55 code yet.

### F1 — Board/audio/MIDI adapter

- Identify exact SDK audio rate, frame count, sample format, DMA ownership and interrupt budget from headers and source.
- Define a narrow platform adapter for audio render, MIDI events, physical keys, encoders, display and nonvolatile storage.
- Establish whether the custom M55 renderer can replace or coexist with `fm1_engine_render`; document all required symbols and licensing implications.
- Keep audio rendering allocation-free and bounded; no filesystem, UI, logging or blocking work in the audio interrupt.
- Preserve USB/BLE MIDI input and output behaviour.

**Gate:** a minimal test oscillator renders through the FM-1 audio path with stable timing and no DMA underruns.

### F2 — M55 renderer on target

- Port/link the existing C engine and only the required module primitives.
- Resolve target math functions (`tanhf`, `expf`, `powf`, `tanf`, `sinf`) or replace them with measured target-safe implementations.
- Measure worst-case render time and RAM for every supported voice and modulation path.
- Run deterministic C regression/parity tests on host and target.
- Add clipping, denormal, note-stuck and voice-steal tests.

**Gate:** a stable M55 tone and envelope render on physical FM-1, with documented CPU headroom and no audible dropouts during a sustained test.

### F3 — Minimum playable instrument

- Map the 27 physical keys to MIDI note events and reliable release.
- Verify USB MIDI and BLE MIDI independently, then together; prevent duplicate note-ons and cross-transport stuck notes.
- Add essential panel feedback and patch selection without changing the webplayer UI.
- Verify audio through the FM-1's own output.

**Gate:** owner can play and evaluate the instrument on the physical FM-1.

### F4 — GarageBand workflow

- Test FM-1 USB audio enumeration and direction on iPhone/GarageBand. Confirm whether GarageBand can record the FM-1's M55 output as an external audio source.
- Separately prototype an iOS AUv3 instrument using the same portable M55 DSP. GarageBand for iPhone supports Audio Unit Extensions.
- Test FM-1 as a USB/BLE MIDI controller for the AUv3 instrument.
- Document latency, sample rate, channel routing and whether simultaneous USB MIDI + USB audio works reliably on iPhone.

**Gate:** at least one clearly documented GarageBand workflow works end-to-end. Preferably both standalone audio recording and AUv3 instrument use.

### F5 — Safe release candidate

- Verify backup of the owner's current firmware/data and a tested recovery route before flashing.
- Produce a versioned `.fwsc` package with source, licenses, manifest, build logs and SHA-256.
- Verify update identity and compatibility with the exact FM-1 hardware revision.
- Flash only after the owner explicitly approves the physical installation.

**Gate:** recoverable, reproducible, owner-approved first firmware release.

## iPhone/browser priority

For the existing webplayer and its MIDI connection tests, priorities are:

1. iPhone — Chrome on iOS.
2. Desktop — Chrome.
3. Android — Chrome.
4. iPad — secondary compatibility.

User-agent detection is only a platform/browser hint. Runtime Web MIDI support must be detected from the actual browser API and proven by device tests. Do not claim iPhone Chrome Web MIDI support based on UA detection or native iOS CoreMIDI tests.

## Safety and scope rules

- No redesign or layout churn in the webplayer.
- No physical flashing before backup and recovery are proven and the owner explicitly approves.
- No unsupported claim of hardware success from host CI or emulator results.
- No assumption that the stock firmware's proprietary synth engine is replaceable through a public plug-in ABI.
- Keep the 12+4 patch policy and separate INIT working buffer.
- Preserve license notices and review the M-VAVE SDK linking exception, proprietary FM1-only engine grant, and all third-party terms before distribution.

## Current status (2026-12-18)

- Webplayer UI: frozen by product decision.
- M55 host C engine and tests: existing; target build not yet demonstrated.
- M-VAVE SDK: source and current build instructions inspected; local reproducible build not yet demonstrated in this environment.
- Audio integration point: identified in upstream `app/board/audio.c`; custom renderer integration not yet implemented.
- Physical FM-1 M55 firmware: not built or flashed.
- GarageBand AUv3: separate architecture path identified; no AUv3 app exists yet.


## Platform decision — 2026-12-18

The preferred first hardware target is now **fm1-base**, pinned to
`charlesvestal/fm1-base@aa9042691c1a51c9c0360a708e9f94196cbd4e8b`.

Reasons:
- Its app/platform boundary is narrow: `app_render` receives 256-frame stereo 24-bit blocks at 44.1 kHz; `app_input_only` is the main-loop input path; the app can use the physical 27 keys, 14 buttons, seven encoders, MASTER, LEDs, 240×240 display and internal settings storage.
- The platform already provides USB-MIDI IN/OUT, TRS MIDI IN, optional BLE-MIDI, and USB audio input/output. USB audio input is the FM-1's rendered master output and is documented as recordable by a computer/phone over USB.
- The same app can be built for the device, host simulator and browser emulator. Host tests can therefore exercise note ownership and DSP integration before a hardware build.
- The project documents MPL-2.0 file-level licensing. Its `felucca-bsp` submodule is MPL-2.0; an app built on fm1-base may use its own licence. The default JieLi Bluetooth libraries are separate binary components; the optional own Bluetooth stack is a distinct implementation choice.
- The base is still beta and `include/plat.h` may change. Pin the exact commit and update it only after an explicit API/ABI review.

**Rejected as the M55 code base:** `Wesleyx88/mvave-fm1-diy` / Dinghy is explicitly GPL-3.0-only and derives from Felucca/SLOOP. It is a useful implementation reference, but not a clean licensing base for this project. Do not copy its app, HAL, update or audio code.

**Not selected for the first M55 port:** official `m-vave/fm1_open` V14. It remains a useful SDK/audio-path reference, but its GPLv3 application source, SDK linking exception and proprietary engine binary make the distribution boundary more complicated than the MPL-2.0 fm1-base route.

### First port constraints

- Compile only `engine-c/m55_dsp.c`, `engine-c/modules/m55_902.c` and `engine-c/modules/m55_984.c` in the first renderer slice. The 911 contour helper is not wired into the production M55 renderer and is excluded for now.
- The FM-1 is 44.1 kHz with 256 frames per render block (about 5.8 ms). Keep the render path allocation-free and bounded.
- The FM-1 PI32v2 FPU is float-only and the platform build does not link libm. The firmware app supplies a target-math prefix mapping the M55 float math calls to fm1-base's tested `fastmath.h`; host and device builds use the same math implementation.
- Start with a conservative mono voice limit. Raise polyphony only after measuring worst-case target render time and CPU headroom on the physical FM-1.
- MIDI input is polled on the platform main-loop input path and is the sole producer of the M55 SPSC event and patch queues. The audio callback is their sole consumer. Host builds use C11 atomics; the PI32v2 build uses aligned 32-bit volatile indices plus compiler barriers under an explicit single-core constraint (`cpu2 = false`). The panic flag uses fm1-base's nestable interrupt lock.
- Track note ownership by source/port/channel/note plus the local key source. Emit an engine Note On only on the first owner and Note Off only after the final owner releases. If the bounded event queue cannot accept a Note Off, request an audio-thread panic/release rather than silently leaving a voice gated.
- USB audio, USB MIDI and BLE-MIDI remain separate transports and are validated separately before combined use.

### Current implementation status

The first app scaffold is in `firmware/app/`. The source synchronizer copies the canonical `engine-c/` files into the app's generated DSP directory at build time; those copies are ignored by Git and are not an independent source of truth. The pinned fm1-base host build and scripted note-ownership/preset tests passed in GitHub Actions run [50326404081](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50326404081). Its 0.6% render figure is host-CPU-only and is not a target performance claim. A device `.fwsc` is not accepted as flash-ready until the pinned target toolchain build, package hash, memory/render-budget review, backup and recovery checks all pass.
