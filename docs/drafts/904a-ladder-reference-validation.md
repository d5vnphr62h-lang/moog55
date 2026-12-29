# Draft — 904A ladder reference and numerical validation

**Status:** DRAFT / DESIGN PROPOSAL  
**Scope:** Moog Modeler 55 C11 engine, module `m55_904a`  
**Production-code changes:** None proposed in this document  
**Merge / release status:** Not approved; no merge or hardware-validation claim

## 1. Purpose

Define a reproducible host-side validation plan for the existing four-pole, 904A-inspired ladder implementation. The plan has two separate goals:

1. Verify the current implementation's measurable response, numerical stability, and recovery from non-finite inputs.
2. Compare its response with selected independent ladder-filter reference models from `ddiakopoulos/MoogLadders`.

The reference models are numerical comparators, not golden truth for a physical Moog 904A. Agreement with them does not establish circuit-level equivalence or hardware sound quality.

## 2. Source baseline inspected

Repository branch inspected: `claude/m55-base-2026-12-28`.

| File | Blob SHA | Relevance |
|---|---|---|
| `engine-c/modules/m55_904a.h` | `0f3502ecd5ac33f36636e489378dcccbf341ff71` | Actual public API and state structure |
| `engine-c/modules/m55_904a.c` | `ef1dfc39d5bea3f16810cc783e0101497d5db263` | Current implementation |
| `engine-c/modules/test_m55_904a.c` | `c90a3b6a2e4b849b498c95c57818339080810125` | Existing module tests |
| `engine-c/build_and_test.sh` | `badb01814aec4ab6cb2a570e3946a7a1f1894237` | Existing host test entry point |

The real API is:

- State: `m55_904a_state_t`
- Reset: `m55_904a_reset()`
- Processing: `m55_904a_process(state, input, cutoff_hz, resonance, sample_rate, calibrated)`

The process function has a `calibrated` argument. The implementation uses 2× internal oversampling, nonlinear stage saturation, feedback, and separate calibrated and legacy coefficient paths. The state contains four stage values plus `feedback_prev`, `input_prev`, and `output_prev`.

The initially proposed test snippet used a different header, type, function names, and call signature. It therefore cannot be compiled unchanged against this repository baseline.

## 3. Existing test coverage

The current `engine-c/modules/test_m55_904a.c` already:

- runs impulse/stress input at 22.05, 44.1, 48, and 96 kHz;
- exercises both calibrated and legacy modes;
- checks finite output and bounds output/stage values during the stress loop;
- verifies reset clears the state;
- sends NaN/Inf parameter cases and checks finite return values;
- checks the null-state return path.

The existing test does **not** establish the measured −3 dB cutoff location, compare against an independent reference model, or inspect every state member after invalid-input recovery. Its current NaN/Inf sequence also does not test a clearly defined invalid-sample → ordinary-valid-sample recovery contract.

## 4. Review of the initial test proposal

The supplied test is useful as a starting point, but the following changes are required before it can support a cutoff-accuracy or parity claim:

1. **Use the repository API.** Include `m55_904a.h`, use `m55_904a_state_t`, call `m55_904a_reset()`, and pass both the sample rate and `calibrated` flag.
2. **Measure the cutoff rather than merely bounding attenuation.** An assertion such as −1 dB to −20 dB at the requested cutoff only establishes a broad attenuation range. It does not prove a −3 dB point.
3. **Define the reference level.** Measure passband gain at a declared low reference frequency (for example 20 Hz, provided the selected cutoff and test conditions make that a valid passband reference), then calculate relative gain in dB.
4. **Locate the crossing.** Sweep test frequency and interpolate or binary-search the frequency at which the relative magnitude first reaches −3.0103 dB. Report the measured cutoff and error relative to the requested cutoff.
5. **Reset state between independent resonance cases.** Do not carry filter state from one resonance step into the next.
6. **Test both coefficient modes.** Run the same documented cases with `calibrated=true` and `calibrated=false`; report them separately.
7. **Inspect recovery state.** After NaN and positive/negative infinity inputs, inspect all four `stage[]` entries and all three scalar state members. Then feed ordinary finite samples and verify the state and output become and remain finite.
8. **Separate stability from parity.** Finite/bounded output is a stability check, not evidence of parity with another filter.

## 5. Proposed host-test structure

Add a separate focused test, provisionally:

`engine-c/modules/test_m55_904a_reference.c`

Keep the existing production implementation unchanged during this stage.

### 5.1 Cutoff-response measurement

For each sample rate (at minimum 44.1 and 48 kHz), each coefficient mode, and requested cutoff values 250, 1,000, and 4,000 Hz:

- reset the state before each frequency measurement;
- drive a sinusoid at a documented amplitude;
- discard a documented settling interval;
- calculate steady-state RMS over an integer or sufficiently long number of cycles;
- normalize the response to the low-frequency passband reference;
- find the −3.0103 dB crossing by a frequency sweep followed by interpolation or a bounded search;
- report requested cutoff, measured cutoff, relative error, sample rate, and coefficient mode.

The acceptance tolerance must be selected and justified before the test is treated as a gate. Do not silently adopt a broad attenuation window as a −3 dB tolerance.

### 5.2 Resonance and bounded-state stress

For a declared resonance grid from 0 through 0.99:

- reset state at the beginning of each grid point;
- use repeatable input, cutoff, and sample-rate conditions;
- check output and every state member for finiteness on every sample;
- record peak absolute output and peak absolute state;
- distinguish the implementation's explicit state clamps from a claim that the filter is dynamically stable for all possible inputs.

Test calibrated and legacy modes independently.

### 5.3 Non-finite input recovery

For each of NaN, positive infinity, and negative infinity:

1. Reset the state.
2. Inject the invalid input with otherwise valid parameters.
3. Check output and all state members for finiteness.
4. Feed a finite sample sequence using valid parameters.
5. Check every output and state member throughout the recovery sequence.

Record the precise recovery contract. The current implementation forms its first oversampled input from `input_prev` and the current input, then stores the current input in `input_prev`. An invalid input can therefore affect the first half-step of the next call; the test should characterize this behavior rather than assume that the first following sample is numerically identical to a clean-state sample.

## 6. Independent reference models

The proposed references are:

- `MicrotrackerModel.h` — MicrotrackerMoog model.
- `KrajeskiModel.h` — KrajeskiMoog model.

These are different algorithms and should be treated as separate comparators. Their cutoff and resonance controls, nonlinearities, state update equations, and output scaling are not identical to the M55 implementation. Direct sample-by-sample equality is therefore not an appropriate default criterion.

A meaningful comparison should first align sample rate, input amplitude, cutoff interpretation, resonance setting, warm-up, and measurement method. Compare measurable response features (for example passband gain, −3 dB cutoff, resonance peak, and stability envelope). Any time-domain error metric must be accompanied by an explanation of the parameter mapping and why the signals are expected to be comparable.

### Licensing and provenance gate

Before copying or adapting any upstream code into this repository:

- verify the exact license and any source-file header for each selected file and helper it depends on;
- preserve attribution and license notices;
- do not infer a repository-wide license from one model's header;
- do not copy helper code with unclear provenance until its status is resolved.

The project notes identify Microtracker and Krajeski as Unlicensed/Unlicense references, but this remains a file-level provenance check before code reuse. A clean reference-only test design can avoid importing upstream implementation code until that check is complete.

## 7. Build and CI integration — deferred

The existing test runner is `engine-c/build_and_test.sh`. A focused test should initially be compiled and run independently with strict C11 warnings and address/undefined-behaviour sanitizers, using the actual module path and header.

Only after the standalone test is reviewed and repeatable should a separate proposal be made to add it to `engine-c/build_and_test.sh`. Do not modify the existing test runner as part of this documentation-only draft.

The initial command shape, subject to the final test filename, is:

```sh
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Iengine-c/modules \
  engine-c/modules/m55_904a.c \
  engine-c/modules/test_m55_904a_reference.c \
  -lm -o /tmp/test_m55_904a_reference
/tmp/test_m55_904a_reference
```

This command is a proposed invocation, not a reported test result.

## 8. Evidence and acceptance status

| Item | Current status |
|---|---|
| Existing module API and implementation inspected | SOURCE-VERIFIED for the recorded branch/file SHAs |
| Existing 904A test coverage inspected | SOURCE-VERIFIED for the recorded file SHA |
| Initial pasted test compiled against this repository | NOT VERIFIED; API/path mismatch identified |
| −3 dB accuracy of current implementation | NOT TESTED by this draft |
| Microtracker/Krajeski numerical comparison | NOT TESTED |
| Sanitizer result for a new focused test | NOT RUN |
| FM-1 target performance or hardware audio behaviour | HARDWARE-PENDING |
| Physical Moog 904A equivalence | NOT ESTABLISHED |

No parity, sound-equivalence, hardware-readiness, or release claim follows from this proposal.

## 9. Next review steps

1. Review the proposed measurement definitions and acceptance tolerances.
2. Resolve file-level license/provenance for both reference implementations and required helpers.
3. Implement the standalone test only after those design points are settled.
4. Run strict C11 and sanitizer builds; preserve exact commit SHA and logs.
5. Review the numerical results before deciding whether the test belongs in the shared test runner.
6. Keep target-device and physical FM-1 validation separate from host CI evidence.

**Change boundary:** This document records a test proposal only. It does not authorize changes to `m55_904a.c`, production DSP coefficients, the existing test runner, packaging, firmware, licenses, or release status.
