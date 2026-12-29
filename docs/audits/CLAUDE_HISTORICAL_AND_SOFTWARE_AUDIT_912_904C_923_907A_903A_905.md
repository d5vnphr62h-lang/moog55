# Claude Work Orders — Historical and Software Audit
## Moog System 55 isolated references: 912, 904C, 923, 907A, 903A, 905

**Scope:** read-only audit first; isolated reference modules only.
**Status:** draft / not released / not allowed in production.
**PR:** #122 must remain Draft and unmerged.
**Branch under review:** `chatgpt/m55-v1-2-general-architecture-on-10fe223`

## Mandatory rules

1. Do not merge, deploy, flash hardware, alter firmware, edit stock mappings, or connect any module to the production engine.
2. Do not change factory presets, licenses, shared engine code, production DSP, or unrelated modules.
3. Do not silently convert a plausible circuit interpretation into a historical fact.
4. Distinguish evidence:
   - `verified`: directly supported by an identifiable primary source or reproducible test;
   - `inferred`: technically plausible interpretation, with reasoning;
   - `unverified`: not established;
   - `unknown`: insufficient evidence.
5. Give every module port, parameter, topology claim, and calibration claim its own provenance. A module-wide status must not overwrite individual claims.
6. Historical documentation validates historical claims; software tests validate software behavior. Neither substitutes for the other.
7. Do not invent source titles, page numbers, quotations, connector semantics, electrical ranges, or test results. Include exact source metadata and page/figure references when actually inspected.
8. First produce a findings report. Make no code changes during the first pass. For proposed fixes, give a separate patch plan and wait for approval before implementation.
9. Preserve the current public C/Python APIs unless a defect requires a proposed change. Any change must be mirrored across C and Python and include regression tests.
10. Report exact commands, compiler/interpreter versions, exit codes, and test counts. Clearly distinguish direct repository tests from locally reconstructed or mocked tests.

## Shared validation protocol

For each module:
- Inspect the contract, Python reference, C header, C implementation, and tests from the branch above.
- Check C/Python behavior parity, status-code mapping, boundary conditions, invalid-state handling, output/state atomicity on failure, numeric overflow, null pointers, and repeatability.
- Identify what the tests do **not** prove.
- Run the module's committed Python tests and the isolated C harness/CI workflow. Add no uncommitted claims of success.
- Check that the implementation is isolated: no production-engine call sites, registry promotion, preset changes, or runtime wiring.
- Deliver: findings table (severity, file/line, evidence, impact), test transcript, historical-source ledger, and proposed next actions.

## Work order 1 — 912 Envelope Follower

Files:
- `dsp/envelopes/env_follower_912_contract.md`
- `dsp/envelopes/env_follower_912.py`
- `dsp/envelopes/env_follower_912.h`
- `dsp/envelopes/env_follower_912.c`
- `tests/envelopes/test_env_follower_912.py`

Historical questions:
- Confirm the historical identity and function of the Moog 912; do not assume modern envelope-follower conventions are identical.
- Establish input/output signal type, rectification behavior, attack/release characteristics, control-voltage range, output impedance/load, and any trigger/gate output only where primary evidence supports them.
- Determine whether the proposed absolute-value detector and one-pole attack/release recurrence are a documented circuit model or merely a software approximation.
- Do not infer attack/release calibration or threshold values from this draft's defaults.

Software checks:
- Probe `tau=0`, very small/large finite tau, `tau * sample_rate` underflow/overflow, threshold boundary equality, negative audio, NaN/Inf, corrupted internal `env`, and output preservation on error.
- Check C/Python status parity and validate mutable configuration/state at processing boundaries.
- Add tests for independent state reset and exact attack/release recurrence if missing.

## Work order 2 — 904C Filter Coupler

Files:
- `dsp/filters/coupler_904c_contract.md`
- `dsp/filters/coupler_904c.py`
- `dsp/filters/coupler_904c.h`
- `dsp/filters/coupler_904c.c`
- `tests/filters/test_coupler_904c.py`

Historical questions:
- Verify that the 904C is correctly identified as a coupler for the 904A/904B and establish its actual routing, switch positions, polarity, level behavior, and whether the historical modes correspond to the draft's `bandpass` and `bandreject`.
- Verify whether series/parallel routing and the proposed arithmetic mean (0.5 factor) have historical support. Do not assume a simple average is the circuit's gain law.
- Check source evidence for control, connector, and signal-level details; leave unsupported details unknown.

Software checks:
- Validate invalid enum values, NaN/Inf inputs, finite-input addition overflow, output unchanged on error, and C/Python parity.
- Test both modes with polarity, phase, amplitude, and extreme finite values.
- The current model is a mathematical combiner, not a simulation of the 904A/904B filters. State this limitation explicitly.

## Work order 3 — 923 Filters

Files:
- `dsp/filters/filters_923_contract.md`
- `dsp/filters/filters_923.py`
- `dsp/filters/filters_923.h`
- `dsp/filters/filters_923.c`
- `tests/filters/test_filters_923.py`

Historical questions:
- Verify the 923's historical module name, noise outputs, filter sections, topology, slopes, cutoff controls, and connector behavior from primary sources.
- Determine whether the proposed one-pole LP/HP recurrence is an adequate software abstraction, and whether it is historically related to the actual passive RC sections.
- Do not conflate noise generation with filter behavior unless source evidence shows the internal routing.

Software checks:
- Check sample-rate/cutoff/state revalidation on every processing call, corrupted state, numeric overflow, output/state atomicity, cutoff near zero/Nyquist, and C/Python parity.
- Verify that HP and LP have independent state and that the HP output follows the declared recurrence.
- Test frequency response and DC/transient behavior, not only a single DC steady-state case.

## Work order 4 — 907A Fixed Filter Bank

Files:
- `dsp/filters/ffb_907a_contract.md`
- `dsp/filters/ffb_907a.py`
- `dsp/filters/ffb_907a.h`
- `dsp/filters/ffb_907a.c`
- `tests/filters/test_ffb_907a.py`

Historical questions:
- Verify all band center frequencies, bandwidth/Q, overlap, filter topology, band count, low/high-pass sections, control behavior, and output summing from primary source evidence.
- Verify whether the supplied nominal centers (350, 500, 700, 1000, 1400, 2000, 2800, 4000 Hz, plus 250 Hz LP and 5600 Hz HP) are historically correct. Do not silently treat draft values as factory specifications.

Software checks:
- The current implementation only stores ten gains and returns an average-gain scalar; it does **not** implement ten band filters. Mark it incomplete, not a functional fixed filter bank.
- Propose a DSP architecture only after topology and response requirements are sourced. Include filter stability, phase, gain calibration, summing headroom, sample-rate behavior, and per-band response tests.
- Test gain/index validation, NaN/Inf, corrupted arrays, and C/Python parity where processing exists.

## Work order 5 — 903A Random Signal Generator

Files:
- `dsp/noise/noise_903a_contract.md`
- `dsp/noise/noise_903a.py`
- `dsp/noise/noise_903a.h`
- `dsp/noise/noise_903a.c`
- `tests/noise/test_noise_903a.py`

Historical questions:
- Verify the exact historical 903A function and distinguish white noise, pink noise, random voltage, sample-and-hold, or other outputs only where source evidence supports each.
- Establish output count, connector behavior, level, spectrum, calibration, and any internal filtering from primary sources.
- Do not describe the LCG or Paul Kellet filter as a historical Moog circuit; they are software implementation choices unless documented otherwise.

Software checks:
- Check null-pointer handling in C, deterministic seed semantics, zero seed, full uint32 period/overflow semantics, white-noise distribution, pink-noise spectral slope, RMS/crest factor, startup transient, and long-run finite state.
- Compare C and Python output sequences sample-for-sample from identical seeds.
- The current test checks deterministic white output only; it does not validate pink-noise spectrum or bounds.

## Work order 6 — 905 Reverberation Unit

Files:
- `dsp/reverb/reverb_905_contract.md`
- `dsp/reverb/reverb_905.py`
- `dsp/reverb/reverb_905.h`
- `dsp/reverb/reverb_905.c`
- `tests/reverb/test_reverb_905.py`

Historical questions:
- Verify the 905's historical identity as a reverberation unit and determine the actual spring/reverberation architecture, controls, input/output levels, recovery/decay behavior, and connector arrangement.
- Compare the draft delay-feedback model against the physical spring system. Do not present a single delay line as a validated spring-reverb model.
- Identify what cannot be reconstructed from available documentation and leave it unknown.

Software checks:
- Validate delay length as a positive integer, feedback/mix finite ranges, buffer pointer, index and length invariants, corrupted state, and null pointers.
- Check numeric overflow and state/output atomicity on errors.
- Test impulse response, decay envelope, repeated impulses, silence, buffer wraparound, and C/Python parity.
- Report that the current C API uses integer status codes and map them explicitly before considering API consistency.

## Cross-module deliverables

1. `docs/audits/REPORT_912_904C_923_907A_903A_905.md`: one section per module, historical evidence ledger, software findings, and test results.
2. A table listing each claim as verified / inferred / unverified / unknown, with exact source reference.
3. A list of defects classified as blocker / major / minor / observation.
4. A proposed patch plan only; do not modify code until approved.
5. A final statement confirming no production-engine integration, no firmware/deployment, no merge, and PR #122 remains Draft.

## Required test entry points

Python:
- `python tests/envelopes/test_env_follower_912.py`
- `python tests/filters/test_coupler_904c.py`
- `python tests/filters/test_filters_923.py`
- `python tests/filters/test_ffb_907a.py`
- `python tests/noise/test_noise_903a.py`
- `python tests/reverb/test_reverb_905.py`

C regression harness:
- `tests/c/test_isolated_912_904c_923_907a_903a_905.c`
- Build with strict C99 and C11, `-Wall -Wextra -Werror -pedantic`, linking `-lm`.

**Do not report tests as passed unless the exact branch contents were executed and the command output is retained.**
