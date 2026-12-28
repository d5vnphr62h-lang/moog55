# M55 — Reconciliation of independent WebPlayer-to-firmware audit

**Date:** 2026-12-28  
**Status:** DESIGN PROPOSAL / documentation-only reconciliation. Not an implementation specification, owner approval, target certification or hardware validation.  
**Input:** Gemini independent technical audit supplied by the project owner in the engineering discussion.  
**Repository scope:** `d5vnphr62h-lang/moog55` only.  
**Governance:** No product code, protected PR #150, other PRs, firmware, licenses or hardware changed. No merge or flash.

## 1. Provenance and evidence boundary

Gemini explicitly reported that it could not retrieve the deployed GitHub Pages WebPlayer during its research session. Its inventory therefore reflects previously known repository artifacts, audits and handover material, not a fresh inspection of the live deployment or a complete checkout performed in that session.

Treat the supplied audit as an independent design input, not as proof that every listed module, route, feature or behavior is present in the current deployed WebPlayer or active production render path.

Use these labels when carrying findings forward:

- **Repository/source-confirmed:** verified directly against a named file and exact commit.
- **Historical artifact / prior audit:** supported by an earlier recorded artifact, PR or audit, but not revalidated against the current candidate.
- **Gemini proposal / hypothesis:** technically plausible analysis requiring source or target verification.
- **UNRESOLVED:** current implementation or behavior could not be established.
- **HARDWARE-PENDING:** requires measurement on the physical FM-1.

No exact source SHAs were supplied for several claims in Gemini's feature table. Those claims must not be upgraded to source-confirmed merely because file names or PR numbers are mentioned.

## 2. M55-specific conclusions to carry forward

### 2.1 Preserve the product architecture direction

The current M55 direction remains System 55-oriented “spoor A”: parallel, independently shaped sound paths, progressing toward a duophonic control model informed by the Moog 952. The existing eight-voice polyphony direction remains **HOLD**.

Consequently:
- Do not use the audit's eight-voice ladder-filter cost estimate as the M55 acceptance target.
- Recalculate performance using the approved M55 path count, note allocation and actual candidate configuration.
- Do not expand or optimize eight-voice polyphony as part of this transfer audit.
- Preserve the distinction between historical System 55 reference modules and modules actually implemented and routed in the current M55 product engine.

### 2.2 Feature inventory requires a source-backed reconciliation

Gemini lists 921/921A/921B oscillators, 903A noise, 904A/904B/914 filters, 902 VCA, 911/911A envelopes, 905 reverb, 960/961/962/984/995 utilities, PatchGraph v1.1, PWM destinations, factory presets, browser storage, MIDI, PWA and a compact FM-1 preview.

This is a useful candidate inventory, not yet a verified current product inventory. Before any firmware scope is set, reconcile each item against:
1. the exact current source branch and commit;
2. the production render call graph, not just the presence of a module or primitive;
3. the current WebPlayer deployment/build artifact;
4. the approved “spoor A” product scope; and
5. an explicit firmware disposition.

In particular, the audit itself flags that the 911 primitive may not be integrated into the production render route and that PatchGraph may not yet drive `m55_engine_render_f32()`. These are high-priority source questions, not established target defects.

### 2.3 DSP portability and target cost

The following are candidate dispositions only; each requires exact-source review:

| Area | Candidate disposition | Required M55 verification |
|---|---|---|
| Oscillator, noise, VCA, trigger delay, sequencer and simple utility arithmetic | PORTABLE algorithm candidates | Compare parameter semantics, numerical behavior and complete call dependencies; measure combined sound path. |
| 904A ladder filter | ADAPT | Inspect the actual implementation and coefficient path; measure worst-case target cost and stability at the selected M55 path/voice model. Evaluate `tanhf`/libm cost only from the actual compiled call graph. |
| 904B high-pass | PORTABLE algorithm candidate | Verify state initialization, coefficient updates, sample-rate assumptions and numerical parity. |
| 914 fixed filter bank | DEFERRED candidate | Keep outside the initial target baseline until the approved core path has timing and memory margin. |
| 911 envelope | ADAPT / integration review | Verify the reported DECAY-to-RELEASE transition and `release_start` handling against current source and regression fixtures before treating the proposed fix as valid. Confirm which envelope implementation the production route actually uses. |
| 905 spring reverb | ADAPT | Confirm actual buffer sizes and ownership, then account for buffers, state, alignment and stack in the exact target linker map. The reported ~16 KiB is an estimate to verify, not a measured allocation. |
| PatchGraph v1.1 and PWM destinations | PORTABLE contract/data candidates | Verify current source and enum compatibility; prove graph planning is used by the production render path; retain deterministic fixtures and negative tests. |
| Factory presets | ADAPT | Preserve protected factory data and baseline hashes. Any migration to an explicit audio route needs a separate reviewed mapping and regression proof. |

Portable means that the algorithm or contract may be reused after review; it does not mean that the whole browser module can be copied into firmware.

### 2.4 Realtime execution, memory and concurrency

Carry the following as proposed firmware constraints, subject to the actual platform contract:
- Audio IRQ/DMA callback performs bounded DSP work only.
- No heap allocation, flash erase/program, filesystem access, UI drawing, formatted logging, blocking I/O or unbounded waits in the audio callback.
- Engine state and workspaces have explicit owners and bounded lifetimes.
- UI/control changes cross into the audio domain through a defined publication mechanism; a plain mutable shared structure is not an adequate concurrency contract.
- Display SPI, preset persistence and other slow operations execute outside the audio deadline.
- Verify the full callback call graph, including RAM/XIP placement constraints, rather than judging only the top-level callback function.
- Measure worst-case execution time for the complete approved M55 path at the exact physical sample rate and block size. Host averages and WASM/browser performance are not target evidence.

The proposed “static allocation” model is a sound design direction but still needs a complete inventory of engine state, graph workspace, delay buffers, UI snapshots, DMA buffers, stacks and linker sections. Zero heap in the callback does not by itself prove memory fit or race freedom.

### 2.5 Physical controls and display

The firmware parity contract must cover the real 27-key keyboard, buttons, encoders and 240×240 display. Every exposed physical control needs an explicit, meaningful and tested function mapping. A richer cabinet/patch-cable editor may remain a host-side companion, but its instrument state changes must have a defined transport/commit contract.

The proposed four-zone compact display, dirty-region refresh and 1-pixel edge test are design/test proposals. Exact display dimensions, offsets, rotation, color format and controller behavior remain target/hardware facts to verify, not constants to assume.

### 2.6 Dual-flash compatibility is a release-level constraint

The independent audit repeats the dual-flash handover requirement for both supported 1 MiB SPI-NOR variants:
- Puya P25Q80H, reported board/chip key `0x856014`;
- UCUN UC25HQ80, reported board/chip key `0xB36014`.

It also proposes JEDEC `0x9F` identification and fail-closed behavior for unknown IDs. Carry this forward as a mandatory compatibility and recovery review across runtime, bootloader, rescue/recovery, installer/updater and auxiliary loader. A runtime-only check is insufficient.

The exact JEDEC values, chip-key mapping, update-chain coverage and power-loss behavior must be revalidated against the authoritative `docs/FLASH_COMPATIBILITY_HANDOVER.md` and exact current source. The owner's unit remains recorded as **UNKNOWN — MEASUREMENT PENDING**; do not infer its fitted flash from the audit. No read, erase, program or flash action is authorized by this document.

## 3. M55 verification backlog

The following is a proposed order, not a declaration that these tests have passed:

1. **Source inventory:** record exact branch/HEAD, file paths and blob SHAs for every claimed module and WebPlayer feature. Identify the deployed artifact separately.
2. **Production route:** trace the complete render path and determine whether PatchGraph, PWM destinations, the 911 primitive and each claimed module actually participate.
3. **Product scope:** define acceptance from “spoor A” and the duophonic direction; keep eight-voice polyphony on HOLD.
4. **DSP host fixtures:** deterministic vectors for oscillator waveforms/tuning, noise statistics, filter stability, envelope state transitions, PWM, modulation and complete parallel sound paths.
5. **Graph contract:** verify G-01…G-07 and the cited zero-amount/bypass cases against exact current JS and C sources; retain deterministic ordering and failure behavior.
6. **Target build:** compile/link the exact candidate using pinned FM-1 platform/BSP/toolchain; inspect generated helpers, linker map, RAM/stack/DMA placement and RAM/XIP call graph.
7. **Realtime measurement:** measure complete-path worst-case callback time and underruns under worst-case modulation/control load. Define the utilization threshold and soak protocol before testing.
8. **Flash/recovery:** validate both supported JEDEC variants, unknown-ID fail-closed handling, page boundaries, erase-neighbor preservation, bounded WIP timeout and A/B record recovery under simulated/power-loss cases. Keep this separate from ordinary DSP acceptance.
9. **Display and controls:** emulator tests first, then physical border/offset/rotation tests and exhaustive 27-key/button/encoder mapping.
10. **Evidence closure:** attach exact source SHA, build configuration, test output and evidence class to each result. Host CI, emulator and target hardware evidence remain separate.

## 4. Claims requiring special caution

- The 10 × `tanhf` per sample and 3.84M calls/s estimate assumes an eight-voice configuration. It is not a valid M55 acceptance number while eight-voice polyphony is on HOLD.
- A reported 16 KiB reverb footprint is not a linker-map measurement.
- The reported `m55_911.c` release bug must be confirmed against current source and state-transition tests before repair.
- Presence of `m55_graph` or passing graph fixtures does not prove that the production renderer consumes the graph plan.
- A C11 SPSC queue implementation does not prove that its atomics, memory ordering and interrupt usage are valid on the selected target/toolchain.
- The audit's proposed 30-minute soak, 30 Hz UI refresh and utilization limit are candidate test parameters, not owner-approved acceptance thresholds.
- The WebPlayer live deployment was not retrieved by Gemini; exact deployed UI and DSP behavior remain UNRESOLVED pending direct inspection.

## 5. Governance and disposition

This document records an independent audit reconciliation and a verification backlog only. It does not:
- approve any DSP fix, graph integration, architecture change or feature scope;
- authorize code, test, workflow, branch or PR modifications;
- change protected PR #150 or any other PR;
- approve eight-voice polyphony;
- authorize firmware flashing, deployment, flash writes, hardware modification or license changes.

All implementation decisions remain subject to explicit project-owner approval after source-backed review.
