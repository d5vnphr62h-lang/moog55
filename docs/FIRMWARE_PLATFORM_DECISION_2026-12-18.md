# M55 Pocket — FM-1 firmware platform decision

**Date:** 2026-12-18  
**Decision status:** selected for the first prototype; not yet hardware-validated.

## Selected base

Use [charlesvestal/fm1-base](https://github.com/charlesvestal/fm1-base) at the immutable commit:

`aa9042691c1a51c9c0360a708e9f94196cbd4e8b`

This is a pinned baseline, not a moving `main` dependency. The base is beta, so changes to its platform ABI require review before updating the pin.

## Why this base

The platform contract maps cleanly to the first M55 firmware:

- `app_render(int32_t *lr, uint32_t n, uint32_t master_q12)`: 256-frame stereo 24-bit render blocks at 44.1 kHz.
- `app_input_only()`: main-loop input polling between UI frames.
- `plat_midi_in()`: USB, BLE and TRS input with source-port identity.
- `plat_midi_send()`: USB and BLE output.
- Physical controls: 27 keys, 14 buttons, seven encoders, MASTER and LEDs.
- 240×240 display, settings storage, host simulator, browser emulator, firmware package and USB update path.
- USB audio input and output are platform options; USB audio input captures the FM-1's master output.

The template and host simulator provide a practical route to test the app before a device build.

## Licence boundary

| Component | Status | Decision |
|---|---|---|
| fm1-base files | MPL-2.0, file-level | Use as pinned platform dependency; changes to its files remain MPL-2.0 |
| felucca-bsp submodule | MPL-2.0 | Use only through the pinned fm1-base dependency; preserve its notices |
| M55 `engine-c/` | Project source; root repository licence still needs explicit confirmation | Keep canonical source in this repository; do not silently relabel it |
| fm1-base JieLi Bluetooth libraries | Separate binary components | Not selected for this prototype; no need to link them |
| fm1-base own BLE stack | MPL-2.0 (Optimist-derived files in the pinned base) | Selected for BLE-MIDI; avoids linking JieLi Bluetooth binaries and Felucca GPL code. Pairing UI is deferred; iOS/macOS can connect without a pairing prompt. |
| Dinghy / `mvave-fm1-diy` | GPL-3.0-only, based on Felucca/SLOOP | Reference only; no code copied |
| Official `m-vave/fm1_open` V14 | GPLv3 application source with SDK linking exception; proprietary engine binary | Reference only for this first port; no code copied |

The platform selection is not permission to copy GPL-3.0-only Felucca firmware, Dinghy, RemoteFM1 or FM1 Open implementation files into the M55 core. Protocol and API behaviour may be studied separately from implementation code.

## First renderer slice

Only these canonical M55 files are synchronized into the firmware app's generated `dsp/` directory:

- `engine-c/m55_dsp.c`
- `engine-c/m55_dsp.h`
- `engine-c/modules/m55_902.c` and `.h`
- `engine-c/modules/m55_984.c` and `.h`

The 911 helper is not called by the current production renderer and is excluded from this first slice.

The FM-1 target uses a float-only FPU and the platform does not link libm. The app therefore force-includes `target_math.h`, which maps the M55 float-math calls to fm1-base's tested `fastmath.h`. Host and target use the same math implementation. This compatibility layer must be checked by the host build and target link; it is not a claim of measured hardware performance.

## Concurrency and MIDI ownership

- `app_input_only()` is the sole producer of the M55 SPSC event and patch queues.
- `app_render()` is the sole consumer.
- Host builds use C11 atomics. The PI32v2 build uses aligned 32-bit volatile indices with compiler barriers because the pinned target runtime does not provide the required C11 atomic helper routines. This is valid only for the documented single-core main-loop/interrupt SPSC arrangement; `cpu2 = false` is explicit. Do not add a second producer or enable CPU2 without replacing this queue implementation.
- The shared panic flag is handed between the main loop and audio interrupt under `plat_lock`; fm1-base documents this lock as nestable and safe when interrupts are already off, including inside `app_render`.
- The physical keyboard and USB/BLE/TRS MIDI sources are normalized before entering the engine.
- Ownership is tracked per source, MIDI channel and note. A Note On reaches the engine only when the first source acquires that pitch. A Note Off reaches the engine only when the final source releases it.
- Repeated Note On from the same source/channel/note while already held is treated as duplicate input, not a retrigger.
- If the bounded queue refuses a Note Off, an audio-thread release-all fallback is requested.

## Build gates

1. `firmware/build.sh --host`: compile the app and canonical M55 renderer with the pinned fm1-base host simulator.
2. Run `firmware/app/tests/basic.txt`: key input, MIDI input, overlapping source ownership, release and preset selection.
3. Build the target `.fwsc` using the pinned JieLi toolchain and AC79 SDK.
4. Inspect the target build report: RAM/flash, render budget, stack and linker checks.
5. Verify the exact FM-1 hardware revision, backup and recovery route.
6. Only then request explicit owner approval to flash.

No firmware has been flashed and no GarageBand iPhone path has been physically validated by this work.
