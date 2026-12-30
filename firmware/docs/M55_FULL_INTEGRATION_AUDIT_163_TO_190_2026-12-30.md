# M55 full integration audit: PR #163 through PR #190

**Date:** 2026-12-30  
**Audit branch:** `integration/m55-audit-pr191-2026-12-30`  
**Audit base:** PR #186 HEAD `eeb4949fd40b87f252b2e2411d19d9fa41a4324d`  
**Scope:** historical decisions and implementation continuity from #163 through roadmap issue #168 and onward through #190.  
**Status:** source/repository audit and integration proposal. This document is not a merge, release, flash, or hardware-validation approval.

## 1. Executive finding

The user's observation that the latest flashed firmware does not show the expected HOME patch view or encoder-based module navigation is explained by branch ancestry, not by a failed screen redraw alone.

- PR #181 contains the FM-1 control-surface navigation work and Cable View/editor data layer.
- PR #186 is stacked on #181 and contains the later HOME patch-view prototype, including stored cables and selected built-in/normalled routes.
- PR #190 is based on PR #178, not on #181/#186. Comparing #186 HEAD `eeb4949f` with the audited #190 HEAD `3a6ff7f4` reports a diverged history: 40 commits ahead and 32 behind, with merge base #178 HEAD `6f1b66b9`.
- Consequently, the #190 candidate does not contain the #181/#186 HOME patch-view renderer or the #181 ALGORITHM/SELECT encoder navigation. Its `draw_home()` is the earlier fixed module grid; its HOME navigation advances with the B_SEL button.
- The previous CI pass for #190 did not test the UI code that exists on #186. CI can be green while the required UI branch is absent from the candidate.

This is a confirmed integration-line omission. It is not evidence that the two flashed firmware files are byte-identical. That separate question requires the exact two package files and independently verified SHA-256 digests.

## 2. Source and evidence method

The audit reviewed:
- Roadmap issue #168 body and its 96-comment timeline, including the owner constraints, C1–C5 findings and GPT-1…GPT-5 handover.
- PR metadata, descriptions, changed-file inventories, selected full patches and relevant source files for PRs #163–#190.
- Git commit ancestry and compare results for #178, #181, #186 and #190.
- Native app source and host acceptance/persistence tests on the relevant heads.

Evidence labels:
- **SOURCE-CONFIRMED:** verified in a repository file or diff.
- **CI-REPORTED:** a workflow result recorded for the exact commit in the PR/issue history; not a hardware claim.
- **OWNER-OBSERVED:** reported by the owner from a physical device.
- **OPEN:** not implemented, not tested, or awaiting owner decision.
- **NOT INCLUDED:** exists on another branch but is not in the candidate ancestry.

The #167 proposal-reconciliation document explicitly says it was not a line-by-line audit of every PR and that two old shared-chat URLs could not be retrieved. This audit therefore uses the retrievable repository and issue history and does not invent the contents of inaccessible chats.

## 3. PR-by-PR reconciliation

| PR / issue | Subject and relevant result | Audit disposition |
|---|---|---|
| #163 | fm1-base pin and bounded BLE diagnostic formatting; buffer patch and build guards. Host/target evidence recorded; FM1Kit audit reported 10 pass + 1 non-blocking note on its package commit. | **Retain.** This implementation is included in #169 and downstream #178. Hardware BLE/recovery remains separate. |
| #164 | Documentation-only repository cleanup and cross-project audit. Records 911/P1-1, cross-project evidence and boundaries. | **Retain as documentation/evidence**, not a runtime feature. |
| #165 | 952-inspired mono retrigger helper and tests; explicitly not DUO in its initial scope. | **Superseded by later DUO work.** Its ownership and trigger findings remain relevant. |
| #166 | PULSE VAR and SOLAR BRASS VAR JSON patches. The original issue #168 discussion found silent generator truncation when the bank was still 12; later #169 reconciliation reports both JSON blobs were separately included and the bank expanded. | **Retain assets through #169/#178.** Do not reintroduce the old 12-patch truncation assumption. |
| #167 | Proposal reconciliation and three design proposals: CI partitioning, 64-step/multitrack sequencing, System 55 module completion. | **Research/documentation input.** Its own report is not implementation evidence; the proposals remain gated. |
| #168 | Owner roadmap and governance issue. Requires no silent proposal loss, full control-surface use, broader modules, two new patches and at least two 952 voices; prohibits merge/flash/license changes without separate approval. | **Controlling roadmap and evidence timeline.** |
| #169 | Integrated base: #163 BLE, #165 mono-retrigger lineage, #166 patch assets, S960 scheduler and DSP test gates. | **Base retained through #178.** Exact CI evidence is commit-specific. |
| #170 | Dual-JEDEC loader change on a divergent base. | **Do not integrate wholesale.** The selected loader guard was selectively ported through #173. |
| #171 | Bounded two-voice 952-inspired DUO, app ownership adapter and transition tests. | **Superseded by #178 integration**, with #177 ordering fix included there. |
| #172 | Documentation/workflow reconciliation for BLE evidence. | **Included as documentation lineage in #173/#178.** |
| #173 | Selective port of dual-JEDEC loader guard onto the current #172/#169 line. | **Included in #178.** Static guard checks do not prove physical recovery. |
| #174 | HOME overview, SELECT module navigation and safer SAVE flow. | **Functionality partially integrated in #178.** Its simple HOME grid is not the later patch graph in #186. |
| #175 | Owner-approved four-view native editor architecture: Module, Matrix, Cable and Recipe over one canonical patch model. | **Not complete.** C validation/projection layer exists, but PR #175 explicitly says rendered editor screens and physical navigation are not integrated. #181/#186 implement bounded navigation/Cable View/HOME slices, not the full four-view editor or Recipe View. |
| #176 | Test-only corrections for #174 acceptance script. | **Included in #178 lineage.** |
| #177 | DUO channel-addressed Note On/Off and voice-swap fix. | **Included in #178 lineage.** |
| #178 | First-flash integration: #169 → #173 → #171 → #177 → #174 → #176. Exact HEAD `6f1b66b9`; host, persistence and target jobs reported success; FM1Kit audit was queued in the PR body. | **Integration baseline for #190.** It does not contain #181/#186. |
| #179 | Android rollback/recovery path source audit. | **Must remain open and be read before any flash.** Actual FM-1 identity, JEDEC, full backup/export and restore/reboot remain hardware-pending. |
| #180 | Dual-NOR source compatibility contract and panel clock selection. | **Included in #181 ancestry.** Static checks are not physical proof for both chips. |
| #181 | Full physical control-surface navigation and Cable View/editor C data layer. ALGORITHM selects module family; SELECT selects an instance; navigation is available while EDIT is locked. | **Required integration component.** It is absent from #190's ancestry. |
| #182 | English project-documentation translation. | **Documentation branch toward main; not firmware integration.** |
| #183 | Project proposal and source-linked FM-1 module reference. | **Documentation/reference input.** It identifies remaining patch-graph and module gaps; it does not prove those gaps implemented. |
| #184 | ASan/UBSan coverage for DUO DSP. | **Test-only; include in the future combined test line.** |
| #185 | Per-voice envelope isolation tests for DUO. | **Test-only; include with #184/#187.** |
| #186 | HOME patch view with fixed module positions, active modules, stored cables and selected built-in routes. | **Required integration component.** It is stacked on #181 and is absent from #190's ancestry. Its host-only checks are not target/hardware evidence. |
| #187 | App harness tests for cross-source DUO ownership and panic recovery, stacked on #184/#185. | **Required test component.** Not included in #190. |
| #188 | Duplicate implementation of the six song-linked factory patterns, using accent 0–100. | **Superseded-pending by #190.** Do not merge. Its web-player accent support may be evaluated separately. |
| #189 | Candidate patches under `patches/candidates/`; not in factory bank or build validator. | **Separate candidate work.** No import into the fixed factory bank without owner approval and bank-contract review. |
| #190 | Six song-linked patterns, 0..127 native accent representation and independent global Moog 960 selection/settings. | **Continue as the sequencer feature source**, but do not treat it as the complete UI integration candidate. Requires the accent-schema and settings-migration safety tests described below. |

## 4. Confirmed omissions and behavioural mismatches

### 4.1 HOME view

On #190 HEAD `3a6ff7f4`, `draw_home()` draws:
- title and preset name;
- a fixed list of module labels;
- one selection highlight;
- stored cable count.

It does not draw the module graph, active/inactive module states, stored cable paths or built-in routes.

On #186 HEAD `eeb4949f`, `draw_home()` draws fixed-position module nodes, highlights modules inferred from patch parameters and active cables, draws stored cables and selected built-in routes, and lists connections touching the selected module. The HOME prototype still has bounded limitations: only a subset of selected routes is visualised; keyboard is represented as lit rather than with pitch lines; FX activity is not fully represented; the cable routing uses fixed geometry and does not implement path finding.

**Finding:** the physical screen you expected is in #186, not in #190.

### 4.2 Physical navigation controls

On #190, ordinary HOME module navigation is incremented by the B_SEL button. The normal branch does not consume the SELECT encoder for HOME module selection.

On #181/#186, ALGORITHM and SELECT encoders are used for module-family and instance navigation in the normal patch view, including when EDIT is locked. The #181 source plan also documents that K1–K4 remain protected by EDIT and that ARP/Pattern SEQ/Moog 960 retain context-specific mappings.

**Finding:** #190 does not contain the #181 encoder-navigation implementation. The user's observation that the physical SELECT button is still required is consistent with the source on the flashed #190 candidate.

### 4.3 Cable editor completeness

#181 adds a bounded C cable transaction and Module/Matrix/Cable data projections, plus a read-only Cable View. It explicitly does not claim that a full cable editing UI is complete. #175's four-view architecture remains a design direction; Recipe View and complete physical cable editing are still open.

**Finding:** do not label the full native patch editor complete. #191 must preserve this boundary.

### 4.4 Tests do not assert the missing UI

#190's `basic.txt` tests assert HOME state and selected-module index changes through button taps. They do not assert the rendered HOME graph, active/inactive module state, cable routes or use of the SELECT encoder. A green host acceptance run therefore cannot detect the branch omission.

**Required test correction:** add explicit encoder-navigation tests and source-backed view-model assertions for module activity and route rendering. Host tests should not be represented as display legibility or physical ergonomics proof.

## 5. PR #190 data and persistence risks

### 5.1 Accent encoding ambiguity

#188 stores accent in 0..100; #190 quantises it to 0..127. The #190 helper retains legacy boolean compatibility by treating accent value 1 as a legacy accented boolean. That means a legitimate new accent value of exactly 1 is indistinguishable from the old boolean value 1.

The #168 C2 audit correctly identified the ambiguity. #190's current schema-4 persistence path does not introduce a distinct accent-format version that makes the representation unambiguous.

**Required before combining:** add an explicit schema/version marker or a versioned conversion boundary; preserve old 0/1 boolean records as 0/127 (or equivalent established legacy semantics) while preserving new-format accent=1 as 1. Add fixtures for old schema accent 0 and 1 and new schema accent 1, plus range and round-trip tests. Do not silently reinterpret saved user patterns.

### 5.2 Settings-object migration

#190 expands the settings object from the legacy 8-byte layout to include `seq_kind` and `m55_s960_config_t`. The source defines `settings_legacy_t`, but the current host persistence harness tests user-patch schemas, not this app-level settings-object migration.

**Required before combining:** add production-path tests for:
- legacy settings record preserves octave and preset and supplies deterministic defaults for new sequencer fields;
- current settings record round-trips sequencer kind and 960 configuration;
- short/corrupt/unknown settings record safely falls back to documented defaults;
- preset index is clamped/validated against the current 14 factory + INIT + 4 user selection contract.

Do not infer settings migration correctness from user-patch schema tests.

## 6. Branch and package lineage

The Git comparison establishes:
- #178 HEAD `6f1b66b9` is the merge base for #181/#186 and #190.
- #181 HEAD `22378caf` is 27 commits ahead of #178.
- #186 HEAD `eeb4949f` is 32 commits ahead of #178 and includes #181's control-surface and cable-editor work plus the HOME patch-view follow-up.
- #190 HEAD `3a6ff7f4` is 40 commits ahead of #178.
- Comparing #186 with #190 reports diverged history (40 ahead / 32 behind, merge base #178).

Thus the most recent #190 target package is not proof of the #186 HOME/control UI. A target package from #190 cannot validate code that is not in its source ancestry.

Package identity note: the #178 package hash recorded in its PR body is `e9666f4ab7fccf6f44cb42abd8d36dcbbb3f52782012079b7d9e170f2ff6416e`. #181/#186 target or FM1Kit jobs were not all completed; the issue timeline reports cancellation of FM1Kit on #181 and no target/FΜ1Kit validation for #186. #190 has its own target results, but those are for the #190 branch. These hashes must not be conflated.

## 7. Correct continuation proposal for PR #191

Create one Draft integration line from #186's exact head, not from #190 or #178 alone:

1. Base: #186 HEAD `eeb4949fd40b87f252b2e2411d19d9fa41a4324d` (which includes #178 + #181 + #186).
2. Port #190's sequencer and six pattern work onto that base after resolving conflicts. Do not discard the #181 encoder navigation or #186 HOME patch view when resolving `app.c`.
3. Before accepting #190's persistence changes, complete the accent-format versioning and settings-object migration tests in Sections 5.1 and 5.2.
4. Add #187's source-ownership/panic harness, retaining #184 ASan/UBSan and #185 envelope-isolation tests. Verify the host workflow actually executes each harness.
5. Keep the #180 dual-NOR compatibility line in the target workflow.
6. Keep #179 open and require its recovery findings to be reviewed before any physical flash.
7. Do not merge to main, flash, publish, change licensing or delete branches.
8. Require all checks on the same final PR #191 commit: host acceptance, canonical engine C suite, persistence, target package, FM1Kit static package/recovery audit (completed, not cancelled), and SHA-256 of the exact generated firmware package.
9. Add acceptance coverage for HOME graph, active module highlighting, built-in routes, encoder navigation, EDIT lock protection, and context-specific SEQ/ARP mappings.
10. Hardware acceptance remains a separate owner-operated gate: actual module navigation, readable screen, redraw/audio behaviour, backup/recovery, boot, audio, CPU/XRUN, USB and BLE.

### Proposed acceptance matrix

| ID | Acceptance requirement | Minimum evidence |
|---|---|---|
| UI-HOME-01 | HOME preserves active preset and displays patch topology | host state/model test + visual inspection of generated framebuffer/screenshot |
| UI-HOME-02 | Active/inactive modules reflect current patch state | deterministic fixture tests for multiple presets |
| UI-HOME-03 | Stored and built-in routes are distinguished and drawn | fixtures for no stored cables, normalled routes and explicit cables |
| UI-NAV-01 | ALGORITHM changes module family; SELECT changes module instance | host encoder injection tests |
| UI-NAV-02 | K1–K4 cannot edit while EDIT locked or HOME is active | negative tests |
| UI-NAV-03 | SEQ/ARP context retains its own SELECT/ALGORITHM semantics | regression tests |
| SEQ-ACC-01 | Legacy boolean and new numeric accent values are unambiguous | schema migration and round-trip tests |
| SEQ-SET-01 | Legacy/current/corrupt settings records handled safely | app-level settings harness |
| DUO-OWN-01 | Multi-source same-note ownership and release handoff | #187 app harness |
| DUO-PANIC-01 | Queue exhaustion closes gates and clears ownership | #187 app harness |
| TARGET-01 | FM-1 target package builds on exact PR #191 HEAD | target workflow |
| PACKAGE-01 | FM1Kit audit completes on exact package | completed static audit artifact |
| PACKAGE-02 | Exact package SHA-256 is independently verified | package + manifest |
| HW-01 | Physical HOME/navigation/controls and audio validated | owner test on actual FM-1, separately recorded |

## 8. Owner decisions and explicit non-claims

- The six song-linked patterns are still subject to the owner decision in C3. Until the owner decides, do not merge to main, release or publish Pages containing them. Their presence on a Draft integration branch is not publication approval.
- This audit does not authorise a physical flash. #179's recovery requirements remain open.
- No physical proof is claimed for both NOR variants, panel timing, DUO real-time headroom, LCD legibility, USB/BLE, audio or recovery.
- No claim is made that the four-view patch editor or fully free System 55 graph is complete.
- The actual two-package comparison remains open until both firmware files are available for independent SHA-256 calculation.

## 9. Audit conclusion

The principal omission is confirmed: #190 was continued from #178 without the #181/#186 UI line. This explains why the flashed candidate still presents the older HOME/module navigation behaviour. The corrective path is a single #191 Draft integration based on #186, with #190's sequencer changes and #187's DUO tests added only after the two persistence-safety gates are closed and exact-head CI is run.

No existing PR should be merged into main as a shortcut. PR #191 must be reviewed as one coherent candidate with one final commit identity and one exact package digest.


## 10. Exact-head CI qualification for #190

The PR description's statement that host and target CI are running must not be read as a completed exact-HEAD validation.

- Commit `8448c53d6c485afb8599d2ee909968a75d1ce986`: the host run failed the SKIP and REST expectations; the chained-row expectation passed. The target job succeeded and produced a package, while the dependent FM1Kit audit was queued.
- Commit `3a6ff7f4351adb51dded67cd0a9f823b373584b6`: a test-only cursor reset was pushed to select stage 0 before the STOP/SKIP/REST sequence. At the time of this audit, no PR workflow run was returned for this exact commit.
- Therefore there is no completed positive host validation for the exact audited #190 HEAD in the available run evidence. The earlier target package is not an exact-HEAD package, and its queued FM1Kit job is not a pass.

The #190 test correction does not change the HOME/control-surface omission. It addresses a separate 960 test-fixture cursor issue. Exact-head host, target and FM1Kit evidence must be regenerated after #190 is ported into the #186-based #192 line.
