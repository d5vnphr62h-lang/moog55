# Independent audit brief for Claude — FM-1 capacity and M55 stereo

**Date:** 2026-12-27  
**Repository:** `d5vnphr62h-lang/moog55`  
**Candidate branch:** `claude/m55-fw-candidate-2026-12-27`  
**Exact audit baseline:** `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f`  
**Related PR:** #150 (Draft)  
**Requested role:** Independent reviewer. Do not implement.

## 1. Assignment

Independently audit whether the M55 Pocket firmware can support useful stereo operation on the physical M-VAVE FM-1, and determine the evidence needed to safely activate polyphony and/or extend the effects to true stereo.

The audit must distinguish:
- what the FM-1 hardware supports;
- what this exact M55 candidate already implements;
- what is only a theoretical estimate;
- what has been measured on a physical FM-1;
- what remains unverified.

Do not assume the previous M55 assessment is correct. Re-read the exact candidate HEAD and verify every important claim directly from source, build artifacts and primary platform documentation.

## 2. Scope

### A. Hardware capability
Verify from authoritative sources and, where possible, source headers:
- AC791N / PI32v2 CPU and actual clock behaviour across FM-1 units;
- SRAM/flash limits and any memory-window constraints;
- stereo ALNK0/I2S output, sample format, DMA layout and actual buffer period;
- whether left/right channels are physically available simultaneously on the relevant FM-1 revision;
- implications of 128-frame versus 256-frame audio blocks;
- single-core versus dual-core limitations, including shared-memory and synchronization risks.

Do not infer M55 timing from another firmware's benchmark.

### B. Existing M55 stereo path
At the exact HEAD, inspect and report:
- stereo DSP API and call sites;
- left/right sample packing and output format;
- pan law, voice allocation and voice-stealing behaviour;
- mono preset lock and every code path that sets or changes `poly_mode`;
- centre/side construction, bounds and clipping behaviour;
- channel symmetry, mono compatibility and possible phase/correlation problems;
- all effects state and processing topology (drive, delay, reverb);
- whether any code introduced by the bounded-stereo-side work changes the conclusions.

Provide file paths and line ranges for each finding.

### C. CPU and memory feasibility
Assess 1, 2, 4 and 8 voices under representative worst-case patches. Separate:
- DSP cost per voice;
- shared effects cost;
- stereo output/mix overhead;
- memory cost for existing and proposed stereo effects;
- flash/XIP versus SRAM hot-path implications;
- actual DMA deadline and safety margin.

Review the exact candidate's target build report and host benchmarks, but label them correctly. Host measurements are not PI32v2 timing. Static memory figures are not runtime headroom.

### D. Community implementation evidence
Compare relevant open FM-1 firmware implementations and published performance measurements. Use source repositories and documented physical measurements where available. Separate:
1. source code that compiles;
2. emulator compatibility;
3. CI build evidence;
4. physical hardware validation;
5. published benchmark with device/runtime conditions.

Do not use emulator firmware counts or collection/catalog totals as evidence that those builds run on physical hardware. Identify any genuinely comparable stereo synth implementations and their voice count, effects topology, block size, CPU clock and measured worst-case load.

## 3. Mandatory questions

1. Is physical stereo output definitely supported by the relevant FM-1 hardware and current pinned M55 runtime?
2. Does the current M55 build produce distinct left/right samples in normal preset operation, or does the mono preset lock make that path effectively centred?
3. Is the current side signal mathematically bounded under all valid signal conditions? Are there edge cases around centre level, clipping, denormals, NaNs or asymmetrical channels?
4. Is pitch-based panning musically sensible and stable through voice stealing, note-off, sustain/release and rapid MIDI events?
5. What is the measured or defensible worst-case cost of activating 8 voices on the actual PI32v2 target?
6. Can stereo effects fit in the remaining SRAM and meet the audio deadline? Give explicit memory and operation estimates, with assumptions.
7. Should the product first ship stereo dry voice spread with centred mono effects, or is that an unacceptable halfway design? Explain the trade-off.
8. Is CPU2 a viable option for this workload, or should the first stable implementation remain single-core?
9. What minimum physical test setup and captures are required to establish true stereo operation?

## 4. Deliverables

Return a concise but technically complete report containing:

1. **Verdict:** feasible / feasible with conditions / not feasible, separately for hardware stereo, polyphonic stereo and true stereo effects.
2. **Verified architecture:** current data path from voices through effects to I2S left/right output.
3. **Evidence table:** claim, evidence type, source/commit/device, confidence and unresolved caveat.
4. **CPU/RAM table:** 1/2/4/8 voices, current mono FX, proposed stereo FX, explicit assumptions and missing measurements.
5. **Risks:** ranked by severity and likelihood.
6. **Test plan:** exact target instrumentation, patch matrix, stress duration, underrun counters and stereo capture checks.
7. **Recommendation:** smallest safe next step; do not recommend a rewrite without evidence.
8. **Source references:** direct repository links, paths and line numbers.

## 5. Evidence discipline

Use these labels consistently:
- **SOURCE-VERIFIED** — confirmed in exact candidate source.
- **CI-BUILD-VERIFIED** — built by CI on exact commit; does not imply hardware operation.
- **PHYSICAL-MEASURED** — measured on an identified physical FM-1, with build and conditions.
- **PLATFORM-REPORTED** — published platform documentation or third-party device measurement.
- **CALCULATED** — arithmetic derived from explicit assumptions.
- **UNVERIFIED** — not established by available evidence.
- **HARDWARE-PENDING** — requires physical test.

For any timing result, record device identity/revision, bootloader/runtime, clock, sample rate, frames per block, DMA deadline, build SHA, patch, active voices, effects, duration, max and percentile render times, and dropout count.

## 6. Governance and boundaries

This is an audit-only task:
- Do not edit source, tests, build scripts, firmware metadata or licences.
- Do not create commits, branches or pull requests.
- Do not merge or close PR #150.
- Do not flash, install or run firmware on a physical device.
- Do not change project architecture or enable polyphony/stereo in code.
- Do not treat the current host benchmark or package build as physical validation.
- Do not overwrite any existing files.

Return findings and proposed changes as recommendations only. The repository owner will decide what to implement and when.

## 7. Baseline documents

Read these documents alongside the source:
- `docs/FM1_HARDWARE_CAPACITY_AUDIT.md`
- `docs/M55_STEREO_FEASIBILITY.md`
- `firmware/README.md`
- `docs/FM1_V16_HARDWARE_BASELINE.md`
- `docs/FIRMWARE_PLATFORM_DECISION_2026-12-18.md`
- `docs/FIRMWARE_FEASIBILITY.md`
- `docs/WEBPLAYER_TO_FIRMWARE_PARITY_PLAN_2026-12-18.md`

The new documents are an audit framing, not an approved implementation specification. If any statement conflicts with exact source or stronger physical evidence, report the discrepancy rather than silently adopting it.
