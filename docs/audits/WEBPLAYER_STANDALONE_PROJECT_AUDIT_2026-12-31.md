# WebPlayer standalone-project audit — 2026-12-31

**Repository:** `d5vnphr62h-lang/moog55`  
**PR under audit:** #195 — `feature/webplayer-expanded-editor-2026-12-31`  
**Audited PR head:** `8852a1a95b6b30bd8099f3a84633e9143b474547`  
**Current PR base:** `claude/m55-integration-2026-12-31` (PR #196), base head `a4f755978bc6a38c758487d5595768c71eb993de`  
**Decision:** retain PR #195 as Draft. Do not merge, deploy or release. This is an audit and separation proposal, not an implementation approval.

## 1. Executive result

The WebPlayer already has a substantial browser-native implementation: its own JavaScript AudioWorklet engine, patch model, parameter descriptors, transport, MIDI adapter, Cabinet View, Cable View, Patch Matrix, patch editor, factory bank, INIT working patch and browser-local user slots.

The browser runtime does **not** load or execute the firmware C implementation. The WebPlayer's runtime DSP is `web/m55-worklet.js`; its UI/model/transport are browser JavaScript. That is a useful existing separation and must be preserved.

However, PR #195 is **not independently based or independently validated yet**:

1. PR #195's base is the firmware integration branch used by PR #196.
2. PR #196 combines firmware implementation, shared patch data and WebPlayer patch-generation/test code.
3. The common patch generator imports `web/model.js`, so it validates shared patch data through a WebPlayer implementation.
4. `tests/run_all.sh` combines WebPlayer tests with C, engine-c and native/firmware tests.
5. The firmware host workflow runs for changes to WebPlayer worklet/standalone files and invokes the WebPlayer patch generator.
6. The actual Chromium UI test is skipped in the latest green host run because Playwright is not installed.

Therefore the immediate correction is **project and CI separation**, not replacement of the WebPlayer engine. The current WebPlayer implementation should be retained while its shared data contracts and test boundaries are extracted.

## 2. PR #195 and PR #196 state

### PR #195

- State: open, Draft, unmerged; GitHub reports mergeable.
- Head branch: `feature/webplayer-expanded-editor-2026-12-31`.
- Head SHA: `8852a1a95b6b30bd8099f3a84633e9143b474547`.
- Base branch: `claude/m55-integration-2026-12-31`.
- Base SHA in PR metadata: `809a2d51ca7f136cd752dd11cebcdc84f0b4504c`.
- Latest base branch SHA at audit time: `a4f755978bc6a38c758487d5595768c71eb993de`.
- Relative to the latest base branch, the PR head is 17 commits ahead and one commit behind (diverged; GitHub currently reports mergeable).

The 21 files changed by PR #195 are WebPlayer-facing: README and WebPlayer docs, generated standalone bundle, patch library documentation, patch editor/cabinet/matrix implementation, WebPlayer model/UI/transport changes, generator and WebPlayer tests. PR #195 does not itself change firmware C source. Its architectural dependency is inherited through its base branch and the shared tooling/data present there.

### PR #196

- State: open, Draft, unmerged; GitHub reports mergeable.
- Head branch: `claude/m55-integration-2026-12-31`.
- Head SHA: `a4f755978bc6a38c758487d5595768c71eb993de`.
- Base branch: `integration/m55-audit-pr191-2026-12-30`.
- PR metadata reports 108 commits and 57 changed files.

PR #196 is not a firmware-only change set. It contains firmware and native C implementation, firmware workflows, shared patch JSON, and WebPlayer-related patch-generation/test code. That mixed scope explains why PR #195 currently inherits a firmware-heavy branch even though its own new UI work is WebPlayer code.

## 3. CI evidence at the audited PR #195 head

The exact head `8852a1a95b6b30bd8099f3a84633e9143b474547` has two completed successful workflows:

- M55 host validation: run `53006240831`, success.
- M55 FM-1 host validation: run `53006240601`, success.

The M55 host workflow rebuilt the standalone player and ran `tests/run_all.sh`. Its log confirms passing JavaScript engine, patch, Cabinet/Matrix, transport and MIDI-link tests. It also confirms that the optional headless Chromium test was **skipped** with `playwright ontbreekt: overgeslagen`.

The FM-1 host workflow passed firmware/native checks, including the native C engine, factory-bank harness, firmware acceptance harness, USB host routing and release gate. These are valid firmware host results, but they are **not a substitute for WebPlayer browser tests** and do not prove physical FM-1 operation.

## 4. WebPlayer implementation inventory

### Implemented WebPlayer-owned runtime

- `web/m55-worklet.js`: browser AudioWorklet DSP and voice engine; runs in AudioWorklet and Node test contexts.
- `web/model.js`: WebPlayer patch model, parameter descriptors, endpoint maps, validation and engine conversion.
- `web/transport.js`: WebPlayer Pattern Seq, Moog 960 mode and arpeggiator scheduling.
- `web/audio.js` and `web/fm1link.js`: browser audio and MIDI integration.
- `web/ui.js`, `web/lcd.js`, `web/cabinet.js`, `web/cabinet-layout.js`: controls, display, Cabinet View and editor surfaces.
- `dist/m55-pocket.html`: generated standalone browser artifact.

The worklet has a distinct JavaScript implementation. It contains its own oscillator, filter, envelope, voice, mixer/VCA helper, modulation and render logic. It has documented behavioural differences from the C reference. No runtime import of firmware C code is present.

### Cabinet, Cable and Matrix

The Cabinet View, Cable View and Patch Matrix are present. The editor uses typed source/destination maps, rejects unsupported/duplicate/over-capacity connections, bounds cable amounts and routes accepted edits through the WebPlayer model into the AudioWorklet patch.

The Cabinet inventory distinguishes mapped DSP modules from informational-only historical panels. That distinction is correct and should be retained. The test suite checks that displayed editable endpoints are backed by engine mappings and that module quick-edit reuses existing parameter pages.

The editor is **not a complete free-patching audio graph**. Current source/destination maps expose a limited set of modulation/FM/sync endpoints. The mixer, filter, VCA and output audio chain is still fixed in the renderer. `M55MODEL.connections()` also describes several fixed links as `kind: normal` (VCO/NOISE → MIX → VCF → VCA → OUT). This conflicts with the owner-approved fully-free-patching decision recorded in PR #134: no hidden/normalled/default audio routes, and an unconnected audio input must receive no signal.

This remains a WebPlayer feature gap and release blocker. Firmware success does not close it. Do not add hidden routes to make patches sound.

### Modules and parameters

The current WebPlayer implements a useful reconstruction, not the complete historical System 55:

- Three VCO paths with waveform, range, fine tune, pulse width, FM, level and sync-related controls.
- White/pink noise source and level.
- Mixer summing helper and filter/VCA render path.
- Legacy ADSR plus dual EG-A/EG-B contour model and parameter pages.
- LFO waveform/rate and pitch/amplitude modulation.
- FX controls and browser-side effect processing.
- Keyboard, master/output controls, Pattern Seq, independent Moog 960 mode and arpeggiator.

The existing module completeness register in `docs/audits/WEBPLAYER_NEXT_LIVE_COMPLETENESS_GATE_2026-12-31.md` remains applicable. In particular, 904B, 914, 911A, 961, 962, 992/993, 994 and 995, and the complete historical 921A/six-921B bank, must not be presented as working modules without independent WebPlayer DSP and functional evidence. The 952 mono-retrigger/DUO WebPlayer behaviour also requires its own parity/behaviour tests; firmware implementation alone does not establish it.

### Sequencer and sound bank

- The six approved song-linked 16-step patterns are retained. `tests/patches.test.js` checks all 16 note, gate and accent values for each of the six patterns.
- Pattern Seq and Moog 960 are separate instrument-level modes in the WebPlayer.
- The 32 factory patches, RAM-only INIT and eight browser-local user slots are represented in the current bank model.
- Browser storage keys for the existing user slots are preserved; schema migration and index mapping are present in code and have index-level tests.
- The two WebPlayer sound variants associated with RAINGLASS GUITAR and SOLAR BRASS must not be described as mere display aliases if their parameter payloads differ from the corresponding firmware records. Preserve the WebPlayer sound variants and record the actual compatibility/variant relationship explicitly.

### Browser storage and browser I/O evidence

The code implements localStorage-backed user slots, corrupt-slot refusal, overwrite confirmation, selected-preset storage and migration of legacy preset indices. Current tests verify bank counts and index migration, but the latest CI did not run a real browser UI test. Actual user-slot save/reload behaviour therefore needs a browser-level test.

The AudioWorklet has offline render tests. MIDI-link tests exercise protocol logic and 27-key mapping. These do not prove browser microphone/file ingress, real AudioContext output routing, device selection, autoplay/user-gesture handling or mobile browser behaviour. Add dedicated browser tests with deterministic media-device mocks, followed by manual device/browser acceptance. Do not infer iOS Web MIDI support.

## 5. Confirmed dependency and separation findings

| Area | Current coupling | Required correction |
|---|---|---|
| PR branch graph | PR #195 is based on PR #196's firmware integration branch | Reconstruct a clean WebPlayer branch from a non-firmware base plus shared contracts/data |
| Patch source | `patches/*.json` are on the mixed firmware integration branch | Move/own them as shared data, not as firmware-owned implementation |
| Generator | `tools/build_patches.js` imports `../web/model.js` and calls `M.validate()` / `M.connections()` | Shared schema validation must not import WebPlayer code; keep a WebPlayer-specific compiler/generator separately |
| Test runner | `tests/run_all.sh` combines WebPlayer tests with `dsp-c`, `engine-c`, native parity and firmware-related tests | Split WebPlayer and firmware test targets; retain optional cross-runtime compatibility tests |
| Firmware workflow | `.github/workflows/m55-fm1-host.yml` runs when WebPlayer worklet/dist files change and invokes `tools/build_patches.js` | Trigger firmware CI only for firmware/native/shared-contract changes; move shared-data validation into its own job |
| Browser CI | Chromium UI test is optional and skipped when Playwright is absent | Add a dedicated WebPlayer browser workflow that installs its browser test dependencies |
| Patch documentation | Generator emits both `web/patches.js` and `docs/PATCH_LIBRARY.md`, but `tests/run_all.sh` checks drift only for `web/patches.js` | Check both generated outputs; current committed `docs/PATCH_LIBRARY.md` has 31 patch headings although there are 32 factory records plus INIT (33 entries) |
| Release evidence | Firmware host pass is reported alongside WebPlayer pass | Publish separate WebPlayer and firmware evidence; shared contract checks are supplemental only |

The current PR #195 runtime does not directly depend on firmware code. The material dependency is in branch ancestry, shared tooling/data ownership and CI composition. This distinction matters: preserve the browser engine; remove the project coupling.

## 6. Proposed repository structure and compatibility contract

Use separate project boundaries with a small shared contract/data layer. A staged migration is safer than moving every existing path in one change.

```text
shared/
  contracts/
    patch.schema.json
    module-ids.json
    ports.json
    parameters.json
    sequencer-pattern.schema.json
    preset-aliases.json
  patches/
    factory/*.json
    fixtures/

webplayer/
  src/                 # browser UI, AudioWorklet, model, transport, MIDI
  tests/               # WebPlayer-only unit and browser tests
  tools/               # WebPlayer bundle and standalone build
  docs/
  dist/

firmware/
  src/                 # FM-1 app and native DSP
  tests/               # firmware/native host and target tests
  tools/
  docs/
```

Initially, existing root paths can remain as compatibility paths while ownership, CI and import boundaries are established. Then move code in small PRs with compatibility wrappers if required. Do not move or rewrite the WebPlayer DSP as part of this separation.

The shared contract should define:

1. **Patch schema:** version, stable patch ID, factory index, provenance, module state, typed cables, parameter values, sequencer data and extension rules.
2. **Module IDs and ports:** stable IDs, direction, signal domain, fan-in/fan-out rules and supported port identifiers. A UI label is not a port ID.
3. **Parameter registry:** stable parameter IDs, type, units, min/max/default, enum values, precision and migration rules. Each runtime implements its own descriptors and validation.
4. **Sequencer schema:** Pattern Seq length/step/note/gate/accent/rate/tempo fields; separate Moog 960 row/stage/chain/clock data. Keep the six approved fixtures in shared data.
5. **Preset identity and aliases:** stable canonical ID distinct from display name, firmware label, WebPlayer label and variant/provenance metadata. Do not equate name equality with payload equality.
6. **Import/export:** versioned JSON envelope, validation errors, unknown-field policy, deterministic serialization and forward/backward migration rules.

The shared layer contains data and declarative contracts only. It must not import `web/model.js`, `web/m55-worklet.js`, `engine-c` or firmware app code. WebPlayer and firmware each implement independent validators, converters and tests against the same fixtures.

## 7. Implementation and validation plan

### Phase A — establish independent source boundaries

- Create a shared-contract branch from a neutral repository baseline.
- Extract the 33 patch JSON records (32 factory + RAM-only INIT) and define schema/module/parameter/sequencer/alias contracts.
- Preserve the two WebPlayer-specific sound variants as explicit variants rather than silently normalizing their parameter payloads.
- Keep firmware source out of the shared branch.

### Phase B — reconstruct WebPlayer independently

- Create a clean WebPlayer branch based on the shared-contract branch, not PR #196.
- Bring across only WebPlayer implementation, UI, PWA, patch editor, local storage, sound bank and WebPlayer tests.
- Keep the existing JavaScript AudioWorklet engine and all existing working browser features.
- Replace the shared generator's WebPlayer-model dependency with independent shared-schema validation plus a WebPlayer-only patch compiler.
- Rebuild `dist/m55-pocket.html` from WebPlayer sources.

### Phase C — split tests and workflows

Required WebPlayer targets:

- AudioWorklet/DSP unit and deterministic render tests.
- Module, parameter and control transaction tests.
- Cable compatibility, graph mutation and Patch Matrix tests.
- Pattern Seq, 960 and arpeggiator tests.
- Patch bank, aliases, import/export, localStorage migration and user-slot save/reload tests.
- Chromium UI/layout tests at desktop and mobile viewport sizes.
- Browser audio input/output tests using deterministic mocks, plus documented manual device tests.
- Standalone bundle freshness and regression tests.

Firmware targets remain separate: native C engine, firmware app, storage, hardware package and target-specific tests. A shared-contract workflow validates JSON/schema/fixtures. Optional cross-runtime tests compare agreed fixtures, but failure of one runtime must not block the other runtime's independent development or hide its features.

### Phase D — complete WebPlayer product gaps

- Implement the approved explicit audio graph in the WebPlayer engine, or keep the next-live release blocked. Do not preserve hidden normalled audio paths.
- Add explicit MIX/VCF/VCA/FX/OUT audio ports and graph compilation with deterministic fan-in, gain, clipping and cycle rules.
- Migrate all 32 factory patches explicitly and add render-regression fixtures.
- Confirm all visible controls and modules map to actual WebPlayer DSP/transport behaviour.
- Keep unproven historical modules informational/deferred, not active.
- Validate browser storage and real browser audio separately from firmware.

## 8. Proposed GitHub branch and PR structure

Do not simply retarget the existing PR #195 to `main`: its first commit descends from PR #196's branch, and the 33 patch records it consumes are inherited from that mixed branch. A clean reconstruction is required.

Recommended sequence:

1. `shared/m55-contracts-v1-2026-12-31` — neutral base; only schema, IDs, declarative contracts, shared patch JSON and fixtures.
2. `webplayer/standalone-2026-12-31` — based on the shared-contract branch; only WebPlayer runtime, UI, browser storage, editor, WebPlayer build and tests.
3. `firmware/standalone-2026-12-31` — based on the same shared-contract branch; only FM-1 firmware/native implementation and firmware tests.

Open separate Draft PRs for the shared contracts, WebPlayer and firmware. PR #195 remains Draft as the audit/source reference until the clean WebPlayer PR reproduces its intended functionality and passes the independent WebPlayer gate. PR #196 must not be used as the WebPlayer base. No merge to `main` is implied.

## 9. Release disposition

**Preserve now:** WebPlayer AudioWorklet/DSP, Cabinet/Cable/Matrix, parameter pages, six approved sequencer patterns, current approved sound-bank expansions, 32 factory patches, RAM-only INIT, eight browser user slots, MIDI/browser functionality and existing UI.

**Not yet proven:** actual browser UI interactions in CI, browser localStorage save/reload, browser audio input/output on target browsers, physical mobile/browser behaviour, and WebPlayer parity for firmware-only 952/DUO additions.

**Not implemented as a complete feature:** fully free audio patching and several historical System 55 modules listed in the completeness register.

**Release rule:** WebPlayer can be independently developed and assessed only after its branch, generator, test target and CI no longer require firmware implementation. A next-live release additionally requires the WebPlayer-specific browser and DSP gates, including the approved free-audio-graph requirement. Firmware failures must neither remove nor conceal WebPlayer functionality.

---
This audit does not authorize merge, deployment, release, firmware modification or firmware flash.
