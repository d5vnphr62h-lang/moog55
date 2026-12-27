# FM-1 hardware capacity audit — M55 candidate

**Audit baseline:** 2026-12-27  
**Repository:** `d5vnphr62h-lang/moog55`  
**Branch:** `claude/m55-fw-candidate-2026-12-27`  
**Exact HEAD reviewed:** `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f`  
**Status:** Source/documentation audit. Not hardware-validated.

## Purpose

Record the hardware limits relevant to the M55 Pocket firmware and define what evidence is still required before increasing polyphony, enabling stereo operation in presets, or expanding effects. This document does not approve firmware changes.

## Hardware facts and constraints

The FM-1 Developers' Wiki describes the FM-1 as an AC791N / WL82-family platform with a 32-bit PI32v2 CPU, two cores, a single-precision hardware FPU, approximately 512 KiB of internal SRAM available in the documented firmware memory window, and 1 MiB SPI NOR flash. There is no external RAM in the documented memory map. The hardware has a 240×240 display, 27 musical keys, 14 buttons and seven quadrature encoders. Audio output is stereo over ALNK0/I2S with DMA.

References:
- Hardware overview: https://fm1-dev.github.io/wiki/Hardware-Overview.html
- Memory map: https://fm1-dev.github.io/wiki/Memory-Map.html
- Audio output: https://fm1-dev.github.io/wiki/Audio-Output.html
- Performance: https://fm1-dev.github.io/wiki/Performance.html
- Second core: https://fm1-dev.github.io/wiki/Second-Core.html

The wiki reports device/bootloader clock variation (including 320 MHz and 360 MHz observations). These values must not be treated as a guaranteed clock for every unit. The selected M55 platform is pinned to fm1-base; its actual clock and audio callback configuration must be verified from the pinned runtime and measured on the target device.

## Audio deadline and CPU headroom

The M55 firmware source describes 44.1 kHz / 256-frame render blocks. At 44.1 kHz, 256 frames correspond to approximately 5.805 ms. Other FM-1 firmware stacks use 128-frame halves (approximately 2.90 ms). Do not transfer a timing budget between stacks without confirming the actual DMA period used by this exact fm1-base build.

The community performance notes warn that peak render cost, not average CPU load, causes audio dropouts. Serial DSP stages such as ladder filters and feedback effects are expensive. Published measurements on another FM-1 firmware/device show that moving hot code from flash/XIP to SRAM can reduce peak block time materially. These are useful platform findings, not M55 benchmark results.

**Required M55 target measurements:**
1. Confirm actual CPU clock, sample rate, frame count and DMA deadline on the candidate runtime.
2. Instrument each audio block with a high-resolution timer; retain worst-case and high-percentile block times over sustained runs.
3. Count underruns/dropouts explicitly; include cold-cache and flash/XIP contention cases.
4. Measure worst-case patch combinations: all oscillators, resonant ladder, modulation, drive, delay and reverb.
5. Measure mono and stereo paths separately, including 1, 2, 4 and 8 active voices.
6. Record firmware SHA, toolchain, device identity, runtime configuration and test conditions with every result.

## Current candidate resource evidence

At the reviewed baseline, target package run #212 reports:
- `.ram_text`: 3,752 bytes / 32,768 bytes.
- `.data + .bss`: 40,204 bytes / 98,304 bytes.
- Pool: 227,672 bytes / 344,064 bytes.
- Firmware image: 180,892 bytes.
- Development package: 616,895 bytes.

These are static build/package figures. They do not prove real-time CPU headroom, safe maximum polyphony, or reliable audio under worst-case load. The host benchmark is not a substitute for PI32v2 timing.

## Single-core and second-core policy

The current M55 platform configuration explicitly sets `cpu2 = false`. The DSP queues document a single-producer/single-consumer arrangement with main-loop producer and audio-callback consumer. Enabling another core or adding another producer without redesigning synchronization and ownership would violate that contract.

The FM-1 community notes describe second-core use as possible but warn about shared-RAM and stability differences between units. Recommended policy for M55:
- First make the complete product stable and measurable on one core.
- Treat CPU2 as an optional later experiment, not as assumed capacity.
- If investigated, define explicit job descriptors, buffer ownership, synchronization, failure detection and a graceful single-core fallback.
- Do not move audio deadline ownership away from the core that services DMA without measured proof.

## Polyphony and stereo capacity

The DSP engine supports up to eight voices in its polyphonic mode. The firmware preset loader currently sets `p.poly_mode = false` (see `firmware/app/app.c`), so the existence of an eight-voice engine does not mean the installed firmware path currently enables eight-voice polyphony.

The stereo renderer and left/right DMA output path exist. The current preset path remains mono pending PI32v2 worst-case timing evidence. The renderer's stereo spread and the mono effects architecture are described in `M55_STEREO_FEASIBILITY.md`.

## Evidence classification

- **Source-confirmed:** current branch configuration, DSP structure, queue assumptions and static build reports.
- **Platform-reported:** hardware characteristics and performance observations published in the FM-1 Developers' Wiki.
- **Calculated:** block duration from frame count and sample rate.
- **Not established:** M55 target worst-case CPU load, eight-voice real-time stability, target stereo headroom, actual per-unit clock, sustained dropout-free operation and second-core stability for this application.
- **Hardware-pending:** physical FM-1 audio measurement and stereo recording/monitoring test.

## Decision gate

Do not enable polyphonic presets or change the core/effects architecture solely on host benchmarks or static memory reports. Require repeatable target timing evidence with meaningful peak margin below the actual DMA deadline, zero counted underruns during sustained stress, and recorded test identity. Owner approval remains required for implementation and flashing.
