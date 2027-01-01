# WebPlayer reconciliation log — 2027-01-01

## Scope and guardrails

- Repository: `d5vnphr62h-lang/moog55`.
- Workstream: standalone browser WebPlayer only.
- PR: [#206 — WebPlayer: restore Cabinet and Matrix styling](https://github.com/d5vnphr62h-lang/moog55/pull/206).
- Working branch: `webplayer/reconcile-cabinet-2027-01-01`.
- Firmware branches and firmware-only PRs are outside this workstream.
- No merge, deployment, release, firmware flash, licence change, or branch deletion is authorized or performed.

## Decisions and rationale

1. **Keep the WebPlayer work isolated from firmware.** PR #199 is the standalone WebPlayer development line; PR #195 is a separate line stacked on firmware integration. The standalone WebPlayer must remain browser-native and independently testable.
2. **Use PR #199 as the base for the repair branch.** Its newer standalone architecture and runtime improvements are retained. The repair is not a wholesale replacement with PR #195.
3. **Restore only the missing Cabinet/Matrix stylesheet block from PR #195.** Inspection showed that the Cabinet/Matrix UI and tests remained in the standalone line, but the corresponding CSS selectors had been dropped. Restoring the styling preserves the newer HUD and other standalone styles while repairing the visual layer.
4. **Do not represent AudioGraph as production-complete.** The current graph module has validation/compilation tests, but the production renderer still needs separate end-to-end proof that the graph drives audio. This remains a distinct implementation task.
5. **Keep the repair reviewable in a Draft PR.** PR #206 remains Draft; no merge or publication is part of this action.

## Actions completed

- Compared the exact heads of PRs #195, #199 and #200.
- Created this branch from PR #199 head `d8f86bfb508d9a500125372cc23da9429864f3f0`.
- Restored the Cabinet/Matrix CSS block into `web/style.css`, without replacing the standalone HUD.
- Committed the CSS restoration:
  - Commit: `161cef9ee0e6397c93d223e221f1d8aa3bf299af`
  - File: `web/style.css`
  - Diff: 80 additions, 0 deletions.
- Opened Draft PR #206 against `shared/m55-contracts-v1-2026-12-31`.

## Validation evidence

GitHub Actions run [53192397559](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53192397559), job 164720534120, checked out exactly commit `161cef9ee0e6397c93d223e221f1d8aa3bf299af`.

The workflow **failed**, so no standalone artifact identity was recorded and no artifact was uploaded.

Successful checks before the failure included:
- Shared patch generation: 33 records validated.
- DSP tests: 25 passed (including D5/D6 checks).
- Patch model/bank tests: 33 records validated; generated documentation order, legacy preset-index migration and six song-linked factory patterns passed.
- AudioGraph unit tests: 8/8 passed. These tests prove graph validation/compilation only, not production DSP integration.
- Cabinet/Cable/Matrix tests: 9 passed.
- Transport tests: 10 passed.

The first failing assertion was in `tests/fm1link.test.js:172`:
`the connection HUD remains legible without hover`.

The assertion requires `web/style.css` to contain explicit selectors for both `#midi-status` and `#audio-status`, as well as an `opacity: 1` declaration. The current stylesheet has the shared `.hud-status` styling and an opacity declaration for HUD buttons, but no explicit ID rule for the two status labels. This is the current evidence-backed failure to address next. It is not evidence that the restored Cabinet/Matrix block failed.

## Additional action after the first CI run

- Added explicit `#audio-status, #midi-status { opacity:1; }` styling. This addresses the exact missing selector contract identified by the failing test; the test was not weakened or removed.
- Commit: `28d4f758fc737b2a58670d6f4ba9bcf4fb4a0e15`.
- A new standalone workflow run is expected from this push; its result must be checked before claiming validation success.

## Open work

1. Check the standalone workflow triggered by commit `28d4f758fc737b2a58670d6f4ba9bcf4fb4a0e15`. Do not claim success until all required steps complete.
2. Review the complete workflow output after rerun; confirm browser tests and standalone artifact identity/upload only if the workflow actually completes successfully.
3. Continue the factory bank and storage migration audit, recording any compatibility gaps before changing behaviour.
4. Treat full AudioGraph-to-DSP integration and migration of all factory patches as a separate, substantial task with explicit silence, routing, bypass, fan-in, gain, cycle and bounded-render tests.
5. Keep all future decisions, changed files, commit SHAs, test evidence, failures and unresolved questions appended to this log.

## Change log

| Date | Change | Evidence |
|---|---|---|
| 2027-01-01 | Restored Cabinet/Matrix CSS on the PR #199 standalone base | Commit `161cef9ee0e6397c93d223e221f1d8aa3bf299af`; PR #206 |
| 2027-01-01 | Ran standalone WebPlayer validation; workflow failed at the connection HUD visibility assertion | Actions run `53192397559`, job `164720534120`, `tests/fm1link.test.js:172` |


## Follow-up validation and exact correction

- Workflow run [53192846138](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53192846138), job 164721977381, checked out commit `28d4f758fc737b2a58670d6f4ba9bcf4fb4a0e15`.
- The run confirmed the prior Cabinet/Matrix regression is repaired: all 9 Cabinet/Cable/Matrix tests passed. DSP, patch bank, AudioGraph unit, transport and the preceding MIDI tests also passed.
- The run then failed at `tests/fm1link.test.js:172`, specifically because the CSS assertion searches for the literal substring `opacity: 1`. The prior repair used compact `opacity:1`; semantically equivalent CSS, but it did not satisfy the repository's textual contract.
- Corrected the declaration formatting to `opacity: 1;` without changing the intended styling or weakening the test.
- Correction commit: `9ab970c196d8b66ee84e1ecd086f7f2a910325d1`.
- Next: rerun the full standalone workflow and verify the browser tests and artifact steps.


## Factory bank and browser-storage audit (read-only)

### Bank and generated documentation

- `tools/build_patches.js` is the authoritative WebPlayer generator in this branch. It reads 32 JSON records from `shared/patches/factory/`, adds `shared/patches/working/13-init.json` as RAM-only INIT, applies display aliases from `shared/contracts/preset-aliases.json`, validates through `web/model.js`, and writes `web/patches.js` plus `docs/PATCH_LIBRARY.md`.
- `tests/patches.test.js` checks 32 factory records + INIT, 8 user slots, bank order, six song-linked patterns, generated-library heading count/order, and legacy preset-index mapping. The latest CI run showed these tests passing.
- The currently committed `docs/PATCH_LIBRARY.md` does not match the current generator's output format: the generator emits an English title/labels and uses `shared/patches/` in its header, while the checked-in document begins with the older Dutch title and older wording. The generator test passes because CI regenerates the document before running tests; it does not verify that generated files are clean in the committed tree. This is a reproducibility/documentation-drift gap, not evidence that the underlying 33 patch records failed validation.
- Decision: do not hand-edit this generated document. Regenerate it with the checked-in generator in a controlled run, review the full diff, then add a clean-tree check so CI detects future drift. This needs a separate, inspectable change because it will rewrite a substantial generated document.

### User-slot storage compatibility

- Current `web/ui.js` stores the eight user slots under `m55.user.slot.0` through `m55.user.slot.7`; writes are read-back verified and failures are surfaced to the UI/event log.
- The earlier standalone PR #199 development branch already used these slot keys. The older shared-contracts branch instead stored individual edited patches under `m55.user.<patch-id>`. Those are different persistence models, not a simple key rename: the old records are patch-ID keyed, while the current UI is slot-indexed.
- Current bank tests prove legacy preset-index migration through `Mo.PRESET_BANK.migrateIndex()`; they do not prove migration of old `m55.user.<patch-id>` patch payloads into the eight slot records.
- Decision: do not silently map old patch-ID records into slots or overwrite any slot. First define a deterministic import policy (including collision handling, validation, and preservation of original keys), then add fixture-based migration tests. Until then, report this as an unverified compatibility gap, not as a confirmed data-loss bug.

### Current next actions

1. Verify the next Actions run against the CSS correction commit `9ab970c196d8b66ee84e1ecd086f7f2a910325d1`; the previous run's exact text-contract mismatch was whitespace-only (`opacity:1` vs the test's required `opacity: 1`).
2. If the run is green, verify both browser smoke targets and the artifact identity/upload steps; no deployment or publication is authorized.
3. Handle generated-doc regeneration and the storage migration policy as separate changes with explicit tests and review notes.
4. Do not start production AudioGraph implementation until these smaller reconciliation issues are closed and a separate graph-runtime plan is agreed in code/tests.


## Third CI run and event-console correction

- Workflow run [53193090311](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53193090311), job 164722748239, checked out PR #206 merge ref 8b6d0f0e437699469d91e3be8dcedb1300148b8b, which includes head commit e663eacb390a369a3c0e35500f7a9b15e32b296a.
- Browser dependency installation succeeded. DSP (25 tests), patch bank/model (23 tests), AudioGraph validator (8/8), Cabinet/Cable/Matrix (9 tests), transport (10 tests), and the earlier MIDI link assertions passed.
- The run failed at tests/fm1link.test.js:189: css.includes('.event-console.collapsed'). Inspection confirmed that the current stylesheet contained only the base .event-console rule; the collapsed-state, header, filter, event rows, and responsive/safe-area rules were missing from the standalone branch.
- Restored the event-console presentation rules from the expanded WebPlayer implementation, retaining the standalone compact width and positioning the console above the keyboard with top: max(64px, ...) and bottom: auto. The test was not changed.
- Correction commit: 189bff42ab116f998150725b56c180a91cb7c90c (web/style.css).
- Next: verify the new workflow against this exact commit. No artifact was recorded or uploaded by run 53193090311 because the validation step failed before the artifact steps.


## Fourth CI run and safe-area assertion correction

- Workflow runs [53193717617](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53193717617) and [53193726638](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53193726638) both completed with failure after Chromium installation succeeded.
- Both runs passed patch generation (33 records), DSP (25 tests), patch model/bank (23 tests), AudioGraph validator (8/8), Cabinet/Cable/Matrix (9 tests), transport (10 tests), and the preceding MIDI assertions.
- Both failed at tests/fm1link.test.js:190: event console is kept above the keyboard and respects the iOS safe area.
- Root cause: the stylesheet used compact tokens top:max(...) and bottom:auto; the test's explicit CSS contract checks for top: max(64px and bottom: auto. The values were semantically equivalent CSS, but the required literal strings were not present.
- Corrected the event-console declaration to explicit readable spacing: top: max(64px, calc(env(safe-area-inset-top, 0px) + 60px)); bottom: auto;. No test was weakened or changed.
- Correction commit: 3c220b2ff89fff00536296f8e674e61eef91e171 (web/style.css).
- Next: check the new push and PR Actions runs against this exact commit. Browser tests and standalone artifact steps remain unverified until the workflow reaches and completes them.


## Fifth and sixth CI runs — successful validation and test artifact

- PR validation run [53196141373](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53196141373) completed successfully for the PR merge ref, with PR head commit `3c220b2ff89fff00536296f8e674e61eef91e171`.
- Branch validation run [53196151027](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53196151027) completed successfully against exact branch head `d62f33d66213b626835cb6ee6d58c0a5ef4cc9ee`.
- Both runs passed patch generation (33 records), DSP (25 tests), patch model/bank (23 tests), AudioGraph validator/compiler (8/8), Cabinet/Cable/Matrix (9 tests), transport (10 tests), MIDI link (21 tests), MIDI autoselect (10 tests), standalone build, and Chromium browser smoke tests.
- Browser smoke results for the working tree and the exact standalone HTML both reported `audio_state: running` and `console_errors: []`.
- Keyboard coverage: 27 keys (16 white, 11 black). User-slot save/reload checks covered all eight slots.
- Run 152 uploaded artifact [m55-webplayer-d62f33d66213b626835cb6ee6d58c0a5ef4cc9ee](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53196151027/artifacts/18424740278), artifact ID `18424740278`, expiring 2027-01-15.
- The artifact ZIP SHA-256 is `2aa2b1d5a6d0cc81239a326dff7b62f17a01c21ffa2d195b6abb34254f304183`.
- The extracted standalone player `dist/m55-pocket.html` SHA-256, independently checked against `dist/SHA256SUMS` and `dist/BUILD-METADATA.txt`, is `611a1f01980fbbfbe7b984806cd8b1c0d6686b882251222f49765fe99f0757e6`.
- The ZIP digest and HTML digest are different objects and must not be interchanged.
- A copy of the exact standalone HTML was extracted from the run-152 artifact for user testing. This is a test build, not a deployed/public Pages URL.
- The successful checks establish browser smoke and unit-test status only. They do not establish that the AudioGraph validator/compiler is connected to production DSP or that arbitrary patch-cable routing is audible.

## Current risk register and next work

| ID | Finding | Evidence/status | Required next action |
|---|---|---|---|
| WP-AUD-01 | Legacy patch-ID storage records are not proven to migrate into the current eight slot model | Read-only audit; no confirmed data loss | Define a no-overwrite migration policy; preserve source keys; validate payloads; handle collisions and more than eight records; add fixtures before implementation |
| WP-AUD-02 | Checked-in generated patch-library documentation can drift from generator output | Generator/test inspection; CI regenerates before checking and therefore masks committed-tree drift | Regenerate using the checked-in generator, review the complete generated diff, then add a clean-tree reproducibility check |
| WP-AUD-03 | AudioGraph is not yet production DSP routing | Current module validates/compiles edges; production worklet and audio chain remain fixed | Separate design/implementation track with silence, explicit-route, bypass, edge-removal, fan-in, gain, cycle, bounded-render, and all-factory-patch acceptance tests |
| WP-AUD-04 | Passing browser smoke does not prove full interactive/device compatibility | CI Chromium evidence only | User test on target mobile browsers and actual MIDI/audio devices; record device/browser and observed results |
| WP-AUD-05 | PR #206 remains Draft and has no merge/deployment approval | PR metadata checked after successful CI | Keep Draft pending independent review; do not merge or publish without explicit authorization |

### Evidence-based next sequence

1. Keep PR #206 narrowly scoped to restoring Cabinet/Matrix/event-console styling and its test evidence.
2. Start a separate branch/PR for generated-document reproducibility; regenerate rather than hand-edit the generated document.
3. In a separate change, specify and test legacy user-patch import semantics before implementing migration.
4. Keep production AudioGraph work separate; do not mark it complete based on validator tests.
5. Ask for independent review of PR #206 and preserve all future findings, decisions, test run IDs, commit SHAs and unresolved risks in this audit log.


## Audit refinement — storage safeguards and generated-file test ordering

### Storage behaviour observed in the current standalone branch

- User-slot keys are exactly `m55.user.slot.0` through `m55.user.slot.7`.
- `userSlotState()` distinguishes empty, valid and corrupt records. A corrupt record is not loaded as a patch; the UI falls back to the INIT data and shows `USER SLOT CORRUPT`.
- Saving to a corrupt slot is refused. Replacing a valid slot requires a second save confirmation. A successful write is read back and compared; failed writes are reported instead of being treated as success.
- When saving a factory patch, the UI searches for the first empty slot and refuses when all eight slots are occupied. It does not silently choose an occupied slot.
- These safeguards reduce overwrite risk in the current eight-slot model. They do not constitute a migration from the older patch-ID key namespace. No migration routine for `m55.user.<patch-id>` records was found in the inspected `web/ui.js` or `web/model.js` path.
- Therefore the correct status remains: legacy patch-ID migration is unimplemented/unverified; no data-loss incident has been demonstrated. Any future importer must be additive, validated, deterministic, preserve original keys, and never overwrite a current slot without explicit user confirmation.

### Why the generated-document test currently misses repository drift

- `webplayer-test.sh` runs `node tools/build_patches.js` before `node tests/patches.test.js`.
- The generator writes both `web/patches.js` and `docs/PATCH_LIBRARY.md` before the test reads the document.
- The current test asserts that the regenerated document contains 33 headings in index order; it does not compare the checked-in generated files with generator output before generation.
- Consequently a stale committed `docs/PATCH_LIBRARY.md` can be overwritten in the CI workspace before the test inspects it. A passing test is not evidence that the checked-in generated document was current.
- Proposed correction: in a separate PR, regenerate and commit the outputs, then add a CI step that runs the generator and checks `git diff --exit-code -- web/patches.js docs/PATCH_LIBRARY.md`. This check must run after generation and must fail if generated outputs differ from the committed tree.
