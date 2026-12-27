# Shared FM-1 verification method

Date: 2026-12-27  
Status: documentation-only engineering method; project-specific acceptance criteria remain authoritative.

## Purpose

M55, FM Tune and Roland S-760 × FM-1 use the same staged verification method to find defects before physical hardware work. They do **not** share one implementation, DSP design, protocol, feature set, or product acceptance contract.

## Verification stages

| Stage | Build / test target | Required evidence | Does not prove |
|---|---|---|---|
| V0 | Portable C, native host | Unit/contract tests, deterministic fixtures, sanitizers, boundary and negative tests | MCU ABI, target linker layout, physical peripherals |
| V1 | Portable C/app compiled to WASM and run in FM-1 browser simulator | Same canonical vectors, behavioural checks, simulated UI/input/state/audio, exact build identity | Real MCU timing, actual USB/BLE stacks, analog path, physical display/controls |
| V2 | Native PI32v2 target build | Exact compiler/SDK/BSP lock, compile/link, ELF/map/sections/symbols, RAM/POOL/RAMTEXT/flash budgets, stack analysis, helper scan, package identity and hashes | Boot, runtime stack high-water, physical free SRAM, audio WCET, USB streaming |
| V3 | Simulator execution of target package | **Blocked / unsupported for .fwsc in the pinned fm1-emu.** See below. Do not mark this stage passed using app.wasm. | Hardware properties not modelled by the simulator |
| V4 | Physical FM-1 | Exact unit/package identity; controlled boot/recovery, clock, audio, USB/BLE, controls/display, timing, soak and rollback evidence | Features or profiles not exercised on the device |

## Important fm1-emu artifact boundary

At pinned fm1-base commit ef33f45cd9ed0b999e897378cb549922cf6f0176, the browser emulator is built from the host simulator (host/plat_host.c) and app source using tools/build.py APP_DIR --web. Its optional WASM loader accepts an app.wasm with emulator exports such as web_boot, web_render, web_out_l, web_out_r, web_fb and memory. It does not load or execute a native PI32v2 .fwsc package.

Therefore V1 is a WASM build of the app running in fm1-emu; V2 is a separate native PI32v2 build that produces the target package. A V1 pass and V2 pass can be compared through source SHA, configuration, canonical vectors and behavioural reports, but V1 is not execution of the exact V2 binary.

V3 remains **BLOCKED / NOT SUPPORTED** until an emulator demonstrably accepts and executes the actual .fwsc package. A package parser, checksum check, install audit, or matching app source is not equivalent to executing the package. If a future emulator adds genuine .fwsc execution, record its exact version, supported package format, hardware model coverage and known exclusions before enabling V3.

## Cross-stage parity rules

1. Pin and record exact project/core commits, compiler/toolchain, SDK, BSP, build configuration and test-vector version for every run.
2. Run the same canonical input vectors through portable native and WASM builds. Compare defined outputs with project-specific tolerances; do not demand bit identity where floating-point/compiler differences are expected without a justified numeric contract.
3. For PI32v2, distinguish compile/link evidence from runtime evidence. Preserve ELF, map/section/symbol reports, size summaries, disassembly where relevant, build logs and artifact hashes.
4. Label simulated USB, BLE, display, key, storage and audio behaviour as simulated, never physical.
5. Keep each project's independent feature, DSP, memory, latency, UI and transport acceptance criteria. This method supplies test stages, not shared pass thresholds.
6. Hardware validation must identify the exact package, physical unit, power/USB topology, firmware baseline, test profile and recovery route.
7. Classify evidence precisely: SOURCE-INSPECTED, HOST-TESTED, WASM-SIMULATED, TARGET-BUILT, PACKAGE-AUDITED, HARDWARE-TESTED, NOT-RUN or HARDWARE-PENDING.

## Project boundaries

- **FM Tune:** use the firmware-first feature/parameter model and its own F0–F8 roadmap. This method does not alter F0/F1 exit gates or authorize DSP integration/flash.
- **M55:** preserve the approved System 55-oriented parallel sound-path direction and duophonic/Two Note Keyboard target. Eight-voice polyphony remains HOLD and is not an acceptance target.
- **Roland S-760 × FM-1:** preserve Volume → Performance → Patch → Partial → Sample, sample-host constraints and Roland-specific sound/streaming criteria. Do not reduce the project to a WAV player.

## Governance

Documentation and test infrastructure do not authorize product-code changes, branch replacement, merge, firmware flashing, release or licence changes. Each requires existing project approval. No protocol-specific Interspecs v0.3 wire constants or behaviours are inherited unless separately adopted.

## Pinned fm1-emu references

- fm1-base: ef33f45cd9ed0b999e897378cb549922cf6f0176
- web/emu/emu_web.c describes the host simulator compiled to WASM and run in an AudioWorklet.
- web/emu/parts/wasm.js accepts a .wasm file and checks the emulator export contract.
- README.md documents tools/build.py APP_DIR --web and the shared app running in the host simulator/browser emulator.


## M55-specific roadmap application

This method is additive to the existing M55 firmware roadmap at docs/FIRMWARE_ROADMAP.md and current candidate/evidence records. It does not replace M55's project-specific acceptance matrix.

- Preserve the approved System 55-oriented architecture: parallel, independently shaped sound paths, progressing toward duophonic control modelled on the optional Moog 952 Two Note Keyboard.
- Eight-voice polyphony remains HOLD; it is not the target for new implementation or acceptance work.
- V0/V1 parity must compare the same M55 C engine and deterministic vectors; the browser/WASM build must not be treated as evidence of PI32v2 timing.
- V2 must report the complete M55 target package, static memory/stack and target build checks. The current isolated FM Tune B1 probe is not M55 evidence.
- V3 is blocked until a real .fwsc-capable emulator exists; current fm1-emu accepts app.wasm only.
- V4 must separately test the physical FM-1 panel, audio paths, MIDI, memory and recovery against M55's own approved control/sound-path criteria.

Existing M55 host evidence, candidate status, HOLD constraints and physical bench gates remain authoritative. This note does not reopen or change them.
