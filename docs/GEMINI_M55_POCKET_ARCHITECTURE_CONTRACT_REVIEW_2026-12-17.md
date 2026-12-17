# Gemini Task — M55 Pocket Architecture Contract Review

**Date:** 2026-12-17  
**Repository:** `d5vnphr62h-lang/moog55`  
**Purpose:** Independent technical review of the proposed M55 Pocket three-layer architecture and its unverified FM-1 adapter contract.

## Your role

Act as an independent firmware/DSP architecture reviewer. Review the architecture below as a proposal, not as an established implementation. Identify what is supported by source code, what is an inference, what is still unknown, and what should change before implementation.

This is a research and review task only. **Do not modify the repository, create code, copy upstream code, change licences, or propose merging any pull request.**

## Proposed architecture

```text
+-------------------------------------------------------------------+
|                   M55 Pocket Core (MPL-2.0 target)                |
|  [921A/921B, 911, 902 DSP]  [960 / 962 / 961 Logic]  [Transport]  |
|  (dsp-c/ frozen v0.3.1)     (STOP/PANIC, ALL-SKIP, 24-step, 961) |
|  [FM-1 Pattern Mode & ARP kept separate]  [13 Patches + Provenance]|
+-------------------------------------------------------------------+
                                  ^  |
                                  |  v (No domain/licence mixing)
+-------------------------------------------------------------------+
|             M55 <-> FM-1 Hardware Adapter (API UNVERIFIED)        |
|  - Audio bridge: target 44.1 kHz; block size NOT YET FIXED        |
|    (current fm1-base template reports APP_BLOCK=256u; 128 TBD)    |
|  - 27 keys (F3-G5, musical input only)                            |
|  - 7 encoder-detent inputs + separate MASTER potentiometer       |
|    (8 user-facing controls in total)                              |
|  - 12 function buttons + octave controls                          |
|  - 240x240 logical display; RGB565/blit API UNVERIFIED             |
|  - Internal preset/patch storage bridge; no SD dependency        |
+-------------------------------------------------------------------+
                                  ^  |
                                  |  v (Exact commits/API UNVERIFIED)
+-------------------------------------------------------------------+
|            fm1-base Platform / Simulator / Browser / Target       |
|               (above felucca-bsp and local SDK)                   |
+-------------------------------------------------------------------+
```

## Project constraints that must remain intact

1. The end goal is a standalone, flashable M55 Pocket firmware for the physical M-VAVE FM-1. The browser player is a development/test host, not the final product.
2. Keep the three layers separate:
   - **M55 Core:** synthesis, historical System 55 module semantics, sequencer/transport logic, patches and provenance.
   - **Hardware Adapter:** translates platform input/audio/display/storage APIs to and from the core.
   - **Platform:** fm1-base, felucca-bsp, local SDK and target-specific services.
3. Do not mix domain logic or licensing obligations across these boundaries.
4. The intended M55-authored core licence target is MPL-2.0, but do not assume every existing source file or dependency is already cleared for that licence.
5. Keep GPL-3.0-only RemoteFM1 code outside the MPL core. Do not enable Ableton Link in the MPL firmware route.
6. `engine-c/` is the current C engine v2 candidate for firmware integration. `dsp-c/` is frozen reference v0.3.1 and must not be modified as part of this review.
7. Preserve the identity and provenance of all 13 existing patches.
8. Keep historical System 55 modules distinct from FM-1 Pattern Mode, ARP and other digital extensions.
9. FM-1 constraints: exactly 27 musical keys F3–G5; 7 encoder-detent inputs plus separate MASTER potentiometer; 12 function buttons. Keys must never become menu-navigation controls.
10. No SD-card dependency. Do not claim physical USB/BLE/MIDI, iPhone, Android, GarageBand/AUv3, browser parity or flash/update functionality without target-specific evidence.
11. Real-time audio path must avoid heap allocation, blocking I/O and unsafe locks. Host timing is not proof of target SoC performance.
12. No firmware flashing until a stock-firmware backup and tested recovery procedure exist.

## Required review questions

### A. Core and module boundaries
- Does the proposed split correctly place 921A/921B, 911, 902, 960, 962, 961 and transport?
- Which components are actually implemented in `engine-c/`, which remain only in `dsp-c/`, and which are not yet implemented or validated?
- Are STOP/PANIC, ALL-SKIP, 24-step sequencing and 961 behavior implemented in production modules, only represented in tests/prototypes, or still requirements?
- Identify any misleading labels in the diagram. In particular, do not treat a test prototype as proof of production implementation.
- Recommend the smallest stable public interface between core and adapter. Do not write code.

### B. Audio adapter contract
- Verify the current fm1-base audio callback contract from the exact upstream source.
- Confirm the current `APP_BLOCK` value and determine whether 128-frame blocks are supported, configurable, or unsupported. Cite exact files, symbols and lines/sections.
- Verify sample-rate configuration and whether 44.1 kHz is fixed, default, selectable or merely assumed.
- Identify callback execution context, timing constraints, required RAM-resident functions/data, and any restrictions on indirect calls/XIP.
- Explain how an engine with an internal processing quantum different from the platform block size should be bridged safely.
- State what can be checked in source/build tooling and what requires a physical FM-1 measurement.

### C. Input and display adapter
- Verify exact platform APIs and semantics for 27 keys, seven encoder-detent inputs, MASTER potentiometer, 12 function buttons and octave controls.
- Clarify event representation, ranges, debouncing/edge behavior, key velocity (if any), and whether simultaneous key events are supported.
- Verify display dimensions, pixel format, framebuffer ownership, blit/update API, orientation and refresh constraints. Do not assume RGB565 or a 240x240 blit API without source evidence.
- Identify any mismatch between the proposed logical 240x240 display and actual hardware/platform APIs.

### D. Internal storage and firmware update
- Verify the actual internal storage APIs, partition/object limits, available capacity, erase/write granularity, atomicity and persistence behavior.
- Determine whether preset/patch data can be safely stored without SD and whether the 13 current patches fit. Do not estimate fit without measuring actual serialized data and available storage.
- Explain what is known about firmware update and recovery paths, and what remains unverified.
- Separate source-level evidence, host-simulator behavior and physical-device validation.

### E. Platform provenance and licensing
- Identify exact fm1-base repository HEAD commit and exact felucca-bsp submodule commit currently referenced by that HEAD.
- Verify relevant licence files and notices at those exact revisions.
- Clarify which files are MPL-2.0, which dependencies have separate terms, and which binary SDK/toolchain components have redistribution restrictions or unclear terms.
- Do not infer a blanket licence for the complete firmware from the platform repository's top-level licence.
- Confirm the implications of `link = true` and the required `fm1.toml` licence setting.
- Recommend a minimal provenance/licence manifest for a future proof-of-build.

### F. Minimal proof-of-build recommendation
Recommend the smallest safe sequence to prove the platform before integrating DSP:
1. Pin exact upstream commits and record provenance/licensing.
2. Create a minimal M55 app skeleton with no DSP and no GPL-only components.
3. Build/run the host simulator.
4. Build/run the browser emulator.
5. Attempt target build only when toolchain and SDK terms are understood.
6. Perform physical-device tests only with stock backup and recovery prepared.

For each stage, specify exact success criteria and what it does **not** prove. Do not claim a build was run unless you personally ran it and can report the command and result.

## Evidence and reporting rules

- Use the exact current source trees and revisions where possible. Do not rely on snippets, search summaries or earlier AI reports as primary evidence.
- If you cannot access a repository, file, commit or build environment, state that explicitly. Never imply direct inspection when you did not have it.
- Every technical finding must be tagged:
  - **VERIFIED** — directly supported by inspected source or an executed test.
  - **INFERRED** — reasoned from verified evidence but not directly established.
  - **UNVERIFIED** — insufficient evidence or no access.
  - **CONTRADICTED** — the proposal conflicts with inspected evidence.
- For each VERIFIED or CONTRADICTED finding, provide repository, exact commit SHA, file path and symbol/line/section where possible.
- Keep facts about upstream fm1-base separate from facts about this M55 repository.
- Explicitly distinguish host simulator, browser emulator, target build and physical FM-1 behavior.
- Do not fill gaps with plausible guesses. List missing evidence and the exact test or source inspection needed.

## Required output format

1. **Executive verdict:** Is this three-layer architecture sound as a target? What must change before it becomes an implementation contract?
2. **Annotated diagram:** Reproduce the proposed diagram with each block/interface labelled VERIFIED, INFERRED, UNVERIFIED or CONTRADICTED. Correct inaccurate labels without silently removing unresolved requirements.
3. **Evidence matrix:** Finding | Status | Exact source/revision | Evidence | Consequence.
4. **Core implementation matrix:** Each named module/feature | engine-c status | dsp-c status | production/test status | next proof required.
5. **Adapter API inventory:** Audio, keys, encoders, MASTER, buttons, display and storage; exact symbols and semantics or explicitly UNVERIFIED.
6. **Licence/provenance matrix:** Repository/component | exact revision | licence/notice | restrictions/uncertainties.
7. **Minimal proof-of-build plan:** Ordered steps, commands if verified, success criteria and limitations.
8. **Top risks and blockers:** Prioritised, with concrete resolution steps.
9. **Maintainer handoff:** A concise recommendation for the next engineering action. Do not make repository changes.

## Important caution

The diagram is a target architecture, not proof that the APIs, sample rate, block size, display format, storage capacity or physical hardware behavior already exist as stated. Your job is to test those assumptions, not to defend them.
