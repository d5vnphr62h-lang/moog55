# Control Room audit addendum — PR #194 ancestry reconciliation

**Date:** 2027-01-02  
**Repository:** `d5vnphr62h-lang/moog55`  
**Branch:** `audit/control-room-baseline-2027-01-02`

## Executive finding

PR #194 is based on PR #192's audit branch and is 10 commits ahead of that base, but its head is not a straightforward descendant of the current PR #186 or PR #190 heads. The PR description states an intention to integrate the #181/#186 UI line, #190 sequencer and #187 DUO regressions. Git ancestry comparisons show that these are not all present as complete commit ancestry.

This is a material gap between the PR's stated integration scope and its current Git lineage. Selective source ports may exist, but those must be demonstrated by source and tests; they must not be inferred from PR prose.

## Exact commits compared

- PR #194 head: `2cdf74415c0ad3104b3563caeac24b5b8a08c952`
- PR #194 base: `78bdacb8d8a56e99fa5f5ef50b8a7cbc28746aec`
- Current PR #186 head: `786f5367fcf77f81593c4d28f3ec26fa6393c3ee`
- PR #186 head recorded as PR #192's base: `eeb4949fd40b87f252b2e2411d19d9fa41a4324d`
- PR #190 head: `3a6ff7f4351adb51dded67cd0a9f823b373584b6`
- PR #187 head: `abda3b837e552efd7ceaacce0dd98ba91ef93757`

## Compare results

| Comparison | Result | Meaning |
|---|---|---|
| #194 head vs #192 head | ahead 10, behind 0 | #194 is a direct continuation of #192. |
| #194 head vs current #186 head | diverged; ahead 17, behind 3; merge base `eeb4949f...` | Current #186 has advanced three commits beyond the version used by #192. Those three current #186 commits are not in #194's ancestry. |
| #194 head vs #190 head | diverged; ahead 49, behind 40; merge base `6f1b66b9...` | #194 does not contain #190's full commit line. Any sequencer functionality in #194 must be verified as a selective port. |
| #194 head vs #187 head | diverged; ahead 36, behind 12; merge base `72fa5d59...` | #194 does not contain #187's full DUO test commit line. Any DUO test coverage must be verified independently. |

## Changed-file evidence

PR #194's changed-file list against its PR base contains only:
- `docs/audits/M55_EXTRA_PATCH_SOURCE_AUDIT.md`
- `docs/audits/M55_HOME_RECONCILIATION_PR194_2026-12-31.md`
- `docs/design/M55_EXTRA_PATCH_BANK_PLAN.md`
- `firmware/app/app.c`
- `firmware/app/tests/basic.txt`

By contrast, PR #187 reports one changed file and 326 additions; its purpose is DUO source ownership and panic recovery tests. PR #194's changed-file list does not show that test file. This is consistent with the ancestry comparison: do not claim #187's complete test harness is included without locating its exact implementation in #194's tree.

PR #194's own body lists GPT-7 SELECT cursor implementation as not included, and says no firmware package or combined release-gate/host/target/persistence/FM1Kit pass exists on one exact HEAD.

## Required follow-up

1. Inspect the three commits by which current #186 is ahead of the #192 base. Decide whether they contain required fixes or documentation that #194 must preserve.
2. Inspect #194's `firmware/app/app.c` and `firmware/app/tests/basic.txt` against #181/#186 and #190 source. Identify exactly which functions and behaviours were ported.
3. Check whether the six sequencer patterns, independent Moog 960 settings, accent semantics and migration logic from #190 are present and tested in #194. Do not equate changed `app.c` with full feature port.
4. Locate #187's ownership/panic tests in #194's full tree. If absent, record them as not integrated; if selectively reimplemented, compare assertions and failure modes.
5. Update #194's PR body and acceptance checklist only after source evidence is established. Do not modify the PR during this audit.
6. Re-run the required host, persistence, target, FM1Kit and release-gate checks on the same final head after any authorised integration.

## Audit disposition

**PR #194 remains Draft / HOLD.** It is a useful corrective continuation, but current ancestry does not prove complete integration of current #186, #190 or #187. The one successful host check is insufficient to close these gaps. No merge, firmware flash or release is authorised by this finding.
