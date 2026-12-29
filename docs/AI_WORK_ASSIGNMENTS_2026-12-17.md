# AI Work Allocation — M55 Pocket / Moog System 55

**Date:** 2026-12-17  
**Goal:** build one shared instrument: a playable System 55 web player and a corresponding standalone FM-1 firmware. The web player is the development/test host; firmware for the physical M-VAVE FM-1 is the ultimate hardware target.

This document is the current task allocation. It supersedes older, conflicting suggestions for parallel reimplementations. It does not authorize merges, firmware flashing, license changes or builds explicitly blocked by a safety boundary.

## 1. Owner / ChatGPT — Integration and Implementation

ChatGPT is the technical coordinator and owner of the integrated implementation. Do not create separate parallel synthesizer projects.

### Primary task: web player
1. Continue in the existing `web/` app; do not restart or create a generic new synthesizer UI.
2. Preserve the recognizable FM-1 landscape interface, 240×240 LCD, 27 playable keys F3–G5, existing encoder/button controls and all 13 existing patches.
3. Make the System 55 module chain genuinely audible and patch-controlled: 950 Keyboard/Gate → 921 VCO → 984 Mixer → 904A Ladder Filter → 902 VCA → audio output, with two independent 911 contours and 903A noise.
4. Keep AUDIO, CV, GATE and TRIGGER as explicit signal domains. A drawn cable must represent a real DSP connection; no decorative patch bay.
5. Preserve existing transport/MIDI functionality and test note-on/off, STOP/PANIC, voice release, patch changes, encoder controls and disconnect behavior.
6. Resolve UI provenance through an independent rewrite of `web/index.html` and `web/style.css`, preserving the existing DOM contract. Do not make an authorship declaration on the owner's behalf or copy code with unclear rights.

### Parallel task: firmware
1. Treat `engine-c/` as a candidate for the shared portable DSP core; `dsp-c/` v0.3.1 remains frozen.
2. Keep web, host and FM-1 adapters separate from the shared DSP core.
3. Enforce real-time requirements: no allocation, locks, I/O or unbounded operations in the audio callback; fixed memory limits; correct event queue and sample-accurate events.
4. Develop firmware preparation and host-independent tests in parallel, but do not claim a target build or hardware operation without evidence.
5. No firmware flashing without explicit authorization, a proven recovery procedure and a stock backup.

### Working rules
- Inspect existing main and relevant PRs first; integrate deliberately and do not copy prototypes blindly.
- Run available tests and report exactly which tests were and were not executed.
- Commit only bounded, reviewed changes. Do not merge PRs without explicit owner authorization.
- No root LICENSE, SPDX headers or license changes until provenance/compatibility is resolved.
- Do not bypass a blocked firmware build. Ask permission for the exact build action and directory.

## 2. Claude — Independent Implementation Review and Focused Engineering

Claude works from the current GitHub main and reviews concrete commits/branches from the primary implementation. Claude does not build a second web player or start an alternative architecture.

### Assignment A — review the System 55 vertical slice
- Check the module graph and signal routing against the signal chain above.
- Check whether patch data, DSP routing, LCD module display and cable display share one source of truth.
- Check the two independent 911 instances, gate/trigger semantics, VCO pitch/FM/sync, mixer headroom, filter stability and VCA envelope.
- Check that all 13 patches, 27 playable keys and FM-1 controls remain intact.
- Provide reproducible findings with file/path, function, severity, test case and proposed minimal correction.

### Assignment B — firmware review
- Check the C engine API/ABI and adapter boundaries for fm1-base.
- Verify upstream contracts only against pinned source versions; record exact BSP submodule SHA, toolchain and unresolved assumptions.
- Assess callback safety, memory, event queue, output format and feasible test strategy.
- Explicitly distinguish source inspection, host-simulator build, target build and physical hardware test.

### Claude output
- Deliver a concise review with findings and priority; add a test proposal where useful.
- Do not change licenses, flash hardware or merge a PR.
- Avoid a generic handover letter or duplicate status document.
- If Claude changes code, make only a small, bounded fix on a separate branch with tests and a clear diff; no broad reimplementation. Primary implementation and integration remain with ChatGPT.

## 3. Gemini — Independent Audit, No Code Production

Gemini receives only bounded research and review questions. The user assigns the task through a pasted document/prompt. Gemini does not write to the repository, create commits/PRs or modify code, patches, licenses or project files.

### Gemini task 1 — audit PRs #26–#28
Assess the existing isolated prototypes for the 911 envelope, 984 mixer and 902 VCA/chain:
- C11 correctness, edge cases, finite-value handling and numerical stability.
- Trigger versus gate, independent envelope instances and voice/polyphony behavior.
- Real-time suitability: fixed execution time, no allocation/locks/I/O in processing.
- Test coverage and missing acceptance tests.
- For each prototype, recommend keep / modify / reject with exact technical rationale. Do not write a replacement implementation.

### Gemini task 2 — focused RemoteFM1 source verification
- Read only the explicitly relevant RemoteFM1 source index and pinned source files referenced by the repository.
- Verify MIDI message mapping for 27 keys, buttons, encoder-relative modes, MASTER and any LED/display feedback.
- Distinguish documented protocol, assumptions and behavior actually observed on physical hardware.
- Check upstream license notices and reuse boundaries for each relevant file; do not make a general license conclusion without file-level evidence.
- Keep the RemoteFM1/AUv3/host-bridge layer separate from the custom M55 modular DSP engine.

### Gemini output
- Deliver only an audit report/text to the user or proposed feedback text.
- No code, files, commits, branches, PRs, merges or license changes.
- Do not propose a new architecture that ignores the existing M55 Pocket direction or FM-1 hardware constraints.

## 4. Shared Acceptance Criteria

- The web player continues to show the existing FM-1 layout and remains usable in landscape.
- Exactly 27 keys always play notes; keys are not repurposed for menu navigation.
- All 13 existing patches remain selectable and load without regression.
- Every visible patch cable corresponds to a real, validated DSP route.
- STOP/PANIC safely terminates active notes and transport; gate release and voice stealing are tested.
- The C core and JS engine are compared on agreed scenarios with measurable tolerances.
- Firmware claims are labelled as source-inspected, host-simulator-tested, target-built or physically tested; these statuses are not interchangeable.
- No merge or flash without explicit owner authorization.

## 5. Status at the Start of This Assignment

- PRs #26–#28 are isolated prototypes and are not integrated into the main engine.
- PR #30 describes the System 55 vertical slice but does not implement it.
- Firmware foundations and callback contracts have been partially inspected in source; host-simulator build and physical FM-1 test have not been demonstrated.
- UI provenance remains unresolved; an independent rewrite of the two UI files is the chosen route.
- The selected license direction for new original M55 code is MPL-2.0, but no root LICENSE is to be added until provenance and reuse boundaries are established.

**In short:** ChatGPT integrates and builds. Claude reviews concrete implementations and firmware readiness. Gemini performs independent, bounded audits and provides feedback only; Gemini writes nothing to the repository.

## 4. Maintainer Status Update — 2026-12-17

### ChatGPT integration work
- Consolidated PR #36 and its 911 review-fix PR #37; merged the combined change into `main` as `eb4a4ee69bcde05ec13d04092bf078d8e4eda178`.
- Closed duplicate/older standalone module proposals #26–#28 and superseded PR #36. Their history remains available; unique ideas not included in the integrated patch model are documented in the closure comments.
- Added the compatibility-safe next-step design at `docs/911_EG_A_EG_B_INTEGRATION_PLAN.md`.
- Added GitHub Actions host validation at `.github/workflows/ci.yml`; main and PR #38 host-suite runs completed successfully.
- Merged PR #41/#42 for MIDI hardening and USB/BLE transport, stock/RemoteFM1 profile separation, MIDI OUT and V16 key-LED mirror.
- Merged PR #38 follow-up (`dc410c21a74fced3dcdfbd163a9a785ea0651e5e`) for absolute stock MIDI-learn defaults and profile-safe key-LED output. Host CI and GitHub Pages deployment passed; physical FM-1 validation remains open.

### Claude transport assignment — superseded
- The original USB-C/BLE-MIDI investigation requested from Claude in PR #38 was taken over by ChatGPT and is now integrated through PR #42 and PR #38.
- Claude should not duplicate or modify the merged transport files. A separate independent review may be requested later; hardware testing remains outstanding.

### Gemini boundary
- Audit and feedback only. No implementation branches, code edits, commits, PRs, merges or license changes.

### Maintainer constraints
- No firmware flash without explicit owner approval, stock backup and proven recovery route.
- No root `LICENSE` or SPDX headers until original UI provenance is resolved and the replacement UI is independently authored.
- No claim of physical USB/BLE, iOS Web MIDI or FM-1 compatibility without real-device verification.
