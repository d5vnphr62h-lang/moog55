# M55 Pocket webplayer ↔ firmware parity Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Establish an evidence-backed firmware/webplayer parity baseline and make iPhone Safari audio startup and touch playback a verified first-class path without requiring Web MIDI.

**Architecture:** Extend the existing player in place. First create a traceable parity matrix from native firmware, browser implementation and tests; then harden browser capability detection and startup around the existing AudioContext/AudioWorklet engine. Do not rewrite the DSP, introduce a native iOS wrapper, or conflate stock FM-1 V16 with RemoteFM1.

**Tech Stack:** C firmware, browser JavaScript, Web Audio API, AudioWorklet, existing Node host tests, Python Playwright UI smoke test, GitHub Actions, standalone HTML generator.

**Spec:** `docs/superpowers/specs/2026-12-19-webplayer-firmware-parity-design.md`

## Global Constraints

- Preserve the recognizable FM-1 landscape UI and exactly 27 playable keys.
- iPhone Safari playback must work without Web MIDI, a native companion app, or a special browser.
- MIDI availability is runtime-feature-detected; absence of Web MIDI must not block local audio.
- Start/resume AudioContext from a user gesture; never rely on autoplay.
- Keep browser/USB/BLE I/O outside the real-time audio callback.
- Keep stock FM-1 V16 and RemoteFM1 protocol profiles separate.
- Keep `web/*.js` as source of truth; regenerate `dist/m55-pocket.html` with `tools/build_standalone.py`.
- Do not copy GPL project code, vendor firmware, factory presets, logos, artwork or SDK binaries.
- Do not choose a root project license or redistribute unresolved third-party materials in this work.
- No merge, firmware flash or release without explicit owner approval.
- Desktop CI evidence is not evidence of physical iPhone or FM-1 behavior.

## Review Focus

- AudioContext or AudioWorklet missing: the player must show a clear compatibility error rather than throw an opaque exception or falsely report readiness.
- iOS gesture/autoplay restrictions: the first user action must synchronously create/resume the audio context; no asynchronous preflight may consume the gesture.
- Web MIDI unavailable: audio and all local touch controls must remain usable, with MIDI controls clearly marked unavailable.
- Backgrounding/interruption: returning to the page must allow an explicit audio resume without duplicate worklet nodes or duplicate module initialization.
- Small landscape viewport and safe-area insets: all 27 keys and essential controls must remain reachable without relying on orientation-lock support.

---

### Task 1: Create an evidence-backed firmware/webplayer parity matrix

**Files:**
- Create: `docs/WEBPLAYER_FIRMWARE_PARITY_MATRIX.md`
- Read-only evidence sources: `firmware/app/app.c`, `firmware/app/patch_state.h`, `firmware/app/user_patches.c`, `firmware/app/factory_patches.c`, `web/model.js`, `web/m55-worklet.js`, `web/audio.js`, `web/transport.js`, `web/fm1link.js`, `web/ui.js`, `tests/*.js`, `tests/run_all.sh`

**Interfaces:**
- Produces a maintained matrix with columns: capability, firmware evidence, web evidence, automated test evidence, parity status, platform limitation, next implementation slice.
- Status values are restricted to: `matched`, `partial`, `missing`, `hardware-only`, `blocked`, `not-yet-verified`.
- Every nontrivial claim must identify a repository path and symbol/test name; do not infer support from a roadmap or screenshot alone.

- [x] **Step 1: Inspect native firmware capability sources** and record exact symbols/paths for synthesis, dual 911/legacy ADSR, CV/patch cables, FX, presets, pattern sequencer, Moog 960, arpeggiator, physical controls, MIDI and persistence.
- [x] **Step 2: Inspect browser implementation and tests** and record the corresponding modules, public UI workflows and tests. Include explicit partial/missing items already identified in the design, including V16 CC70–93 FX control and FM-1 screen feedback.
- [x] **Step 3: Write the matrix** with evidence and status for every required capability family in the approved design. Separate stock V16, RemoteFM1 and browser-only capabilities.
- [x] **Step 4: Review for unsupported claims** by checking each row against source and test files. Mark hardware-only or not-yet-verified where no automated or physical evidence exists.
- [x] **Step 5: Run `sh tests/run_all.sh`** and `python3 tools/build_standalone.py && git diff --exit-code -- dist/m55-pocket.html`; record the actual result and any pre-existing failures in the matrix or handoff.

### Task 2: Make browser audio capability and startup failure explicit

**Files:**
- Modify: `web/audio.js`
- Modify: `web/ui.js`
- Modify: `web/index.html` only if a dedicated status element is needed
- Create: `tests/ios_browser_capabilities.py`
- Modify: `tests/run_all.sh`
- Modify: `.github/workflows/ci.yml`
- Regenerate: `dist/m55-pocket.html`

**Interfaces:**
- `A.capabilities()` returns a plain object with boolean fields `audioContext`, `audioWorklet`, and `webMidi`; it must use runtime feature detection and must not inspect user-agent/browser names.
- `A.start()` continues to resolve when startup succeeds and rejects with a stable, user-displayable error when AudioContext or AudioWorklet is unavailable or worklet initialization fails. It must not set `A.ready` before the complete graph is connected.
- The UI displays the startup error and keeps the local interface usable. Web MIDI absence is informational only and must not prevent audio startup.

- [x] **Step 1: Create `tests/ios_browser_capabilities.py` with four named scenarios**: `test_audio_works_without_web_midi` removes `navigator.requestMIDIAccess`, starts audio through a user gesture and asserts a running AudioContext plus 27 local keys; `test_missing_audio_worklet_fails_cleanly` removes AudioWorklet and asserts a clear compatibility error; `test_suspended_audio_context_resumes_on_next_pointer_gesture` verifies gesture-based resume; `test_worklet_module_failure_cleans_up_with_stable_error` forces `addModule()` to reject with `AbortError` and verifies cleanup plus a stable error.
- [x] **Step 2: Run the new browser tests against the current implementation** and confirm both fail for the expected behavior before changing production code.
- [x] **Step 3: Implement `A.capabilities()` and guarded `A.start()`** in `web/audio.js`; keep AudioContext creation and `resume()` directly in the initiating user gesture path. `A.capabilities()` must report Web MIDI absence independently of audio capability.
- [x] **Step 4: Add UI status/error handling** in `web/ui.js` without hiding or disabling the 27-key touch keyboard when Web MIDI is unavailable.
- [x] **Step 5: Add the new script to `tests/run_all.sh`** after the existing UI smoke test. Keep local optional-skip behavior only for developer machines without Playwright.
- [x] **Step 6: Make CI execute the browser test** by installing the pinned Playwright Python package and Chromium in `.github/workflows/ci.yml`; CI must not silently skip this test.
- [x] **Step 7: Run the focused browser scenarios via `tests/run_all.sh` and run the complete host suite**; confirm both focused scenarios and the complete host suite pass.
- [x] **Step 8: Rebuild and verify the standalone player** with `python3 tools/build_standalone.py && git diff --exit-code -- dist/m55-pocket.html`.
- [x] **Step 9: Record the physical iPhone validation checklist** (Safari, landscape, touch across all 27 keys, audio unlock, reload persistence, background/resume, interruption recovery) as pending until actually run on the owner's device.


**Task 2 verification note (2026-12-19):** RED run #684 reproduced the missing `A.capabilities()` behavior; RED run #689 reproduced the numeric DOMException `.code` error-normalization defect. Final host run #690 passed all four browser regressions: audio-only startup without Web MIDI, clean failure without AudioWorklet, gesture-based resume after suspension, and stable error/cleanup after `addModule()` rejects. The standalone bundle diff check, headless UI smoke and complete host suite passed. Physical iPhone/Safari steps remain pending.


**Final review fix (2026-12-19):** A fresh self-review found that DOMException exposes a numeric `.code` (for example `AbortError`), so the generic `if (e && e.code)` guard could bypass the stable worklet-init error wrapper. Added `test_worklet_module_failure_cleans_up_with_stable_error`; run #689 reproduced the failure. The catch now rethrows only string codes in the `AUDIO_*` namespace. Run #690 passed all four browser regressions and the complete host suite.

### Task 3: iPhone physical validation gate

**Files:**
- Create or update: `docs/IOS_WEBPLAYER_VALIDATION_2026-12-19.md`

**Interfaces:**
- Produces a reproducible device checklist with device/iOS/browser version, test steps, expected behavior, observed result, date and pass/fail/blocked status.
- A desktop Playwright run must never be copied into the physical-device result fields.

- [x] **Step 1: Write the manual validation protocol** for iPhone Safari and a separately labelled optional WebMIDI-capable iOS browser.
- [ ] **Step 2: Verify Safari audio-only mode** without pairing MIDI hardware; exercise all 27 touch keys, patch editing, sequencer and arpeggiator.
- [ ] **Step 3: Verify lifecycle behavior** by backgrounding, locking/unlocking, rotating, reloading and resuming after an audio interruption.
- [ ] **Step 4: If a WebMIDI browser is available, test it as a separate optional route** with actual USB-C and BLE-MIDI hardware; record runtime feature detection and port behavior.
- [x] **Step 5: Report untested or failed cases explicitly**; do not claim iPhone support as physically validated until this protocol has been run.

---

## Follow-on parity slices (separate plans after Task 1 evidence)

The matrix will determine the exact ordering and scope of subsequent plans. At minimum, split these into independently reviewable slices rather than one large rewrite:

1. Stock V16 MIDI CC mapping for effects/master/expression (including CC70–93) and matching firmware/browser parameter semantics.
2. Patch bank and USER-slot parity, schema migration and save/load behavior.
3. FX DSP parity and parameter-range parity.
4. Pattern sequencer, Moog 960 and arpeggiator behavior parity, including clocks, note ownership and stop/panic.
5. FM-1 panel feedback and RemoteFM1 screen/LED SysEx, gated by the correct firmware profile.
6. Remaining oscillator/filter/VCA/CV and modulation parity, backed by shared golden vectors.
7. Firmware installer/recovery parity only where the browser has a verified supported transport and recovery path.

## Execution and release gates

- Every production behavior change follows RED → GREEN → REFACTOR: write a failing test, observe the expected failure, implement the minimum, run focused tests and the full host suite.
- Run the firmware target build whenever native C or shared firmware state is changed.
- Rebuild the standalone bundle after every web source change.
- Keep all pull requests draft until the owner explicitly approves promotion; do not merge or flash hardware.
- Keep licensing/provenance findings visible and unresolved items out of release artifacts until audited.
