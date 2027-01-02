# Claude firmware audit reply — 1.05 candidate
Date: 2027-01-02
Reported by: Claude Code
Report timestamp supplied by owner: 06:50 local
Scope: Moog 55 FM-1 firmware only
Candidate reviewed by Claude: `831e8412` (short SHA as supplied; full SHA not supplied)
Evidence status: Claude-reported source/ancestry findings. Claude explicitly reports that no tests were run. These findings are recorded as attributed evidence, not independently revalidated ChatGPT conclusions.

## Executive disposition
Use the #196 integration line / candidate `831e8412` as the firmware 1.05 working baseline, subject to exact full-SHA and CI verification. Treat PR #229 as the factory-bank/settings source line for 1.05, and do not assume #194's extra commits are present. Keep Patch Matrix read-only in 1.05. Defer WebPlayer parity, song-patch/framework work, #204 911 integration and Matrix editing to later work.

No merge, branch deletion, firmware flash or product-code modification is authorized by this report.

## Claude's answers to the ten open questions

1. **PR #196 versus #194**
   - Claude reports that the #196 line is the correct base.
   - Claude reports that #194 contains 10 commits absent from candidate `831e8412`, covering HOME navigation/telemetry, EDIT-lock assertions and documentation for eight extra patches.
   - Do not merge #194 wholesale. Review only whether HOME-exit and EDIT-lock assertions remain useful, because Patch Matrix has since changed EDIT behaviour.
   - Verification still required: obtain full candidate SHA; compare exact ancestry and inspect the assertions against current EDIT/Matrix semantics.

2. **Factory bank**
   - Claude recommends PR #229 as the source line for firmware 1.05.
   - Claude recommends closing PR #226 as superseded.
   - Closing #226 and deleting its branch require explicit owner approval. Do not delete the branch or close the PR automatically.
   - Verify #229 is actually in the selected 1.05 ancestry before release.

3. **Web parity**
   - Explicitly deferred to the separate WebPlayer workstream.

4. **Patch Matrix**
   - Keep Matrix read-only in firmware 1.05.
   - Phase 2 editing is deferred until effect-level route evidence exists.
   - Claude flags PR #236 as red and recommends addressing it before Matrix editing.
   - Verify the exact #236 check failure and its source/route coverage before deciding the fix.

5. **MIDI**
   - Physical MIDI captures are owner/hardware work.
   - Claude reports that firmware MIDI Clock / Start / Stop handling was not found.
   - This is a reported absence, not yet independently verified. Inspect firmware MIDI parser/router and define whether clock transport is required for 1.05 or a later milestone.

6. **Web input**
   - Microphone/audio-file input is outside firmware scope.

7. **DUO harness**
   - Claude reports that the full DUO harness (1372 lines) is already present in candidate `831e8412` and the relevant PR is closed.
   - Verify the file path, ancestry and test invocation; no tests were run as part of Claude's report.

8. **PR #204 — 911 contour**
   - Keep #204 out of firmware 1.05.
   - Reconcile it after 1.05 as a separate integration item.

9. **Sequencer descriptive text**
   - Claude flags `patches/11-karn-evil-9.json`: its play text describes the Moog 960 while `kind` is `pattern`.
   - Also inspect `patches/12-tangerine-schulze.json`.
   - Proposed scope: correct descriptive text only; do not rewrite patterns.
   - Verify both files on the exact #229/1.05 candidate before changing them.

10. **Patch validation CI**
    - Claude reports that `tests/patches.test.js` is invoked through `ci.yml` → `run_all.sh`.
    - Claude reports that `ci.yml` only triggers for listed base branches and #229's current base is not listed, so this test likely did not run on #229.
    - This is a CI trigger/evidence gap, not proof that the test fails.
    - Required action: retarget the validation PR/branch to the selected integration branch or add the appropriate base branch to workflow triggers, then inspect the resulting run on the exact candidate SHA.

## Additional ancestry inventory, PRs #168–#236

Claude reports present by ancestry in `831e8412`:
- #181
- #190
- #192 base
- #196

Claude reports absent:
- #194 — 10 commits not in candidate, as described above.
- #198 — six commits including HOME geometry tests; its layout is reportedly superseded by the owner-approved three-row HOME from #203.
- #191 and #195 — WebPlayer scope.

Claude reports that the following song-patch/framework PRs are not on the current firmware head:
- #222, #227, #228, #230, #232, #234.

Recommendation: after 1.05, port approved song-patch data in one controlled PR. Do not rewrite the six song patterns as part of that port.

Claude reports these as reference-only documents/design:
- #216, #217, #231.

All ancestry and supersession statements above require exact-SHA verification before being used as release evidence.

## Versioning and package naming

Claude reports the following owner requirement:
- HOME displays `APP_VERSION_LABEL` in the bottom-right.
- Every new package handed to the owner must increment both `APP_VERSION_LABEL` and `APP_VERSION_CODE` in the same commit.
- Package filename must equal the version label.
- Target next version: 1.05.
- The current 1.04 file reportedly displays v1.03.

Treat this as a release acceptance rule. Verify the exact source of both constants and the packaging workflow before producing a package. Do not build, publish or flash a package without the owner's separate approval.

## Proposed sequence from Claude

1. Prepare 1.05 from the selected #196 integration line, bringing in the #229 bank/settings work and #223 Bluetooth interaction plus #231 BPM UX/documentation as appropriate. Resolve items 9 and 10 above.
2. Resolve and validate #236.
3. Add song mode / approved song-patch data.
4. Proceed to Patch Matrix editing only after effect-level route evidence.

This sequence is recorded as a proposal, not an approved execution order. In particular, #223 and #231 must be checked for exact ancestry and compatibility before inclusion.

## ChatGPT review / next verification gates

Before treating this as the 1.05 plan:
1. Resolve the full SHA and branch name for `831e8412`.
2. Independently compare #196, #194, #229, #223 and #231 ancestry against that full SHA.
3. Inspect #236's failing checks and identify the specific failing route/test.
4. Verify the DUO harness path and test command on the candidate.
5. Inspect the two sequencer JSON descriptions without modifying pattern data.
6. Verify `ci.yml` branch filters and confirm a patch-test run on the selected integration candidate.
7. Verify version constants and package naming rule in source and build workflow.
8. Keep MIDI Clock/Start/Stop as an explicit open requirement decision, not an assumed feature.

## Status
Claude firmware report received and recorded. No tests were run by Claude in this report. No independent revalidation or product changes are claimed here. No PR was merged or closed, no branch deleted, no firmware package built or flashed.
