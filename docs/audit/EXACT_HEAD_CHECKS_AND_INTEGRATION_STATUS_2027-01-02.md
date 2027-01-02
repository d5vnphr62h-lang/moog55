# Control Room audit addendum — exact-head checks and corrective integration state

**Date:** 2027-01-02  
**Branch:** `audit/control-room-baseline-2027-01-02`  
**Purpose:** Correct and extend the initial baseline using direct GitHub PR metadata and check-run queries. This addendum takes precedence over any older statement in the baseline where the two conflict.

## 1. Important correction: PR #190 exact-head checks

The initial baseline carried a historical note that no positive host validation had been returned for the exact audited #190 HEAD. A fresh check-run query on 2027-01-02 now returns six completed successful checks for the exact head:

- PR #190 head: `3a6ff7f4351adb51dded67cd0a9f823b373584b6`
- Base: `6f1b66b9ec935f8f11c334d622f3125467153767`
- Checks: host (two runs), persistence, target, fm1-base-storage, FM1Kit static package and recovery audit — all `completed/success`.

**Corrected interpretation:** #190 does have a green exact-head CI set in the currently returned GitHub check-run evidence. This does not resolve its source-line omission: #190 is still based on #178 and does not inherit #181/#186. It also does not prove physical FM-1 acceptance, nor does it test code absent from its ancestry.

The old note in the baseline should be read as a snapshot of the earlier evidence retrieval, not the current check status.

## 2. Exact-head check snapshot for integration-critical PRs

All SHAs below are full head/base SHAs returned by GitHub at the time of this query. The listed checks are check-run conclusions, not a claim that every possible acceptance gate exists.

| PR | Head SHA | Base SHA | Returned completed checks | Interpretation |
|---:|---|---|---|---|
| #186 | `786f5367fcf77f81593c4d28f3ec26fa6393c3ee` | `22378caf9dbf1c916dee9179a6b3b3c5dd379f3d` | 3 host runs: success | Host-only evidence. No target/FM1Kit evidence in this returned set. |
| #190 | `3a6ff7f4351adb51dded67cd0a9f823b373584b6` | `6f1b66b9ec935f8f11c334d622f3125467153767` | 2 host, persistence, target, fm1-base-storage, FM1Kit: all success | Stronger CI set, but does not include #181/#186 UI ancestry. |
| #192 | `78bdacb8d8a56e99fa5f5ef50b8a7cbc28746aec` | `eeb4949fd40b87f252b2e2411d19d9fa41a4324d` | 1 host: success | Documentation/audit head only; not full release-gate evidence. |
| #194 | `2cdf74415c0ad3104b3563caeac24b5b8a08c952` | `78bdacb8d8a56e99fa5f5ef50b8a7cbc28746aec` | 1 host: success | Not sufficient for firmware package/release acceptance. |
| #195 | `6c0468c15c49b4891880b33ec57651e744030577` | `809a2d51ca7f136cd752dd11cebcdc84f0b4504c` | C/JavaScript host tests, host: success | Host evidence only. |
| #213 | `7cbf8d4c2aae6106754fcfd1995f1d5e3b858ca6` | `ab514734908217ace7eb041ea3746ac7504c7677` | WebPlayer DSP/editor/transport/storage/browser: success | Browser/host workflow; not physical FM-1 MIDI acceptance. |
| #215 | `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e` | `ab514734908217ace7eb041ea3746ac7504c7677` | WebPlayer DSP/editor/transport/storage/browser (2 runs): success | Same base as #213, different head; not proof that #213 is included. |
| #217 | `f31e3d81a97819682078e1febd8fa026a6eadb62` | `0999e0b237d13ad830b0a8010e521c76c5210896` | C/JavaScript host tests, host (2 runs): success | Documentation/host evidence only; separate base from #213/#215. |
| #224 | `7b420a4b109b398c73fa014fd915be2e163e12e7` | `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e` | WebPlayer DSP/editor/transport/storage/browser: success | Stacked on #215 head; verify exact source ancestry and feature coverage. |
| #225 | `ea8fe1ad0325e2690a7ee3e1fc3b0bb347de6d1b` | `d486be09f8c4175ca8187901fc26bea29941cacf` | 2 host runs: success | Audit/host evidence, not proof all route destinations are implemented. |
| #229 | `b90826b2ea8fb7547352fb0fba5857e6b8c4c46c` | `d486be09f8c4175ca8187901fc26bea29941cacf` | FM1Kit, persistence, target, fm1-base-storage, host: all success | Strong exact-head CI evidence for this firmware bank candidate; not a merge or physical owner acceptance. |
| #230 | `a70bbce13783e426b12ab8bcef665de91ff50eda` | `7fde1ec085a2a46f3958b2bd793bfc501dc2527a` | Candidate structural and WebPlayer model validation: success | Narrow candidate validation. Does not establish firmware bank or hardware acceptance. |

## 3. PR #194 current body: explicit not-included gates

The current PR #194 body explicitly says the following are **NOT INCLUDED**:
- No firmware package; release gate and required host/target/persistence/FM1Kit checks have not passed together on one exact HEAD.
- No physical FM-1 validation or flash.
- No merge to main or release.
- GPT-7 SELECT cursor implementation is not yet included.
- Eight identified source candidates have been structurally audited but are not yet ported into the numbered factory bank or proven in a firmware image.
- Public-distribution rights clearance is not asserted.

The PR body also states that the six PR #189 candidate arrays each contain 16 repeated copies of one unique 8-step pattern and will not be imported into the production bank. The I FEEL LOVE and CHARIOTS candidates are described as owner-supplied System 55-inspired approximations; requested HPF and independent second-envelope features are not represented by the current schema.

**Implication:** #194 is a corrective integration candidate, not a release-ready package. Its one successful host check does not override its explicit NOT INCLUDED section.

## 4. Branch relationship facts

Current PR metadata reconfirms:
- #181 is based on `fix/m55-dual-nor-compat-2026-12-29`; #186 is based on #181's head branch.
- #190 is based on `integration/m55-first-flash-2026-12-29`, not #181/#186.
- #192 uses #186's head as its base and its head branch is `integration/m55-audit-pr191-2026-12-30`.
- #194 uses #192's head branch as its base and has head `integration/m55-ui-seq-2026-12-31`.
- #191 is a separate WebPlayer parity PR based on #190's sequencer branch.
- #195 is on a different base `claude/m55-integration-2026-12-31`.
- #213 and #215 share the same base but are separate heads.
- #224 is based on #215's exact head.
- #217 is based on a different branch.
- #225 and #229 share a base but are separate heads.
- #230 is based on `feat/m55-song-patches-2027-01-02`, so its validation lineage must be traced separately.

## 5. Next audit priorities

1. Inspect #194 full diff and tree against #192/#186/#190, with particular focus on whether #181/#186 UI functions survive the sequencer port and whether #187 tests are present.
2. Inspect #194 workflow definitions and determine why only a host check is returned on its exact head; do not infer missing jobs from the PR body alone.
3. Inspect #229 settings-v3 migration code and exact workflow artifacts; verify that its successful checks exercise legacy settings migration and the expanded 35-patch bank as intended.
4. Inspect #230 validator source and fixtures; determine whether it validates the actual generated firmware bank or only candidate/WebPlayer model structures.
5. Inspect #213/#215/#224 actual MIDI mappings and source ancestry; distinguish a browser mock/controller profile from physical FM-1 USB/BLE traffic.
6. Continue the historical PR lineage reconstruction and compare exact commit trees, not just branch names or PR descriptions.

## 6. Evidence qualification

This document records GitHub check-run states returned during the 2027-01-02 audit. Re-fetch before any release decision because branches and checks may advance. A successful check is evidence only for the exact commit and the scope of that workflow. It is not a hardware test unless the workflow explicitly demonstrates the physical target and records device/firmware/host/transport evidence.
