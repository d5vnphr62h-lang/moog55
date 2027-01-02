# PR #239 Recovery and Pre-Flash Validation Report

Date: 2 January 2027  
Repository: d5vnphr62h-lang/moog55  
Primary candidate: PR #239, branch firmware/m55-next-2027-01-02  
Candidate audit baseline: ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d  
Recovery branch: fix/pr239-bpm-focus-lifecycle-2027-01-02  
Recovery PR: #243 (Draft; separate from PR #239)  
Status: DRAFT AUDIT — NOT APPROVED FOR FLASH

## 1. Scope and guardrails

This recovery branch is based directly on the PR #239 audit baseline. PR #239 and its branch were not modified. No merge, flash, release, deployment, license change, ownership metadata change, factory patch edit, persistent bank-index change, or MIDI-routing/semantics change was performed.

The recovery branch contains:
- the BPM-focus lifecycle reset in firmware/app/app.c;
- expanded host acceptance coverage in firmware/app/tests/basic.txt;
- a target workflow base-branch allowlist entry so PR #243 can run the target-package workflow;
- report-trigger paths in the host and target workflows so this report's final commit can receive exact-HEAD validation.

The workflow changes only enable existing validation workflows for the recovery branch/report. They do not alter firmware build flags or package contents.

## 2. BPM-focus root cause and correction

### Finding

seq_bpm_focus is a contextual Pattern-only state. The original implementation cleared it on SEQ exit, SEL exit, and sequencer-kind changes, but did not clear it in select_preset() or home_short_action().

That left a stale focus flag possible across a patch boundary or HOME transition. Since K1 is routed to BPM while the flag is active, K1 could continue changing tempo rather than returning to the normal step-edit or HOME/module function.

### Correction

In firmware/app/app.c:
- select_preset() clears seq_bpm_focus after the selected patch has been accepted by the engine and the preset index is committed.
- home_short_action() clears seq_bpm_focus while leaving the sequencer view and returning to HOME.

The reset is placed after successful patch selection; a rejected/queue-full patch change does not falsely commit a new preset state.

### Regression coverage

firmware/app/tests/basic.txt now exercises:
1. Pattern BPM focus activation and K1 tempo adjustment;
2. patch change while focus is active, followed by a focus-zero assertion;
3. K1 returning to Pattern step-note editing after the patch change;
4. HOME while focus is active, followed by a focus-zero assertion and a check that K1 no longer changes BPM;
5. SEQ exit and re-entry with focus reset;
6. Pattern-to-960 mode selection and return to Pattern for subsequent existing test fixtures;
7. preservation of the existing Moog 960 runtime/editor and later Pattern/ARP fixtures.

The existing SEL-exit assertions remain intact; no assertion was weakened or removed.

Test limitation: the UI exposes sequencer-kind selection on the initial SEQ chooser page and BPM focus only on the Pattern page. Those controls are not simultaneously reachable in the normal UI state machine. Therefore the host script tests the focus reset on SEQ exit and then the 960 mode transition, while the direct reset on sequencer-kind change is additionally source-verified. A direct “focus active at the instant of kind change” interaction is not reachable through the present UI sequence.

## 3. Factory bank and migration audit

### Bank structure

- M55_FACTORY_PATCH_COUNT = 35
- M55_INIT_PATCH_INDEX = 35
- M55_TOTAL_BUILTIN_PATCHES = 36 (35 factory + separate INIT)
- M55_FACTORY_AUX_COUNT = 36
- Eight user slots occupy persistent indices 36–43.
- M55_PRESET_SLOT_COUNT = 44.
- Canonical patches/13-init.json has JSON display/index identity 13 but is excluded from the 35 persistent factory paths. It is generated as the separate RAM-only INIT auxiliary record; firmware factory lookup rejects index 35 for the persistent factory table.

The v1/v2 migration mapping remains:
- legacy/v1 INIT 14 → v3 INIT 35;
- v2 INIT 32 → v3 INIT 35;
- v1/v2 user slots map to v3 USER1–USER8 indices 36–43;
- the last pre-existing factory index is not shifted.

### Full canonical factory inventory

The following 35 canonical JSON records were inspected at the baseline. Factory slot is the zero-based firmware factory index plus one; JSON source index 13 is intentionally omitted from the persistent factory list.

| Slot | Canonical JSON | Patch identity / display name | Modules | Cables | Seq kind / BPM |
|---:|---|---|---|---:|---|
| 1 | 01-lucky-man.json | lucky-man / LUCKY MAN | KBD,VCO1,VCO2,VCO3,MIX,VCF,EG,VCA,OUT | 0 | pattern / 120 |
| 2 | 02-tomita-choir.json | tomita-choir / TOMITA CHOIR | KBD,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | pattern / 72 |
| 3 | 03-frankenstein.json | frankenstein / FRANKEN SWOOSH | KBD,VCO1,NOISE,MIX,VCF,EG,VCA,FX,OUT | 1 | pattern / 124 |
| 4 | 04-pop-corn.json | pop-corn / POP CORN | SEQ,ARP,KBD,VCO1,MIX,VCF,EG,VCA,OUT | 1 | pattern / 138 |
| 5 | 05-jarre-alien-drone.json | jarre-alien-drone / ALIEN DRONE | KBD,VCO1,VCO2,VCO3,NOISE,MIX,VCF,EG,LFO,VCA,FX,OUT | 2 | FM1 / 104 |
| 6 | 06-jarre-mono-glide.json | jarre-mono-glide / MONO GLIDE | KBD,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 118 |
| 7 | 07-jarre-modular-fx.json | jarre-modular-fx / MODULAR FX | KBD,VCO1,VCO2,VCO3,NOISE,MIX,VCF,EG,LFO,VCA,FX,OUT | 3 | FM1 / 100 |
| 8 | 08-jarre-engine-g.json | jarre-engine-g / ENGINE IN G | SEQ,KBD,VCO1,VCO2,VCO3,MIX,VCF,EG,LFO,VCA,OUT | 0 | FM1 / 111 |
| 9 | 09-jarre-lead-seq.json | jarre-lead-seq / LEAD SEQ | SEQ,ARP,KBD,VCO1,VCO2,MIX,VCF,EG,VCA,FX,OUT | 1 | FM1 / 124 |
| 10 | 10-jarre-epic-brass.json | jarre-epic-brass / EPIC BRASS | KBD,VCO1,VCO2,VCO3,MIX,VCF,EG,VCA,FX,OUT | 1 | FM1 / 100 |
| 11 | 11-karn-evil-9.json | karn-evil-9 / KARN EVIL 9 SEQ | EG,KBD,MIX,OUT,S960,VCA,VCF,VCO1,VCO2 | 2 | pattern / 136 |
| 12 | 12-tangerine-schulze.json | tangerine-schulze / TD SCHULZE SEQ | SEQ,KBD,VCO1,VCO2,VCO3,MIX,VCF,EG,LFO,VCA,FX,OUT | 2 | pattern / 118 |
| 13 | 14-m55-disco-pulse-var.json | m55-disco-pulse-var / PULSE VAR | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,VCA,FX,OUT | 1 | FM1 / 130 |
| 14 | 15-m55-solar-brass-var.json | m55-solar-brass-var / SOLAR BRASS VAR | KBD,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 2 | FM1 / 96 |
| 15 | 16-reactor-pulse.json | factory-16 / REACTOR PULSE | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 2 | FM1 / 100 |
| 16 | 17-reactor-bass.json | factory-17 / REACTOR BASS | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 17 | 18-chrome-pluck.json | factory-18 / CHROME PLUCK | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 18 | 19-afterglow-pad.json | factory-19 / AFTERGLOW PAD | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 2 | FM1 / 100 |
| 19 | 20-long-arc-bass.json | factory-20 / LONG ARC BASS | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 20 | 21-rainglass-gtr.json | factory-21 / RAINGLASS GTR | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 91 |
| 21 | 22-m55-piano.json | factory-22 / M55 PIANO | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 22 | 23-synth-lead.json | factory-23 / SYNTH LEAD | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 23 | 24-violin.json | factory-24 / VIOLIN | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 24 | 25-cello.json | factory-25 / CELLO | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 25 | 26-e-guitar.json | factory-26 / E GUITAR | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 26 | 27-trumpet.json | factory-27 / TRUMPET | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 27 | 28-saxophone.json | factory-28 / SAXOPHONE | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 28 | 29-flute.json | factory-29 / FLUTE | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 29 | 30-clarinet.json | factory-30 / CLARINET | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 30 | 31-organ.json | factory-31 / ORGAN | KBD,SEQ,VCO1,VCO2,MIX,VCF,EG,LFO,VCA,FX,OUT | 1 | FM1 / 100 |
| 31 | 32-disco-circuit.json | factory-32 / DISCO CIRCUIT | KBD,VCO1,VCO2,VCO3,MIX,VCF,EG,VCA,FX,OUT | 0 | FM1 / 126 |
| 32 | 33-chariots-fire.json | factory-33 / CHARIOTS FIRE | KBD,VCO1,VCO2,VCO3,MIX,VCF,EG,VCA,FX,OUT | 0 | FM1 / 120 |
| 33 | 34-shine-on-you-crazy-diamond.json | shine-on-you-crazy-diamond / SHINE ON | SEQ,KBD,VCO1,VCO2,MIX,VCF,EG,VCA,FX,OUT | 1 | FM1 / 68 |
| 34 | 35-autobahn.json | autobahn / AUTOBAHN | SEQ,KBD,VCO1,VCO2,MIX,VCF,EG,VCA,FX,OUT | 1 | FM1 / 160 |
| 35 | 36-cars.json | cars / CARS | SEQ,KBD,VCO1,VCO2,MIX,VCF,EG,VCA,FX,OUT | 1 | FM1 / 129 |

INIT source record: patches/13-init.json, identity init / M55 INIT, JSON index 13, blob SHA 9cc05f8bc2fae7c09d126fd1aa444db3326251a8. It remains separate from the persistent 35-patch factory list.

### Structural validation scope

The canonical source and generation path are:
- tools/build_patches.js calls M55MODEL.validate() for all patches/*.json records (including INIT) and checks module names, patchable cable endpoints/types/compatibility, parameter clamping, macros, pattern count/length/note range, and S960 row/range/stage/clock/gate/root constraints.
- firmware/generate_factory_patches.py requires exactly 35 numbered factory JSON files, plus separate 13-init.json; it generates the native DSP table and all auxiliary data. It requires 16 patterns per record, 1–16 pattern length, 16 steps per pattern, note 0–127, accent 0–1, supported sequencer/ARP rates and modes, and BPM 30–300.
- Across the 35 factory records this is 560 patterns and 8,960 sequencer steps. INIT adds 16 patterns and 256 steps separately.
- factory_bank_harness.c verifies every factory entry's expected name, retrieval and non-zero audio render. Its explicit full note/gate/accent fixtures cover ten song-based patterns; it is not an independent exact-value fixture for every step in the other 25 patches. Those remaining records are structurally validated and emitted by the canonical generator, but full per-step runtime parity is not separately asserted by the existing C fixture harness.

No JSON patch content or generated factory table was modified in this recovery.

## 4. Firmware version and package

Source metadata inspected:
- firmware/app/app.h: APP_NAME "M55 POCKET", APP_VERSION_CODE 106u, APP_VERSION_LABEL "v1.06" (recovery candidate v1.06; PR #239 baseline remains v1.05).
- Host acceptance contract expects firmware version code 106.
- firmware/app/fm1.toml: name = "M55POCKET", USB product "M55 Pocket Synth".
- Target workflow expects package m55pocket.fwsc and emits firmware.json plus M55-Pocket-SHA256SUMS.txt.

No license or owner metadata was changed. The package checksum and FM1Kit audit result must be taken from the final exact-HEAD target run below, not copied from an earlier intermediate build.

## 5. CI and test evidence

All workflow status claims must be tied to the exact final report HEAD. The following workflows are required:
- M55 FM-1 host validation;
- M55 user-patch persistence harness;
- M55 FM-1 target package, including FM1Kit static package and recovery audit.

The final exact-HEAD run IDs, per-job results, and firmware package SHA-256 are recorded in the update section below. Until each required result is PASS, the corresponding gate is not satisfied.

## 6. MIDI workstream boundary

No MIDI routing, source ownership, BLE transport, USB enumeration, or controller semantics were modified. Existing source-specific ownership logic and its tests remain under the MIDI workstream's ownership. Physical USB enumeration, simultaneous USB/BLE note handling, BLE disconnect cleanup and hardware reconnection remain NOT-RUN in this firmware work.

## 7. Remaining risks and dependencies

1. Physical FM-1 acceptance — NOT-RUN. Host and package workflows cannot establish real USB enumeration, BLE advertising/discovery, display behaviour, physical controls, audio quality or persistence on the device.
2. BLE UI state — OPEN. The current Bluetooth screen distinguishes STARTING, CONNECTING, CONNECTED, OFF and FAILED, but has no separately explicit ADVERTISING label; timeout/reconnect UI behaviour has not been demonstrated on hardware.
3. Sequencer exact parity — PARTIAL. All canonical patterns are structurally checked and generated, but only ten song patterns have explicit exact note/gate/accent fixture arrays in the C harness.
4. Factory/user persistence — HOST-ONLY. Migration and storage harnesses do not prove physical flash persistence.
5. DAW/MIDI integration — OUT OF SCOPE. No MIDI semantics were changed; end-to-end DAW/GarageBand acceptance remains a separate workstream.
6. Flash/release authorization — NOT GRANTED. PR #239 remains Draft/HOLD and must be reviewed by the Control Room.

## 8. Conclusion

This branch is a recovery proposal, not a flash-ready approval. The BPM-focus source correction is implemented and regression coverage has been expanded. Factory bank content and indices remain unchanged. The firmware may be presented for a new flash assessment only after the final exact-HEAD host, persistence, target-package and FM1Kit audit results are all PASS and the Control Room accepts the remaining physical-hardware evidence plan.

Final decision: NOT APPROVED FOR FLASH.

## 9. Exact-head validation results and package evidence

### Firmware source/test HEAD

The firmware and host-test changes were validated at:

- Source/test HEAD: 2f18b684180061acfd9c7623ddfb460297a7f650
- PR base / audit baseline: ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d
- Host release-gate log reported the exact checked-out HEAD as 2f18b684180061acfd9c7623ddfb460297a7f650 and ended with GATE: PASS.

The later commits d72519d8ee4c4cc4a9cd701a52a3ef0804f7d05b and 495df2983c6f0b8b25f92c1e0e48528f058ce962 update only workflow path/branch triggers. Commit 3fa391a6d81f5758563498f7d4c9541ccec33660 adds this report. No firmware source or host test content changed after 2f18b684180061acfd9c7623ddfb460297a7f650. The report-only final commit was not itself a firmware rebuild.

### Workflow evidence

| Workflow | Run number / run ID | Tested HEAD | Result | Relevant job |
|---|---:|---|---|---|
| M55 FM-1 host validation (push) | 2298 / 53262670908 | 2f18b684180061acfd9c7623ddfb460297a7f650 | PASS | host, job 164945011821 |
| M55 user-patch persistence harness | 395 / 53262674576 | 2f18b684180061acfd9c7623ddfb460297a7f650 | PASS | persistence, job 164945023225; fm1-base-storage, job 164945022697 |
| M55 FM-1 target package | 628 / 53262674557 | 2f18b684180061acfd9c7623ddfb460297a7f650 | PASS (target build + FM1Kit static package/recovery audit) | target, job 164945022705; package audit, job 164945199893 |
| M55 FM-1 host validation (PR integration) | 2299 / 53262674556 | 2f18b684180061acfd9c7623ddfb460297a7f650 | PASS | host, job 164945022587 |

Host run 2298 log evidence:
- factory generator: “generated 35 factory patches” and “generated 36 factory aux states”;
- factory harness: all 35 factory patches named, retrievable and rendered non-zero audio; INIT auxiliary record separate;
- settings migration harness: PASS for v1→v3 and v2→v3 including INIT and user slots;
- firmware acceptance script completed with no failed expectations;
- release gate ended with GATE: PASS.

The persistence workflow passed both the persistence job and the pinned fm1-base storage job.

### Package identity and checksum

Target run 628 produced the package artifact for the tested source HEAD:
- Package: m55pocket.fwsc
- Firmware app version contract: APP_VERSION_CODE 105 / APP_VERSION_LABEL v1.05
- SHA-256: 3068cfd2d63de62634aded61eb11dff85e891450895cbeb9f2d7d55fe816c5df
- Artifact: M55-Pocket-FM1-dev-package, artifact ID 18450803868
- Artifact ZIP SHA-256: fd1ed683a8affaada29e34657a8784f838c8485f78cf4e6e1a681c462a252ef3

The package SHA-256 was read from the workflow's M55-Pocket-SHA256SUMS.txt and independently recomputed from the extracted m55pocket.fwsc; the values matched.

FM1Kit audit artifact 18451118338 (M55-Pocket-FM1-package-audit) reports passes=true and worst=note. Identity, chip-key encryption/checksums, dual flash-chip support, saved-data layout, install paths and recovery boundary all report pass. The sole note concerns installing other firmwares with Felucca's fixed update check; it is not a failed package check.

The generated firmware.json identifies id m55pocket and name M55 Pocket but contains no explicit version field. No missing version metadata was invented or added. The app version remains evidenced by app.h and the host version assertion.

### Status interpretation

Host and persistence workflows are PASS on the exact firmware/test HEAD. The PI32v2 target build, package creation and FM1Kit static package/recovery audit are PASS on that HEAD. The FM1Kit audit JSON reports passes=true; its only non-pass item is an informational note in the “leaving” topic, not a blocking finding. Physical FM-1 validation remains NOT-RUN.

### Report revision identity

The report was added and extended in commits 3fa391a6d81f5758563498f7d4c9541ccec33660 and c8f287049d25fd355b2744df1f3f12028e1c0bae, followed by this report-only revision. The firmware and host-test source/test HEAD remains 2f18b684180061acfd9c7623ddfb460297a7f650; subsequent changes are workflow-trigger/report documentation only.

### Workflow-configuration revalidation

After the workflow trigger changes, the updated workflows were also run at workflow-config HEAD 495df2983c6f0b8b25f92c1e0e48528f058ce962. Firmware and host-test source remained unchanged from the tested source/test HEAD above.

- M55 FM-1 host validation run 2301 / 53262710769: PASS.
- M55 FM-1 target package run 629 / 53262710808: PASS; target job and FM1Kit static package/recovery audit both PASS.
- The package artifact from run 629 (artifact 18451332120) independently reports the same m55pocket.fwsc SHA-256: 3068cfd2d63de62634aded61eb11dff85e891450895cbeb9f2d7d55fe816c5df.

This validates the final workflow trigger configuration as well as the firmware source/test HEAD. Report-only commits after workflow-config HEAD do not alter firmware, tests or workflow definitions.


## 10. Control Room review response — CR-DEC-M55-FW-001

**Decision checked:** `CR-DEC-M55-FW-001`, posted 2027-01-02 07:27 UTC in PR #243 comment 8301759991 and indexed by issue #245 comment 8301767793.

**Disposition:** PR #243 is accepted only as a separate recovery candidate for review. It is not accepted for integration or flash. PR #239 remains the primary candidate, Draft/HOLD and unchanged at `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`.

### 10.1 Branch ancestry and changed-file review

Current recovery HEAD at the time of this review: `c54fa09e62245274eee2015dfc8d89b8dc2e9336`.

GitHub compare of base `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d` to recovery HEAD reports:
- `ahead_by = 16`, `behind_by = 0`;
- merge base is exactly the PR #239 baseline;
- five changed files only:
  - `.github/workflows/m55-fm1-host.yml` (+1);
  - `.github/workflows/m55-fm1-target-build.yml` (+2);
  - `docs/audits/PR239_RECOVERY_PREFLASH_2027-01-02.md` (+225 at comparison time);
  - `firmware/app/app.c` (+4);
  - `firmware/app/tests/basic.txt` (+70).
- No changed factory JSON, generated factory table, bank-index, settings schema, MIDI routing, source ownership or licence files were reported.

The full PR diff is limited to the two lifecycle reset statements, the host acceptance additions, workflow trigger configuration and this audit report. PR #239's branch/head remains unchanged.

### 10.2 Lifecycle source review

Source review at recovery HEAD confirms:
- `select_preset()` clears `seq_bpm_focus` only after a successful patch selection and preset-index commit. A rejected patch queue operation returns before the focus/preset state is committed.
- `home_short_action()` clears `seq_bpm_focus` while leaving the sequencer view and returning HOME.
- Existing SEQ exit and SEL exit paths clear BPM focus.
- Existing sequencer-kind transition code clears BPM focus when the Pattern/960 selection changes.

The host acceptance script exercises Pattern BPM focus, K1 BPM range 30–300, SEL exit and K1 return to step-note editing; it exercises preset change and HOME while focus is active; it checks SEQ exit/re-entry; and it selects/runs Moog 960 afterward. The existing 960 tests also retain clock-range and patch-scoped clock assertions.

**Explicit limitation:** the normal UI state machine exposes sequencer-kind selection on the SEQ chooser page and BPM focus on the Pattern page. It does not expose a reachable interaction in which BPM focus is active at the instant of a Pattern↔960 type change. Therefore:
- reset on type transition: source-reviewed;
- direct runtime interaction with focus active during type transition: **NOT-RUN / NOT-REACHABLE THROUGH CURRENT UI**.
No new test seam or production state hook was introduced to simulate an impossible UI state.

### 10.3 Exact-head workflow evidence

The earlier handoff cited tests from source HEAD `2f18b684180061acfd9c7623ddfb460297a7f650`; those older runs are not used to satisfy this decision's exact-current-head requirement.

Newly inspected Actions evidence:

| Workflow | Run | GitHub head SHA | Actual checkout identity | Result |
|---|---:|---|---|---|
| M55 FM-1 host validation (push) | 2314 / `53263079260` | `c54fa09e62245274eee2015dfc8d89b8dc2e9336` | Recovery branch HEAD `c54fa09e62245274eee2015dfc8d89b8dc2e9336` | **PASS** |
| M55 user-patch persistence harness | 403 / `53263082701` | `c54fa09e62245274eee2015dfc8d89b8dc2e9336` | PR merge checkout `52770c481cf834aa940d285dc8add5445313eefa` | **PASS** |
| M55 FM-1 host validation (PR) | 2315 / `53263082708` | `c54fa09e62245274eee2015dfc8d89b8dc2e9336` | PR merge checkout `52770c481cf834aa940d285dc8add5445313eefa` | **PASS** |
| M55 FM-1 target package + FM1Kit audit | 636 / `53263082750` | `c54fa09e62245274eee2015dfc8d89b8dc2e9336` | PR merge checkout `52770c481cf834aa940d285dc8add5445313eefa` | **PASS / PASS** |

The exact-head push host run completed the full host job, including the firmware acceptance script and release gate; its log ends `GATE: PASS`. It includes the BPM focus assertions and all 35 factory patch render checks.

The persistence and target workflows are reported by GitHub against PR head SHA `c54fa09...`, but their job logs explicitly show checkout of synthetic PR merge commit `52770c48...`. They are therefore recorded as PR-merge validation, not mislabelled as a direct checkout of the branch commit. The merge commit has PR #239 baseline and recovery head as its parents. This distinction is retained in the table.

Target run 636 produced artifact `18451447059`. The target job completed successfully; FM1Kit static package/recovery audit completed successfully and reported:
- `passes: true`;
- `worst: note` (informational note, not a failed audit);
- FWSC SHA-256 `3068cfd2d63de62634aded61eb11dff85e891450895cbeb9f2d7d55fe816c5df`.

This remains a development/test package identity. It is not release approval or physical-device evidence.

### 10.4 Remaining acceptance boundary

- Host validation at exact recovery branch HEAD `c54fa09...`: **PASS**.
- Persistence and target/FМ1Kit PR checks: **PASS**, with actual job checkout SHA disclosed above.
- Direct active-focus-at-type-switch UI test: **NOT-RUN / NOT-REACHABLE THROUGH CURRENT UI**; source reset is present.
- Physical USB/BLE, enumeration, pairing/timeout/reconnect, endpoint identity, note ownership on hardware, physical panel legend, audio, CPU/XRUN and physical persistence: **NOT-RUN / NOT-OBSERVED**.
- Physical flash authorization: **NOT GRANTED**.
- Merge, release and deployment: **NOT AUTHORIZED**.

**Conclusion under CR-DEC-M55-FW-001:** the exact recovery-head host evidence gap is closed for `c54fa09...`; PR #243 remains a review candidate only. The direct type-transition interaction limitation and all physical acceptance gates remain open. No source, patch-bank, MIDI, licence or PR #239 changes were made during this review.


## 11. Exact documentation-HEAD workflow reconciliation — 2027-01-02

This section supersedes the earlier provisional statement that the report-only HEAD `2cb58ff37c2302cb60b3585a1f16cf64e706349e` had no workflow evidence. The push-triggered host run was found and its raw job log inspected.

### Exact branch-head evidence

- Branch HEAD at time of this check: `2cb58ff37c2302cb60b3585a1f16cf64e706349e`.
- Host push run 2316 / `53266761205`: **PASS**. GitHub run metadata identifies the exact head SHA. Job `164957887413` checked out the branch commit; the log ends with `HEAD 2cb58ff37c2302cb60b3585a1f16cf64e706349e` and `GATE: PASS`.
- Host PR run 2317 / `53266764919`: **PASS**, but actual checkout was synthetic merge commit `19f75ab750645839fef71325913be5b66f75da92`; not direct branch-commit evidence.
- Target run 637 / `53266764875`: target package job **PASS** and FM1Kit static package/recovery audit **PASS**, but both jobs checked out the same synthetic PR merge commit `19f75ab750645839fef71325913be5b66f75da92`.
- FM1Kit report: `passes=true`, `worst=note`; audited FWSC SHA-256 `3068cfd2d63de62634aded61eb11dff85e891450895cbeb9f2d7d55fe816c5df`.
- Target artifacts: development package `18453251133`; FM1Kit audit `18453675788`. Development-package ZIP SHA-256 `0f27a7bbbc4a6cb40730b654444b5771686ce9b786aaa087b66a5e3f515cff28`.
- Persistence workflow at exact branch HEAD `2cb58ff...`: **NOT-RUN**. No persistence PASS is claimed for this SHA.

### Corrected interpretation

The exact documentation HEAD `2cb58ff...` has **host push validation PASS**. The target build and FM1Kit audit are successful on the PR merge checkout only; they must not be described as direct branch-head checkouts. Persistence remains NOT-RUN on this exact SHA.

The direct Pattern↔960 transition with BPM focus simultaneously active remains **NOT-RUN / NOT-REACHABLE THROUGH CURRENT UI**. Physical FM-1 acceptance remains **NOT-RUN / NOT-OBSERVED**. No merge, integration, flash, release or deployment is authorized.

This evidence correction does not change the Control Room disposition: PR #243 remains Draft/review-only; PR #239 remains Draft/HOLD and unchanged.


## 12. Owner-required version increment — v1.06 recovery build

Control Room decision `CR-DEC-M55-FW-002` (PR #243 comment 8307295231) requires every new firmware build to increment the on-device version. PR #239 remains the v1.05 baseline; the separate recovery candidate PR #243 is now explicitly v1.06.

Version changes on this branch:
- `firmware/app/app.h`: `APP_VERSION_CODE 106u`, `APP_VERSION_LABEL "v1.06"`.
- `firmware/app/tests/basic.txt`: `expect firmware_version 106`.
- No licence, owner metadata, factory patch, persistent bank, MIDI transport or WebPlayer file is changed.

The earlier v1.05 package checksum and workflow records in Sections 9–11 are retained as historical evidence only. They are not the v1.06 package identity and must not be reused.

Required final validation after this version bump:
- host validation on final exact branch HEAD;
- user-patch persistence workflow, with actual checked-out SHA disclosed;
- target package and FM1Kit static package/recovery audit on the final candidate;
- independently recomputed SHA-256 of the actual final `m55pocket.fwsc` artifact.

Results are pending until the workflows complete and their job logs/artifacts are inspected. Physical FM-1 acceptance remains NOT-RUN / NOT-OBSERVED. Direct Pattern↔960 transition with BPM focus simultaneously active remains NOT-RUN / NOT-REACHABLE THROUGH CURRENT UI. No merge, flash, release or deployment is authorized.


### Exact-branch workflow trigger coverage

To satisfy the exact-candidate-HEAD evidence requirement without relying on synthetic PR merge checkouts, the existing target and persistence workflows now include this recovery branch in their push branch filters. The persistence workflow also includes the version contract header and this audit report in its push/PR path filters. The target workflow includes the audit report in its push path filter. These are trigger-only changes; build commands, compiler flags, package contents and persistence test logic are unchanged.

The version-bump commit `228d0edb1c49a2e354241eb8aceafb75addbfcc5` is an intermediate v1.06 code commit. The final validation target is the next commit containing the workflow-trigger adjustments and this report update. Actual run results must be tied to that final commit and verified from checkout logs.
