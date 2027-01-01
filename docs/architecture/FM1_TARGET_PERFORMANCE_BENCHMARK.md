# FM-1 Target Performance Benchmark — Fully Patchable M55 Audio Graph

**Status:** Test plan recorded; no target build or physical FM-1 measurement performed  
**Date:** 2026-12-23  
**Goal:** Determine whether the M55 engine, using a fully freely patchable System 55 audio graph, can run in real time on the FM-1's JieLi AC791N / pi32v2.

## 1. What We Know and Do Not Know

The current firmware roadmap identifies the AC791N (WL82), two pi32v2 cores and approximately 240 MHz. The exact usable RAM/flash capacity and available floating-point instructions must be confirmed from the selected SDK/toolchain and linker map. An x86 host benchmark, WASM build or emulator run is not a measurement of the physical FM-1.

The current C engine is a host/firmware foundation, not proof that the new graph fits on the FM-1. Current engine limits are a maximum of 8 voices and 12 cables per patch. The new graph design may introduce additional state and CPU cost; cable capacity and module limits must therefore not be assumed feasible in advance.

## 2. Keep the Three Measurement Layers Separate

| Layer | What to measure | What it proves |
|---|---|---|
| Host (x86/desktop) | Reference time, cycles if available, RAM/sizeof, C/JS parity | Regressions and relative cost; not FM-1 capacity |
| FM-1 emulator / WASM preview | Functional correctness, crash behavior, indicative timing | Software behavior in the emulator; not SoC real-time performance |
| Physical AC791N FM-1 | Target cycles/time per audio block, deadline misses, stack/RAM/flash, thermal/stability duration | The only valid basis for hardware go/no-go |

## 3. Workloads to Measure

Use the same commit, compiler settings, sample rate and patch fixture for every measurement. Record toolchain version, optimization flags, clock, audio block size and measurement method.

1. **Idle / empty patch:** graph without audio cables; verify that explicit patch semantics do not activate a hidden audio path.
2. **Light:** 1 voice, one VCO through VCA to output.
3. **Typical:** 4 voices, multiple VCOs, mixer, VCF, VCA, envelope and LFO modulation.
4. **Polyphonic:** 8 simultaneous voices using the same route.
5. **Worst-case permitted graph:** 8 voices, maximum permitted active audio cables, all supported modules and CV/GATE/TRIGGER modulation.
6. **Patch change:** graph validation and graph planning outside the audio callback; measure peak load and verify that the callback performs no allocation, sorting or migration.
7. **Soak test:** representative and worst-case patch for at least 30 minutes; record deadline misses, underruns, event/patch queue drops and any drift.

Use at least the actual SDK audio block size. Add 128, 256 and 480 frames if the SDK supports those formats. The final configuration must follow the SDK, not an assumption.

## 4. Real-Time Budget

At 48 kHz, the available block time is:
- 128 frames: 2.667 ms;
- 256 frames: 5.333 ms;
- 480 frames: 10.000 ms.

At a confirmed 240 MHz clock, 128 frames correspond to approximately 640,000 clock cycles on one core. This is only a theoretical upper bound before OS, interrupt, DMA and audio-driver costs. Measure the actual available deadline on the target.

Acceptance:
- No audio deadline misses during the soak test.
- Target worst-case render budget: no more than 70% of the actual available audio deadline. 70–80% is conditionally acceptable only with demonstrated jitter/interrupt margin. Above 80%: NO-GO until optimized.
- No heap allocation, locks, graph sorting or file/flash I/O in the audio callback.
- No event or patch queue drops during the agreed stress test.
- C/JS semantics remain equivalent; performance optimization must not change patch or sound behavior.

## 5. RAM and Flash Budget

Report from the target linker map and runtime high-water marks:
- code/rodata and total firmware image;
- static engine, voice, graph, patch and queue storage;
- stack usage per relevant task, including worst-case high-water mark;
- heap usage outside the audio callback and peak allocation during patch changes;
- free RAM after all firmware components;
- flash space for firmware, UI assets and patch library.

Do not assume RAM or flash limits until the exact hardware variant and SDK linker configuration are established. Reserve an explicit safety margin; do not treat all reported free RAM as the engine budget.

## 6. Measurement Instrumentation

Preferred:
- cycle counter or hardware timer around the render callback only;
- separate callback worst-case, average, p95, p99 and maximum measurements;
- GPIO pulse around the callback if a logic analyzer/oscilloscope is available;
- counters for underrun/deadline miss, queue overflow and dropped events/patches;
- linker map, stack watermark and heap high-water mark;
- fixed build ID and hash for every fixture.

If pi32v2 does not expose a usable cycle counter, use a monotonic hardware timer with known resolution and validate measurement overhead.

## 7. Decision Points and Optimization Order

If the budget is exceeded:
1. Measure each module and voice to locate actual hotspots.
2. Inspect compiler optimization and generated code.
3. Reduce unnecessary transcendental operations in the sample loop (use LUTs/approximations only with numerical parity tests).
4. Reuse precomputed graph plans and coefficients where safe.
5. Consider lower polyphony or lower internal oversampling only as an explicit product decision.
6. Repeat all sound, parity, stability and real-time tests.

Do not silently reduce the voice limit, cable cap, sample rate or module functionality to make a benchmark pass.

## 8. Presets and Sound Baseline

All 13 existing factory patches must remain preserved and protected during baseline, implementation and migration. A later choice to show six patches as quick selections/favorites is a UI/selection choice only: the other seven must not be deleted, renumbered or overwritten. All 13 remain part of the reference and migration test matrix.

## 9. Current Status and Hard Limitation

- Existing `tests/c_perf.c` is a host benchmark using `clock_gettime`; its result must not be presented as an FM-1 result.
- The existing firmware roadmap cites an earlier x86 host measurement; it is at most a relative reference, not a target-capacity measurement.
- The FM-1 SDK toolchain build, linker map, emulator benchmark and physical target measurement have not been performed in this phase.
- Hardware GO requires both a successful target build and a measurement on a physical FM-1. Without both, the result remains **UNKNOWN / NO-GO for firmware deployment**.
- Firmware flashing or deployment is not part of this benchmark plan.
