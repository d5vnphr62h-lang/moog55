# SDD ledger — plan: docs/superpowers/plans/2026-12-19-webplayer-firmware-parity.md

## Setup and rulings

- Baseline: PR #88 head `a6ef6eec1df87a7cbb9b6aa83f6711842f0ef6a3`; working branch `feat/webplayer-firmware-parity-2026-12-19`.
- Spec: `docs/superpowers/specs/2026-12-19-webplayer-firmware-parity-design.md` exists and is marked approved by the project owner.
- Pre-flight interfaces: Task 1 produces an evidence matrix; Task 2 consumes the approved `A.capabilities()` / `A.start()` contract and existing `web/audio.js` / `web/ui.js`. No shared production-code interface is introduced by Task 1.
- Ruling: this session's container cannot resolve `github.com`, so a local git worktree and local test execution are unavailable. Repository reads/writes were performed through the connected GitHub integration; verification was performed on the repository's GitHub Actions runner. Cost if wrong: local-only environment differences could remain undetected; CI logs are retained as evidence.
- Ruling: added this working branch to the existing host-validation push filter so every subsequent plan commit receives the existing host/bundle gate. This is test orchestration only; Task 2 will extend the same workflow with required Playwright installation and browser tests.

## Task 1: complete

- Inspected native firmware, web modules, test sources, MIDI profile separation, patch persistence, and parameter/control ranges.
- Created `docs/WEBPLAYER_FIRMWARE_PARITY_MATRIX.md` with evidence-backed status values, source/test references, concrete range mismatches, and ranked follow-on slices.
- Validation: GitHub Actions M55 host validation run #677, commit `98a53df1ce14a6d1eeb2f6b952363b5171090d2e` — exit 0.
  - Standalone build succeeded; committed `dist/m55-pocket.html` was unchanged.
  - `sh tests/run_all.sh` succeeded.
  - UI smoke test was skipped because Playwright is not installed in the current workflow; this is explicitly carried into Task 2.
  - Legacy C filter diagnostic reported 4 saturated combinations; engine-c v2 diagnostic reported 0.
  - No physical iPhone or FM-1 validation is claimed.


## Task 2: complete

- Added `A.capabilities()` with feature detection for AudioContext, AudioWorklet and Web MIDI; no user-agent checks.
- Hardened `A.start()`: synchronous gesture-path context creation/resume, explicit capability errors, cleanup on failed worklet initialization, and `A.ready` only after the graph is connected.
- UI keeps the local keyboard usable without Web MIDI and displays an audio-only status. A suspended/closed context can be resumed/recreated from the next pointer or keyboard gesture; the current patch is recommitted.
- Added four Playwright browser tests and made CI install pinned Playwright 1.56.0 + Chromium on Ubuntu 24.04. Desktop Chromium simulates Web MIDI absence and AudioWorklet absence; it does not emulate iOS Safari.
- TDD evidence: run #684 failed before implementation because `A.capabilities()` was missing; run #687 passed after implementation.
- Validation run #687, commit `8993577a1cd38c785f8fd4d538d44735916b65ca`: standalone bundle rebuilt and diff check passed; full `tests/run_all.sh` passed; headless UI smoke ran; all 3 browser capability/lifecycle tests passed.
- The standalone bundle was regenerated with literal-preserving replacement; a first manual generation collapsed `$$` into `$`, caught by the build diff check and corrected before the passing run.
- CI runner was pinned to Ubuntu 24.04 because Playwright 1.56's dependency installer did not support the then-current `ubuntu-latest` image (Ubuntu 26.04).

## Task 3: protocol recorded; device execution pending

- Created `docs/IOS_WEBPLAYER_VALIDATION_2026-12-19.md` with separate Safari audio-only and optional WebMIDI routes, plus device/browser result fields.
- No physical iPhone/Safari or FM-1 device was available to this session. Device tests are explicitly left pending; desktop Chromium results are not substituted.


## Final self-review and follow-up fix

- No independent sub-agent/reviewer tool was available in this session; performed a fresh source-level self-review of `web/audio.js`, `web/ui.js`, the browser tests, CI workflow and generated standalone bundle.
- Found an Important error-normalization defect: DOMException's deprecated `.code` is numeric, so `if (e && e.code)` could rethrow a raw `AbortError` rather than the stable `AUDIO_WORKLET_INIT_FAILED` wrapper.
- Added a regression that rejects `AudioWorklet.addModule()` with an `AbortError`; run #689 failed on the missing stable message as expected.
- Fixed the guard to rethrow only string error codes prefixed `AUDIO_`. This preserves internally generated capability errors while wrapping browser DOMExceptions consistently. Cleanup leaves `A.ready === false` and `A.ctx === null`.
- Final verification: GitHub Actions run #690, commit `6000a59c654f9aaf1e55ef2072ed429602be6db3` — success. All 4 browser regressions passed; headless UI smoke, full host suite and standalone bundle diff check passed.
- Remaining limitation: this was a self-review, not an independent reviewer pass; physical iPhone/Safari and FM-1 validation remain pending.


## Follow-on FX parameter contract slice

- Source audit confirmed firmware FX panel and AUX persistence limits: delay time 0.01–1.2 s; reverb decay 0.1–6.0 s. The browser editor had narrower ranges (0.05–1.0 s and 0.3–6.0 s).
- TDD RED: commit `5c05f351dc44a07c37660eeb6c1190492946c126` added `FX editor ranges match firmware panel limits for delay time and reverb decay`. GitHub Actions run #694 failed as expected at `delay minimum must match firmware 10 ms`; the preceding patch/engine tests passed.
- GREEN implementation updates only the two parameter descriptors in `web/model.js` and regenerates the embedded source in `dist/m55-pocket.html`. No firmware C changes; no target firmware build is required for this JS-only slice.
- Deferred discrepancy: AUX storage accepts delay feedback through 0.95, but firmware panel editing and browser UI clamp to 0.90. Keep the public UI cap at 0.90 pending a deliberate contract decision.
