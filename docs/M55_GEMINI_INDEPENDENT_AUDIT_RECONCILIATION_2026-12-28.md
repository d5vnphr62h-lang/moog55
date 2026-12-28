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

- In the inspected engine-c/m55_dsp.c at PR #134 head, ladder_filter() contains 16 source-level tanhf evaluations per input sample per active voice (two internal substeps, eight evaluations each). This is a source-derived operation count, not a measured machine-call count or CPU cost: 0.768M evaluations/s per active voice at 48 kHz, or 6.144M/s for eight simultaneously active voices. Gemini's 10× / 3.84M estimate undercounts this source path. Eight-voice polyphony remains HOLD, so the eight-voice figure is not an M55 acceptance target.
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


## 6. Source-backed reconciliation — exact branch and commit checks

**Inspection date:** 2026-12-28  
**Scope:** read-only inspection of main, PR #129 head, PR #134 head and the cited dual-flash handover commit. No PR or source branch was changed.

### 6.1 Exact PR baselines and divergence

| Reference | Exact head | State / evidence |
|---|---|---|
| main | 1d26a9df839d86fc3f7d576098d504b62ca99c76 | Current default-branch head at inspection |
| PR #129 | b3e14778434032dc74e7657f7f670bc6166ebb93 | Draft / open; host validation run 51108237292 succeeded on this exact SHA |
| PR #134 | c690baad7584a5115fa545b20e92e2f86f097eb0 | Draft / open; host validation run 51834574160 succeeded on this exact SHA |

PR #134's Pages workflow run 51834574131 completed its build successfully, but its deploy job was **skipped** because the run was a pull-request event. PR #129's Pages workflow 51108237300 likewise had a successful build and skipped deploy. These workflow results do not prove that the live GitHub Pages deployment changed.

The exact PR heads are not one integrated baseline: GitHub's compare result reports the branches as **diverged, 57 commits ahead and 10 behind** when comparing PR #129 to PR #134. PR #129's C engine contains the PWM destinations; PR #134's graph branch is based on the older main baseline and does not contain those PR #129 PWM changes. Do not treat the graph branch as already integrated with the DSP/PWM readiness branch.

PR #134's internal architecture notes contain earlier head references (7dd4c2a... and deef27e...). Those are historical review snapshots, not the current PR #134 head at this inspection. The exact current head is the SHA in the table above.

### 6.2 UI module catalogue is not the DSP implementation inventory

At PR #134 head, web/model.js (blob 310e2358df7cbfaaf37870cf6e696bdfb683ab59) defines a UI/model catalogue with:
- 921B VCO1–3 and 903A noise;
- 984 mixer, 904A filter and 902 VCA;
- LFO labelled 921LF, explicitly described in source as a 921 in its low range, not a separate System 55 module;
- EG labelled 911*, explicitly described as an ADSR model, not the 911 contour generator;
- S960, plus FM-1-specific pattern sequencer and arpeggiator entries;
- FX* as a generic reverb/FX model entry, not proof of a faithful 905 spring-reverb implementation.

The same catalogue comments identify the pattern sequencer and arpeggiator as FM-1 additions. The S960 model includes 3×8 stages and “962-style chaining”; this does not establish a separate 962 module implementation.

The inspected UI module catalogue does not contain separate entries for 921A, 904B, 914, 911A, 961, 962 or 995. The inspected engine-c/modules directory contains dedicated C module files for 902, 911 and 984; oscillator, noise and ladder-filter processing are implemented in the core engine-c/m55_dsp.c, not as separate 921B/903A/904A module files. Treat other historical module descriptions as reference-model scope or UNRESOLVED until their actual implementation and route are located.

### 6.3 Corrections to specific DSP claims

- The C noise generator in engine-c/m55_dsp.c uses a **xorshift32** PRNG (random_u32()), not an LCG. Pink noise is produced by a multi-state filter following the white-noise sample. The “LCG” description in the independent audit does not match this inspected C source.
- The C oscillator path contains PolyBLEP and a higher-quality BLEP/BLAMP path. The inspected oscillator function does not establish hard-sync behavior; do not include sync in a firmware feature inventory without locating and testing the actual sync implementation.
- The 904A-labelled filter path is a four-stage ladder function with two internal substeps. Its source contains 16 tanhf evaluations per input sample per active voice, plus coefficient/math work. This count is not a target benchmark. Actual CPU cost depends on compiler, libm implementation, optimization and the approved number of active sound paths.
- The C pitch conversion path uses exp2f in the inspected implementation; a generic powf cost claim should not be assigned to this path without a specific call site.

### 6.4 PatchGraph: validator/planner exists; production audio graph does not

At PR #134 head:
- C planner: engine-c/m55_graph.c blob 5369d5fd091e1855bc3e02e7796a303a64130c58;
- C API: engine-c/m55_graph.h blob 8bd7c9cb44dc3f782b0eddaeff7fe4976979c6d4;
- JS validator/planner: web/m55-graph.js blob 1da7988fcda8feeaba7a4f7e9064d6cf21af01e;
- shared graph fixtures and C/JS tests are present in that PR branch.

This confirms a real graph validation/planning implementation, with caller-owned C workspace and a 12-cable limit. It does **not** confirm graph-driven sound rendering. engine-c/m55_dsp.c blob dbe4d3ba3a9c9ae1b3ef4b513b6d07a0112119fa still renders a fixed path: 984 mix → ladder filter → 902 gain, without consuming a compiled m55_graph_plan_t. The PR #134 PATCHGRAPH_RUNTIME_INTEGRATION_PROPOSAL explicitly records that neither production renderer consumes the planner and that the JS worklet keeps the equivalent fixed route. web/model.js connections() also synthesizes visible audio connections from mix/noise parameters and fixed links; those are not equivalent to saved PatchGraph audio edges.

Therefore:
- “PatchGraph v1.1 implemented” is accurate for validator/planner and fixtures;
- “PatchGraph drives production audio” is **not established and is contradicted by the inspected render path**;
- empty graph → exact silence and VCO1 → VCA → OUT bypass remain production-renderer gates, not passed graph-validator tests.

### 6.5 911 contour primitive versus production envelope

The standalone engine-c/modules/m55_911.c blob a0efd5e8493c2f12351491e9695e263f3972a28f and its test test_m55_911.c blob c183a36d1c6cc10b3a6576c76557f9865179b4c3 are present at PR #134 head.

The production m55_engine_render_f32() path in engine-c/m55_dsp.c calls the separate legacy envelope_step() implementation. The inspected production renderer does not call m55_911_process(). Consequently, a correction to the standalone 911 primitive would not by itself alter the production envelope behavior.

The standalone 911 source captures release_start on a gate-fall before its stage switch, and also in its zero-decay path. Its current test covers release from sustain and cancellation during initial delay, but does not include a dedicated note-off-during-positive-decay regression. The Gemini-reported bug is therefore **not confirmed as a production defect** by this inspection. Add a focused mid-decay release fixture before proposing a code fix; separately decide whether/when the 911 contour primitive is integrated into the product route.

### 6.6 Factory baseline and explicit-audio migration

The PR #134 factory baseline document records 13 protected factory presets and 16 existing saved cables: two AUDIO-typed oscillator-FM connections and 14 CV connections. It explicitly states that none is a complete main audio route through MIX → VCF → VCA → OUT. The current audible path is supplied by the fixed renderer and parameter arrays.

The seven-link example route is only one possible full route. Existing modulation cables also count toward the total 12-cable patch capacity. The same baseline's read-only migration preflight estimates 5–9 total cables for the 13 specific factory candidates; that does not prove that arbitrary user-created patches fit within 12.

### 6.7 Dual-flash handover provenance

The cited docs/FLASH_COMPATIBILITY_HANDOVER.md exists at the separate commit 1688695489f2d66df4e8e5f2e24a43af919391c3 (file blob 92a5e7707843da7c3ad1793b573d35fcd0df22f1). It records the same-release requirement for both JEDEC IDs 0x856014 and 0xB36014, chip key 0x980F, unknown-ID fail-closed behavior and the owner's device identity as **UNKNOWN — MEASUREMENT PENDING**.

This corroborates the handover as a documented compatibility requirement. It remains a design/handover artifact, not proof that all runtime, bootloader, rescue, installer and updater components have been validated on both physical chips. The handover file is not present in the inspected PR #134 tree or main head; retain its separate commit provenance when citing it.

### 6.8 Evidence disposition after source inspection

| Claim | Current disposition |
|---|---|
| UI catalogue includes 921B/903A/984/904A/902/S960 and modelled 911* ADSR | SOURCE-CONFIRMED at PR #134 head |
| C oscillator/noise/ladder DSP code exists | SOURCE-CONFIRMED at PR #129 and #134 heads, with different blob SHAs |
| Noise PRNG is LCG | NOT CONFIRMED; inspected C source uses xorshift32 |
| Separate 904B/914/911A/961/962/995 modules in current UI catalogue | NOT FOUND in inspected MODULES registry |
| Standalone 911 contour primitive exists | SOURCE-CONFIRMED |
| Standalone 911 primitive is the production render envelope | CONTRADICTED by inspected render call path |
| PatchGraph v1.1 C/JS validator/planner and fixtures exist | SOURCE-CONFIRMED at PR #134 head |
| Production renderers execute PatchGraph audio edges | NOT IMPLEMENTED in inspected PR #134 candidate |
| PR #129 host validation | CI-PROVEN on exact PR #129 head |
| PR #134 host validation | CI-PROVEN on exact PR #134 head |
| PR #134 Pages deployment to live site | NOT PROVEN; PR workflow deploy job skipped |
| Both flash variants work end-to-end on physical FM-1 | HARDWARE-PENDING |

No product code, tests, PRs, branch heads, firmware or hardware were modified during this source inspection.


## 8. Follow-on audit — physical panel, display and recovery chain

A separate source-backed audit now covers the exact PR #160 firmware candidate, all 27 keys / 14 buttons / seven encoders / MASTER, the ALGORITHM and SELECT ordinary-mode mapping gap, 240×240 TFT canvas allocation, exact host/target/package-audit evidence, storage-map boundary, dual-flash package checks and the inherited fm1-base update/recovery chain.

Read: [M55 FM-1 physical panel, display and update/recovery audit](M55_FM1_PHYSICAL_PANEL_DISPLAY_AND_RECOVERY_AUDIT_2026-12-28.md).

Key disposition: PR #160 host validation, target package and FM1Kit static audit passed on exact head `41f2c698b9383a6c71ee22580fae4a737efef751`; this remains package/CI evidence, not physical hardware proof. The two rotary roles ALGORITHM and SELECT have no ordinary patch-edit reads in the inspected source. Physical TFT revisions, both flash variants, actual persistence, bootloader/update and recovery behavior remain HARDWARE-PENDING. No code, PR, firmware or hardware was changed.


## 9. Pinned BLE-stack dependency risk

The physical-interface follow-on audit also records an upstream fm1-base own-BLE diagnostic buffer-overflow report against the exact dependency SHA `aa9042691c1a51c9c0360a708e9f94196cbd4e8b` used by the M55 candidate. The issue reports a long-duration `own_diag_line()` stack-buffer overrun after sustained received BLE traffic; the maintainer says a bounded fix was applied to upstream main, but the M55 build remains pinned to the older SHA. This is classified as an upstream-issue-reported dependency risk, not as a confirmed M55 hardware failure. Exact fixed-commit comparison and M55 long-duration BLE validation remain pending.

See [M55 FM-1 physical panel, display and update/recovery audit](M55_FM1_PHYSICAL_PANEL_DISPLAY_AND_RECOVERY_AUDIT_2026-12-28.md), section 8. No dependency update or product code change was made.


## 10. Issue #131 fix-status correction

The complete issue discussion now establishes that maintainer Charles Vestal confirmed applying the contributor's bounded formatter patch to upstream `main`. The upstream correction uses `put_dec_n` and `put_c` to bound both numbers and separators in `own_diag_line()` and `own_cal_log()`'s second line, retaining the 40-byte buffers. The contributor's patch is inspectable at [6755d1f](https://github.com/yodalf/erik37/commit/6755d1f302f2cee6455ab0ff8c13c7e82e4afabd); the maintainer confirmation is in [fm1-base issue #131](https://githubhelp.com/charlesvestal/fm1-base/issues/131).

This improves the evidence status from “fix reported upstream” to **MAINTAINER-CONFIRMED UPSTREAM FIX**. It does not repair M55's immutable dependency pin `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`, which is the pre-fix SHA named in the issue. The exact upstream fix commit SHA has not yet been independently recovered and pinned for M55. No cherry-pick, dependency update, or product modification is authorized or performed.

See section 9 of [M55 FM-1 physical panel, display and update/recovery audit](M55_FM1_PHYSICAL_PANEL_DISPLAY_AND_RECOVERY_AUDIT_2026-12-28.md) for the refined evidence and test proposal.
