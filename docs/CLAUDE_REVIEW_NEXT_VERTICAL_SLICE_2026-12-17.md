# Claude — Focused Review Assignment for the Next System 55 Vertical Slice

Date: 2026-12-17  
Goal: independent technical review of the next concrete implementation step. ChatGPT remains responsible for implementation and integration.

## Context and Fixed Constraints

- Project: M55 Pocket / M-VAVE FM-1 / Moog System 55.
- Preserve the existing FM-1 layout: landscape, 240×240 LCD, seven encoder-detent inputs plus MASTER, 27 musical keys F3–G5 and the existing function buttons.
- Preserve all 13 existing patches and keep their regression tests passing.
- `dsp-c/` v0.3.1 remains frozen. New portable DSP development belongs in `engine-c/`.
- The web player uses `web/m55-worklet.js`; the C engine is the firmware-oriented portable core. Where possible, both implementations must share the same signal and envelope semantics.
- No firmware flashing, license changes or PR merges.
- No new FM-1 interface or general architecture redesign.

## Assignment 1 — Review PRs #26–#28 as an Integration Base

Inspect the current PR diffs and current `main` files. Review each PR separately:

1. PR #26: 911 contour generator.
2. PR #27: 984 four-channel mixer.
3. PR #28: 902 VCA and composition test.

For each PR, report:
- concrete C11 correctness issues and edge cases;
- sample-rate and timing behavior;
- trigger, gate, retrigger and release semantics;
- finite-value handling and parameter clamping;
- real-time safety (no allocations, locks, I/O or unbounded loops in render);
- missing tests;
- explicit recommendation: keep, modify or reject.

## Assignment 2 — Design Review of the Integrated Vertical Slice

Assess the existing design in `web/m55-worklet.js`, `web/model.js`, `engine-c/m55_dsp.c` and `engine-c/m55_dsp.h`.

The next slice must demonstrably support this signal chain:

`950 Keyboard/Gate → 921 VCO → 984 Mixer → 904A Ladder Filter → 902 VCA → Output`

With two independently controlled 911 contours:
- EG-A for filter CV;
- EG-B for VCA amplitude;
- independent parameters, gate/retrigger and state for each envelope;
- patch cables must change the actual DSP route and exactly match what the LCD draws.

Check especially whether the existing single `EG1` source, ADSR fields and current `VCA` modulation allow this without breaking legacy patches. Provide a minimally compatible data/event contract and identify where JS and C implementations may diverge.

## Assignment 3 — Firmware Readiness

Review the C engine for:
- C11 portability and header compatibility;
- SPSC queue contract and event processing;
- fixed memory bounds and callback safety;
- sample-accurate event processing;
- STOP/PANIC, gate release and voice stealing;
- potential libm/CPU costs for the FM-1 SoC.

Distinguish source inspection, host build/test and actual FM-1 hardware validation. Do not claim hardware compatibility based on source code alone.

## Expected Output

Create one review document with:
1. Executive summary (maximum 10 bullets).
2. Findings with path, function/symbol and severity P0–P3.
3. Concrete corrections with minimal scope.
4. Acceptance test matrix for JS, C and later physical FM-1.
5. Open questions ChatGPT must resolve before implementation.

## Boundaries

- Do not modify files, branches, commits, PRs or licenses.
- Do not write a second web player or build an alternative interface.
- Do not implement a parallel engine.
- No broad architecture redesign.
- Report only verifiable findings; label suspicions explicitly.
- Provide the review as text in your response to the user; do not write to the repository.

Relevant source files are in the repository. Start from current `main` and the complete diffs of PRs #26, #27 and #28.

## Addendum 2026-12-17 — PR #36 Is Now Available

Also review the draft PR:
https://github.com/d5vnphr62h-lang/moog55/pull/36

Branch: `feature/system55-911-integration`.

This PR extracts the 984 four-channel sum and 902 gain law as reusable C11 modules and uses corresponding scalar helpers in the AudioWorklet. The existing gain calibration (`/3` after the mixer), VCA modulation order and exponential response are deliberately preserved.

Check specifically:
- Whether the 984 module is semantically equivalent to the current three VCO levels plus 903A noise input.
- Whether old and new render paths are mathematically equivalent for normal finite input values.
- Whether the 902 helper exactly preserves the old linear/exponential gain law, including velocity, modulation and gain ceiling.
- Whether C/JS parity, regression and sanitizer build commands link all new C module files correctly.
- Whether the new unit tests cover the relevant edge cases.
- Whether the module APIs are suitable for the later FM-1 adapter without heap allocation or hidden state.

GitHub currently reports no workflow runs for this PR. Tests have been added but not yet run locally; therefore mark them as unvalidated.

Also provide a concrete, minimal proposal for the next step: two independent 911 contour generators per voice (EG-A for 904A filter CV and EG-B for 902 VCA), preserving legacy patch compatibility. Do not write code or repository files.

## Addendum 2026-12-17 — 911 Module Added to PR #36

PR #36 now also contains the first concrete 911 contour implementation:
- `engine-c/modules/m55_911.h/.c`: Delay, Attack, Decay, Sustain and Release;
- gate-rising starts, gate-falling release, trigger-rising retrigger while gate remains high;
- caller-owned state, allowing two independent instances;
- corresponding JavaScript implementation in `web/m55-worklet.js`;
- C and JS unit tests plus build/sanitizer script integration.

Review this new implementation specifically for:
1. exact behavior at gate/trigger transitions, retrigger during delay/attack/decay/release and note-off before delay ends;
2. timing and sample-rate behavior, including zero-time segments, NaN/Inf and state reinitialization;
3. C/JS numerical equivalence and possible boundary differences at segment transitions;
4. whether the API supports two independent 911 instances per voice;
5. missing tests and possible defects in the new unit tests.

Important scope boundary: the 911 module is not yet connected to production voice rendering. There is therefore no EG-A/EG-B voice state, no EG-A → 904A CV route and no EG-B → 902 VCA route. Assess this as a module foundation, not completed System 55 envelope integration. Provide a minimal concrete integration contract that preserves legacy patch data and all 13 existing patches.

The new module tests have been added but not run; there are no GitHub Actions runs for the current branch head. Do not assume the tests pass. Remain feedback-only: no repository changes, commits, branches or PR actions.
