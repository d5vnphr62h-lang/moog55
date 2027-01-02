# Gemini follow-up — independent code audit and targeted tests

You already supplied `M55_Pocket_Engine_Implementation.zip`. The maintainer has now inspected it and run `bash tests/run_all.sh`: all five supplied C11 test programs pass on the host.

You have previously said you cannot access the GitHub repository. Do not assume repository access. This task is designed to work from the attached ZIP and the additional source bundle supplied alongside this document.

## Your task — do the work, do not describe a plan

Do not respond with an explanation of what you intend to do. Inspect the actual source and run additional tests. Return only concrete findings, test evidence, and useful patches or replacement files.

### A. Verify these suspected defects

1. **Audio callback allocations/leaks:** inspect `src/m55_core.c` around `m55_core_process()`. Verify whether module constructors allocate state and frame buffers on each render call, and whether freeing only `tmp_*.state` leaves constructor-owned buffers leaked. Reproduce with ASan/LSan or a small allocation-count harness. Provide exact file/line evidence.
2. **SPSC queue correctness:** inspect producer/consumer indices and `dropped_events`. Determine whether the implementation is actually data-race-free under C11. If not, provide a minimal correct C11 atomic implementation, including memory orders, wrap/full semantics and target caveats.
3. **Sample offsets:** test whether `sample_offset` is honoured within a block. Provide tests for offsets 0, middle, last valid sample, and out-of-range values. Define deterministic handling.
4. **Graph execution:** prove whether cable records affect DSP routing. Trace a cable from graph registration to audio output. If it is metadata only, show the evidence.
5. **Polyphony:** test two simultaneous held notes. Determine whether both voices contribute to output or whether one pitch overwrites the other. Compare with the intended 8-voice design.
6. **Partial initialization cleanup:** force constructor/allocation failures where practical and test whether all earlier allocations are released.
7. **Numerical/DSP checks:** add useful tests for oscillator frequency/aliasing behavior, 904A response/stability, 902 transfer curve, 911 stage timing/retrigger, pink-noise spectrum, and 921 polynomial approximation error. Distinguish tested behavior from approximation claims.
8. **Existing independent module prototypes:** inspect the supplied PR #26/#27/#28 files. Compare the 911, 902 and 984 APIs/semantics against your implementations. Identify concrete incompatibilities, duplicate symbols/files, behavioral regressions or a better shared API. Do not blindly merge or replace either implementation.

### B. Run the tests

- Run the existing suite.
- Run ASan/UBSan and LSan if available.
- Add focused regression tests for every confirmed issue.
- Compile with strict C11 warnings as errors.
- If the environment lacks a sanitizer/toolchain, say exactly which command was unavailable. Do not claim a test passed if it was not run.

### C. Deliverables

Return:
1. A concise prioritized defect list with severity, exact file/line, reproduction and impact.
2. Actual test commands and complete pass/fail results.
3. Minimal code fixes for defects that can be fixed safely in this standalone candidate.
4. New regression tests.
5. A ZIP containing only the changed/new source and test files plus a patch/diff against the supplied baseline.
6. A short report marking each conclusion VERIFIED / INFERRED / NOT VERIFIED.

### D. Boundaries

- Do not change the existing repository or claim repository access.
- Do not modify the frozen `dsp-c/v0.3.1` or the 13 existing repository patches.
- Do not add a root LICENSE or relicense files.
- No GPL RemoteFM1 code, Ableton Link, proprietary SDK binaries or undocumented firmware.
- Do not claim FM-1 hardware, BLE/USB/MIDI, iOS/AUv3, browser parity or target timing without actual evidence.
- Do not spend the response explaining your intended approach. Perform the audit, run the tests and return the evidence and artifacts.
