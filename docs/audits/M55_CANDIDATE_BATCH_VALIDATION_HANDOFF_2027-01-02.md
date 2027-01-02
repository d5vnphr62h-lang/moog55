# M55 candidate batch validation handoff — 2027-01-02

**Workstream:** CR-M55-PATCH  
**Control Room decision checked:** CR-DEC-M55-PATCH-001, issue #245 comment 8301761068.  
**Control Room action plan:** `audit/control-room-action-plan-2027-01-02`, HEAD `41401d43882e0364cca23f3c2405b074bf38c73b`.  
**Purpose:** construct a non-merge validation tree containing the exact candidate JSON blobs from PRs #228 and #232 on top of the accepted PR #237 validator candidate.

## Source identities

| Source | Branch | Full HEAD | Base | Base SHA |
|---|---|---|---|---|
| PR #237 validator | `feat/m55-patch-framework-semantics-2027-01-02` | `74abe4b73c58dd622b6430955b4c67f13d79c2ba` | `feat/m55-patch-framework-tier-p-2027-01-02` | `a70bbce13783e426b12ab8bcef665de91ff50eda` |
| PR #228 batch | `patches/blondie-atomic-2027-01-02` | `2ad3a6afd9e5a4f0212e7455f7df47d254b2b5c3` | `feat/m55-song-patches-2027-01-02` | `a73b1a3f48596920f922670325012d5b27206e57` |
| PR #232 updates | `feat/m55-song-arrangement-expansion-2027-01-02` | `c2fbfe697a69a4905efcc8c2d59f1ff380c4605c` | `feat/m55-patch-framework-tier-p-2027-01-02` | `a70bbce13783e426b12ab8bcef665de91ff50eda` |

Comparing each source head to PR #237 HEAD shows divergent histories. PR #228's merge base is `a73b1a3f48596920f922670325012d5b27206e57`; PR #232's merge base is `5eca5c51bb99df539d42321832b237c0b7c24a3e`. No source branch was merged or rebased.

## Candidate-tree reconciliation

PR #237's exact HEAD contains 33 candidate JSON files.

- PR #228 contains 10 candidate files. `46-boney-m-rasputin-bass.json` is already present in PR #237 with the identical blob `3072fefa1534290f1b68127c39a256eac4c3b682`. The other nine files (37–45) are additional unique candidate IDs.
- PR #232 contains the same 33-file candidate set as PR #237, but updates two existing candidate records: `sweet-dreams-bs.json` and `whip-it-lib.json`. These are changed candidate versions, not two new stable IDs.
- Therefore the combined validation tree contains **42 unique candidate records**: 33 baseline + 9 additional unique IDs from #228, with the two #232 candidate updates substituted in place. No candidate JSON was edited or reconstructed; exact source blobs were reused.

### Exact imported blobs

PR #228 additions:
- `37-atomic-main-pulse.json` — `e113598dca70a15dd5835ad95083cdd3ee4c35ca`
- `38-atomic-pulse-bass.json` — `d9cfeabe30aafa2dac54ea4ae3a4ee07a5acd3ef`
- `39-enjoy-the-silence.json` — `7c8c84d4dedb04141c449ccc4f82d1a581104ff3`
- `40-no-woman-no-cry-organ.json` — `d6be728c089d6bea7a5f4183c580925efa9203a8`
- `41-redemption-pluck.json` — `29d3a8840093baa5d77790bb84508a25a5ab283e`
- `42-prince-1999-synth.json` — `a7a8e0b4ffdf7dae5b66acd93a6a6002e21d801c`
- `43-prince-kiss-stabs.json` — `bec82b6734be3e81f4378892e976fdcc362b543c`
- `44-when-doves-cry.json` — `cc70093225ebf20b4b55c8bd0d7d6a1c55b59051`
- `45-cant-get-enough.json` — `3c76df17793e24d7c48e9f2325bc2a278a4193ad`

PR #232 replacements:
- `sweet-dreams-bs.json` — `6338f6031e28c404d05ce60d2462e09027d88256`
- `whip-it-lib.json` — `00e6928d877ebd7c22cde20f50c06a92f6e9f294`

The shared Boney M. blob already present in #237 is not duplicated.

## Validation branch

- Branch: `validation/m55-candidates-228-232-2027-01-02`
- Candidate-tree commit: `dcbf051257254dc222022af39da5d4ee5f4d9a28`
- Parent: PR #237 exact HEAD `74abe4b73c58dd622b6430955b4c67f13d79c2ba`
- Candidate directory count verified from GitHub tree: **42 JSON files**.
- The branch contains the exact imported blobs listed above. PR #228, #232 and #237 source branches remain unchanged.

The branch-specific push workflow was extended only on this validation branch to include this branch name, so the existing validator commands can run against the combined tree. The PR #237 source workflow and source branch were not modified.

## First exact-head batch run — FAIL

- Workflow run: [53266877483](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53266877483)
- Tested branch commit: `7206938c2e4459e1ba7831e1437fe7cdf9ebd683`
- Command: `node tools/m55-patch.js validate --all-sources`
- Summary: 42 candidate records + 13 factory records; 53 valid, 2 invalid, 12 warnings, 2 info.
- Exact errors:
  - `redemption-pluck` / `REDEMPTION PLUCK`: exceeds the 15-character LCD name limit.
  - `prince-kiss-stabs` / `PRINCE KISS STABS`: exceeds the 15-character LCD name limit.
- The validator step returned exit code 1. Later workflow steps were skipped in this first run because the job uses fail-fast step sequencing.
- No patch file was modified to clear either error. Both failures are retained for owner/Control Room disposition.
- A workflow-only follow-up now sets the three independent regression/preflight steps to `if: always()`, so they can be measured even while candidate validation correctly remains failing. This does not change validation rules or patch content; the next run will be recorded against its own exact HEAD.

## Tests and evidence

- PR #237 source HEAD `74abe4b73c58dd622b6430955b4c67f13d79c2ba`: PASS, workflow run `53259234600`, limited to 33 candidates + 13 factory records.
- Candidate validation branch commit `dcbf051257254dc222022af39da5d4ee5f4d9a28`: workflow lookup immediately after branch creation returned no run. Status: **NOT-OBSERVED** at this point.
- Local execution of `node tools/m55-patch.js validate --all-sources`: **NOT-RUN** in this environment.
- Firmware patch-load parity, DSP/audio parity and physical audition: **NOT-RUN / NOT-OBSERVED**.
- Factory bank: unchanged; no promotion or slot allocation.

## Risks and next action

1. Obtain exact-head Actions evidence for the validation branch and record checkout SHA and every job result.
2. Review validator diagnostics and stable-ID accounting for all 42 candidates; do not treat Tier P PASS as musical fidelity, firmware compatibility or physical acceptance.
3. Keep the two #232 patch updates attributable to their exact blobs and preserve their manual-review limitations.
4. Continue separately with ERROR/WARN/INFO schema design, C/JS patch-load parity and release-gate integration only within Control Room-approved scope.

No PR was merged. No factory-bank, firmware, release, licence or protected checklist change was made.


## Follow-up exact-head workflow — FAIL with independent checks completed

- Workflow run: [53266946888](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53266946888)
- Tested branch/HEAD: `validation/m55-candidates-228-232-2027-01-02` / `65e19a33cfc41f3b25e92f1bf701722bac039e47`.
- Overall conclusion: **FAIL**. This run is tied to the exact HEAD above, not to subsequent test-only commits.
- Semantic validator: **FAIL** — unchanged result of 42 candidates + 13 factory records, 53 valid, 2 invalid, 12 warnings, 2 INFO. The only invalid records remain `redemption-pluck` and `prince-kiss-stabs`, each exceeding the 15-character LCD name limit.
- Patch framework regression: **FAIL**, with one stale assertion exposed by the #232 `whip-it-lib` update. The test still required Patterns 2–16 to be silent placeholders, but the exact imported candidate now intentionally contains a source-derived 12-slot 6/4 interlude adaptation in Pattern 2; Patterns 3–16 remain placeholders. This is a test/corpus expectation mismatch, not a validator result or proof that the candidate arrangement is musically complete.
- WebPlayer sequencer transport: **PASS**, 9 tests.
- Native M55 patch preflight: **PASS** on host. The log reports DSP regression, 911 contour tests, EXT1/EXT2 external-CV renderer route tests and canonical engine-c host regression passing. It explicitly does not establish device access or flash acceptance.
- Run checkout confirmed by Actions log: `65e19a33cfc41f3b25e92f1bf701722bac039e47`.

### Test-only reconciliation after run 53266946888

On this validation branch only, the patch-framework test was updated to:
1. assert the exact 12-slot Pattern 2 interlude data supplied by the #232 `whip-it-lib` blob, while retaining the silent-placeholder assertion for Patterns 3–16;
2. expect the reconciled 42-record inventory; and
3. assert the known CLI result explicitly: 40 valid, 2 invalid, with the two LCD-name blockers named above.

No candidate JSON, source PR branch, factory patch, persistent bank or slot allocation was changed. The two LCD-name errors remain unresolved and intentionally cause validator/overall workflow failure. These test updates must be checked by a new exact-head run before any test PASS is claimed.

- Test-only commit 1: `339cc986bf6d34f6c3c707fa13cc4e8c31a1c6f4`.
- Test-only commit 2 / current HEAD before this report update: `4c438d47ca4c064dfb5759198187acd70ef50dd6`.
- Current report-update commit: to be recorded after this file update.

Firmware patch-load parity, DSP/audio parity for candidate patches, source-fidelity review and physical FM-1 audition remain **NOT-RUN / NOT-OBSERVED**. Candidate validation remains separate from factory promotion.


## Latest exact-head rerun after regression-test reconciliation

- Workflow run: [53310785219](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53310785219)
- Exact tested branch HEAD: `0ba6f274edca5d07b2339f9d3148280d445f3391`.
- Overall workflow: **FAIL**, because the semantic validator correctly continues to reject the two overlength LCD names.
- Validator summary unchanged: 42 candidate records + 13 factory records; 53 valid, 2 invalid, 12 warnings, 2 INFO. The only invalid IDs remain `redemption-pluck` and `prince-kiss-stabs`.
- Patch framework regression: **PASS** after adding an exact assertion for the #232 `sweet-dreams-bs` Pattern 2 variation. The earlier run exposed this second stale placeholder assertion after the Whip It assertion was corrected. Both #232 updates now have explicit Pattern 2 coverage; later placeholder patterns remain asserted.
- WebPlayer sequencer transport: **PASS**, 9 tests.
- Native M55 patch preflight: host regression completed successfully in the job log: DSP regression PASS, 911 contour tests PASS, EXT1/EXT2 renderer route tests PASS, canonical engine-c host regression PASS. No device access or flash writes.
- These results are specific to exact tested HEAD `0ba6f274edca5d07b2339f9d3148280d445f3391`. No candidate JSON or factory data changed.

## Control Room history instruction applied

Control Room history comment 8308496776 was reread. Previously completed source/ancestry audits were reused rather than repeated. The separate native validator/SPSC proposal branch `proposal/m55-validator-spsc-2027-01-02` at `ff41d25837ce03ae47335dafab8f15e930280796` remains source-reviewed; no second source audit was performed. Its policy-design gaps and missing functional tests are deferred unless the owner authorizes Matrix Phase 2. H3/compile, offline GCC 14.2.0, G1–G3 and T1 remain NOT-RUN / NOT-VERIFIED.

The candidate-batch track remains **BLOCKED** pending owner disposition of the two LCD display names. No name or patch-data change is proposed by this update. Firmware parity, candidate DSP/audio parity, source-fidelity review and physical FM-1 audition remain NOT-RUN / NOT-OBSERVED.
