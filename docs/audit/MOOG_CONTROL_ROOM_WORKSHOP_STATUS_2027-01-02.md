# Moog Control Room — workshop status snapshot (2027-01-02)

Snapshot captured from GitHub on 2027-01-02, approximately 05:51 UTC. This is a coordination snapshot, not an integration or release approval.

## Mandatory workshop-to-Control-Room handoff

Every project/workshop chat must leave a durable note in its owning repository whenever it makes a material finding, decision, code/data change, test run, or scope change. The note must include:
- owning repository and workstream;
- exact branch and full HEAD commit SHA;
- PR/issue references and current base branch/SHA where relevant;
- what was inspected, changed, decided, and why;
- tests actually run, exact tested commit, environment and result;
- tests not run or not triggered (mark **NOT-RUN**, never PASS);
- open risks, dependencies and next action;
- a direct link to the Moog Control Room status record and an explicit instruction to bring the result back to the Control Room.

The user must be able to return to the Control Room and check the cross-workstream status. The Control Room must independently verify the reported branch/HEAD and evidence before updating status. Missing handoff is an open coordination item. This is a reporting rule, not permission to merge, flash, release, deploy, delete branches or change licences.

## 1. M55 firmware / FM-1 workshop

### Main integration candidate — PR #196
- Branch: `claude/m55-integration-2026-12-31`
- HEAD: `0999e0b237d13ad830b0a8010e521c76c5210896`
- Base: `integration/m55-audit-pr191-2026-12-30` at `78bdacb8d8a56e99fa5f5ef50b8a7cbc28746aec`
- Draft/open; 225 commits, 68 changed files; mergeable flag true (not an approval).
- Exact HEAD workflow evidence observed: M55 FM-1 host validation SUCCESS; user-patch persistence harness SUCCESS.
- Workstream: HOME/INIT, 32 factory patches, 8 user slots, SELECT cursor and integrated firmware candidate. Physical FM-1 acceptance remains separate.

### Factory bank / settings migration — PR #229
- Branch: `feat/m55-factory-bank-35-2027-01-02`
- HEAD: `b90826b2ea8fb7547352fb0fba5857e6b8c4c46c`
- Base: `feature/m55-patch-matrix-phase1-2027-01-02` at `d486be09f8c4175ca8187901fc26bea29941cacf`
- Draft/open; 44 commits, 24 changed files.
- Exact HEAD workflows observed: host validation SUCCESS, user-patch persistence SUCCESS, FM-1 target package SUCCESS.
- Workstream: 35 factory patches and settings v3 migration, with INIT and user-slot index migration.
- This is build/CI evidence, not physical hardware acceptance or approval to flash.

### Bluetooth pairing gesture — PR #223
- Branch: `firmware/home-ble-pairing-2027-01-02`
- HEAD: `a1cec6a5f23fd774b2dc05acdf769a632f12ed42`
- Base: `claude/m55-integration-2026-12-31` at `0999e0b237d13ad830b0a8010e521c76c5210896`
- Draft/open; 5 commits, 4 changed files.
- Exact HEAD workflows observed: host validation SUCCESS, host validation SUCCESS (second workflow), persistence harness SUCCESS, target package SUCCESS.
- Requirement: HOME long press must enter actual Bluetooth connection-ready state; preserve short press and MIDI/USB safety. Physical discovery/connection remains owner hardware test.

### Patch Matrix route coverage — PRs #235/#236 and related audits
- PR #236 branch: `audit/m55-ext-cv-vco-route-tests-2027-01-02`
- HEAD: `48db4a36076549101186aae89883e2f35009f454`
- Base: `audit/m55-sync-render-tests-2027-01-02` at `cbc148fef3066147efb941fed27e6dd16420266c`
- Draft/open; 3 commits, 2 files. Exact HEAD M55 FM-1 host validation workflow is **FAIL**. Failure cause not established in this snapshot; investigate before treating route coverage as accepted.
- PR #236 covers 12 EXT1/EXT2 → VCO pitch/PWM route tuples only; it does not close the remaining route inventory or Matrix UI/transactional gates.
- PR #235 separately covers dedicated Patch Matrix VCO SYNC routes. PRs #218/#216 are read-only Matrix navigation and design. Phase 2 editing remains gated by route evidence.

### Patch authoring / validator framework — PR #230
- Branch: `feat/m55-patch-framework-tier-p-2027-01-02`
- Current HEAD: `a70bbce13783e426b12ab8bcef665de91ff50eda`
- Base: `feat/m55-song-patches-2027-01-02` at `7fde1ec085a2a46f3958b2bd793bfc501dc2527a`
- Draft/open; 152 commits, 53 changed files.
- PR description reports run #85 PASS on earlier commit `33f56a3b1a64c19101ee665e1e5a2d912be00862`: 33/33 candidates valid, 33 regression checks, 9 WebPlayer transport tests and native preflight. PR description says current HEAD adds documentation/status only after that tested tree. No workflow run was returned for current HEAD in the queried pull_request event.
- Workstream: Tier P candidate validation, 33 source-led song candidates, provenance and arrangement maps. Candidates remain unassigned and are not factory-promoted. Structural validation is not musical fidelity, firmware compatibility or physical audition.
- The preflight scope caveat remains: wrapper does not yet invoke every broader typed-cable/editor/sanitizer/filter/voice-steal test in the owner procedure.

Other patch/song PRs currently active include #221 (pattern corrections), #222 (shared patch data), #224 (WebPlayer song bank), #227/#228 (framework/candidate docs), #232 (Sweet Dreams riff) and #234 (song-patch fit audit). These are separate stacked changes, not automatically part of the firmware bank.

## 2. M55 WebPlayer workshop

- PR #195 branch `feature/webplayer-expanded-editor-2026-12-31`, HEAD `6c0468c15c49b4891880b33ec57651e744030577`, base `claude/m55-integration-2026-12-31` at `809a2d51ca7f136cd752dd11cebcdc84f0b4504c`. Draft/open; mergeable=false. Exact HEAD host validation workflows returned SUCCESS. Scope: 32-patch bank, 8 user slots and expanded patch editor.
- PR #213 branch `webplayer/fm1-m55-controller-profile-2027-01-02`, HEAD `7cbf8d4c2aae6106754fcfd1995f1d5e3b858ca6`. Draft/open; no pull_request workflow run returned for queried exact HEAD.
- PR #215 branch `webplayer/m55-controller-visual-2027-01-02`, HEAD `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`. Draft/open; no pull_request workflow run returned for queried exact HEAD.
- PR #233 branch `webplayer/m55-sequencer-bpm-ux-2027-01-02`, HEAD `0cf47e8653a13689585c29510e5ec24bea2e9151`, stacked on #213. Adds Pattern-only BPM focus, K1 → seq.bpm, SEL exits focus and returns K1 to step-note control; 960 clock-Hz remains separate. Browser tests/exact-head CI are pending per PR description.
- PR #224 branch `webplayer/song-patterns-2027-01-02`, HEAD `7b420a4b109b398c73fa014fd915be2e163e12e7`, stacked on #215. Adds three song patches and expands bank to 35.
- PR #214 connection controls/event log, #210 input gap audit and #207 iOS HUD fallback are adjacent WebPlayer work.
- WebPlayer remains its own branch/workstream; do not infer firmware parity or physical FM-1 MIDI control from browser UI tests.

## 3. M55 MIDI controller / RemoteFM1 / DAW-AUv3 workshop

- M55 controller profile/runtime work is in WebPlayer PRs #213/#215/#217; Bluetooth connection gesture is firmware PR #223.
- PR #197 is documentation-only interoperability audit:
  - Branch `docs/moog-remotefm1-interop-audit-2026-12-31`
  - HEAD `d0508f8ff14e955d7a77347a4271d8ddfb14bb6f`
  - Base WebPlayer #195 branch `feature/webplayer-expanded-editor-2026-12-31` at `37e4053ffcde08fbe3a65f098502de171ed024c1`.
  - It separates stock FM-1 MIDI, RemoteFM1 panel protocol, WebPlayer adapters, core glue and audio paths. External RemoteFM1 iOS AUv3 is a reuse candidate, not an accepted M55 implementation.
- No completed M55 AUv3 instrument/core or GarageBand physical acceptance is established. Keep AUv3 instrument (MIDI in/audio out) distinct from AUv3 effect (host audio in/processed audio out). No WebPlayer-in-AUv3 claim.

## 4. FM1UNE workshop (separate product)

- PR #77 native MIDI host/router/disconnect resync:
  - Branch `fix/midi-router-disconnect-resync-2027-01-02`
  - HEAD `d6187db9481a4584629780b17a5e237f03459dbb`, base main `5234384030888fe8ec7c127a6da5972d382341a0`.
  - Draft/open; exact HEAD: WebPlayer CI SUCCESS, WebPlayer checks SUCCESS, CodeQL SUCCESS, isolated target bring-up SUCCESS, **Native iOS Host FAIL**.
- PR #78 parameter registry/CC semantics:
  - Branch `audit/parameter-registry-source-2027-01-02`
  - HEAD `ee0d1620071d2a386b037b17da2690dccecb0090`, base main `5234384030888fe8ec7c127a6da5972d382341a0`.
  - Draft/open; queried exact HEAD workflows: CodeQL, WebPlayer CI, isolated target bring-up and WebPlayer checks SUCCESS. This does not prove physical MIDI mapping.
- PR #70 firmware MIDI router/pitch profiles: branch `integrate/fm1-firmware-midi-channel-ownership-2027-01-01`, HEAD `780173316404025a96f24963f154a22ee6f7030d`.
- PR #68 native iOS CoreMIDI host: branch `integrate/fm1-ios-native-host-2027-01-01`, HEAD `25d2faf9fe559e96bfd7b63603d2392dc46b7227`.
- Product remains separate from M55. Do not copy M55 patch schema, DSP or runtime MIDI profile into FM1UNE.

## 5. FM-1 InterSpecs workshop (generic contracts only)

- PR #19 central validation hub:
  - Branch `draft/central-validation-hub`
  - HEAD `3aab0bedafbc1654dafcbfc1107b39efd34576f3`
  - Base `docs/standard-midi-host-compatibility-2026-12-26` at `77bd48adaaafa49b9297bcdd23a53f3ace1da1a6`
  - Exact HEAD validation-vector workflow SUCCESS.
- PR #18 standard MIDI host compatibility/transport boundary: branch `docs/standard-midi-host-compatibility-2026-12-26`, HEAD `77bd48adaaafa49b9297bcdd23a53f3ace1da1a6`.
- PR #16 Android BLE-MIDI peer: branch `integration/pr13-plus-android-peer-2026-12-26`, HEAD `91808240fbe3be46319f19e40ae65e97d8aaff55`.
- PR #21 Moog-first Remote Controller/AUv3 audit: branch `audit/moog-remote-controller-auv3-2026-12-31`, HEAD `326a38e3d7e5f37d4c2e4ed89882185a7fb6c3ba`, base #19 branch `draft/central-validation-hub` at `cb20a93f2fad510405ce7e3ae9c1aa358a34c227`.
- InterSpecs owns reusable validation/transport contracts, not M55/FM1UNE/Roland product runtime. Cross-project PR ancestry must be reconciled before calling any branch canonical.

## 6. Roland S-760 workshop (separate project)

- PR #41 CD-ROM WAV bank import and isolated patch playback:
  - Branch `work/s760-cdrom-bank-import-ux-2027-01-01`
  - HEAD `ad9d7bc497dd775bd58e0f34aef9ef217215c05d`
  - Base `work/s760-physical-function-keys-2026-12-31` at `1c65918671482b414d524675045caf0b0c22e5ff`.
  - Draft/open; exact HEAD S-760 full host validation SUCCESS.
  - 562 WAV assets extracted and indexed by Sample identity; source ZIP/ISO and generated WAV archive hashes are recorded in the PR. iPhone single-WAV audition is confirmed, but manual iPhone audition of a known CD-ROM Patch with the extracted bank remains required.
- PR #45 raw Partial SMT component parameter decoder:
  - Branch `work/s760-partial-smt-parameter-decoder-2027-01-01`
  - HEAD `75f9fd35805415f4ef1a6f6966a4efc40d5f5a48`
  - Base PR #43 evidence branch `docs/s760-smt-semantics-evidence-2027-01-01` at `24e99540e5d0ec8925785d76c8e0a0374a2f2d75`.
  - 11/11 synthetic decoder tests passed on recorded workflow run; no physical sampler acceptance.
- PR #43 documents SMT semantics from the Roland manual. PR #38 fixes standalone WAV audition; no exact-head workflow was returned in this snapshot. PR #39 adds iOS Web Audio diagnostics.
- The player still resolves the first non-empty SMT slot only; multi-slot/stereo interpretation remains evidence-gated. No firmware flash or physical sampler playback acceptance.

## Control Room follow-up queue

1. Investigate the exact-head failure on M55 PR #236 and FM1UNE PR #77 Native iOS Host; record root cause and retest SHA.
2. Confirm whether the #230 Tier P run-85 code tree is unchanged on current HEAD; ensure CI is actually triggered on the candidate branch and mark current-head evidence separately.
3. Track #196/#229 firmware ancestry and integration without merging; #229 target-package PASS is not flash acceptance.
4. Keep #213/#215/#233 WebPlayer branch ancestry and browser test status explicit; do not infer physical MIDI control.
5. Keep M55 AUv3/GarageBand as an unproven separate DAW workstream; PR #197 is audit documentation, not implementation.
6. Ensure each workshop appends its own handoff note with exact branch/HEAD, test evidence, open points and this Control Room link.
7. Refresh this snapshot whenever a material branch/HEAD/status changes.

## Governance

No merge, flash, release, deployment, branch deletion, product-code change or licence change is authorized by this snapshot. All statuses are tied to the exact commit SHA stated above. A workflow not returned for a queried exact HEAD is **NOT-OBSERVED** in this snapshot, not a PASS and not proof that no workflow exists.


## 7. Control Room supervision update — 2027-01-02, 06:26 UTC

### M55 Pocket v1.05 integrated candidate — PR #239

- Branch: `firmware/m55-next-2027-01-02`
- Exact HEAD: `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`
- Base: `feature/m55-patch-matrix-phase1-2027-01-02` at `d486be09f8c4175ca8187901fc26bea29941cacf`
- PR remains Draft/open; mergeable flag true is not acceptance.
- Exact-head host validation run `53258819678`: PASS.
- Exact-head FM-1 host validation run `53258819706`: PASS; log includes `firmware_version == 105`, Pattern BPM focus/exit and 30–300 bounds, HOME gesture tests, 35 factory patch rendering, and `GATE: PASS`.
- Exact-head user-patch/settings persistence run `53258819658`: PASS.
- Exact-head target package run `53258819655`: PASS. Both target build and FM1Kit static package/recovery audit jobs completed successfully.
- Exact-head artifact `18449283683` downloaded and independently verified:
  - ZIP SHA-256: `c9b10faf34f0722dfc51ca3c4dd753066fef90ae097fda46dc06163cd1594f52`
  - FWSC: 617,092 bytes
  - FWSC SHA-256: `54c518a8d0f3759f7ca7fd20954c5ee8d416ca0b36afdf3928332d44987788e6`
  - Embedded `M55-Pocket-SHA256SUMS.txt` matches the independently calculated FWSC digest.
- FM1Kit audit artifact `18450326753` has archive SHA-256 `ae48ac828aca7fd9c471c05e2f7698a0b8688fe1399a94010427e7a420f902e5`; report records PASS for FM-1_1200 identity, chip key, both supported flash chips, saved-data layout, install/leave paths and recovery boundary. It reports one informational NOTE, not a failing item.
- The firmware target log warns that `firmware/app/fm1.toml` lacks author, licence, install, repo and screenshot metadata and says a release build refuses this metadata state. The artifact is therefore a successful development/test package, not yet a release-ready package. Licence metadata must not be invented or changed without owner approval.
- Physical L4 remains NOT-RUN: no owner-confirmed flash/boot, physical USB/BLE MIDI enumeration and bidirectional traffic, or physical sequencer BPM ergonomics. Retain the user's FM-1 MIDI-device visibility requirement as a required regression gate.
- No merge, flash or release authorization.

### Sequencer BPM evidence — PR #231 and PR #233

- User-provided research-workshop commit `26355ef2b67a8f3a35705b1614891b7c4de286d5` is in `moog55`, PR #231, branch `firmware/m55-sequencer-bpm-ux-2027-01-02`. It adds exact-head CI evidence to `firmware/docs/SEQUENCER_BPM_UX_AUDIT_2027-01-02.md`.
- PR #231 exact HEAD host and persistence workflows both PASS. The firmware BPM change is also ported into PR #239; PR #239's own host validation explicitly tests BPM focus, adjustment, clamping and exit. This is a port, not direct ancestry: comparing PR #231 HEAD with PR #239 HEAD shows divergent branches from common ancestor `0999e0b237d13ad830b0a8010e521c76c5210896`.
- WebPlayer PR #233 exact tested head `8ec52aee40c0067433cb5ddcc54f79961c898411`, run `53258320173`, passed the browser suite and BPM focus interaction. Physical key legends and FM-1 behaviour remain owner acceptance.

### Patch Matrix route coverage — PR #236

- Current HEAD `786f38c95835e58704d8e7e46fd1e593a40fc0f7`.
- Exact-head host validation run `53257125260`: PASS after correcting a fixture that attached the cable to the baseline object rather than the routed patch object. Test assertions were not weakened.
- Scope remains 12 EXT1/EXT2 → VCO pitch/PWM route tuples only; this does not certify every Matrix route or physical UI.

### Semantic patch diagnostics — PR #237

- Current HEAD observed: `74abe4b73c58dd622b6430955b4c67f13d79c2ba`.
- Earlier exact-head workflow passed at `6ca714b8d8a83387afd4f4f80a73a0c46cc2e3e9`; no workflow was returned for the newer HEAD in the queried pull_request event. Current-head evidence is **NOT-OBSERVED**, not PASS.
- Semantic diagnostics are warnings, not automatic patch repairs. No patch data is changed by the diagnostic layer.

### Factory bank / settings — PR #229

- Current HEAD observed: `e24b5e55c6b057d8528dfe5b5b6d16b139fd7f0e`.
- Exact-head host validation run `53258883177`, persistence run `53258883152`, FM-1 host run `53258883193`, and target package run `53258883142`: all PASS.
- PR #239 and PR #229 are not a simple fast-forward relationship; compare reports divergent histories from common ancestor `90f213c2be31434c4c985792b1a4289a3b6e8ce5` (PR #239 ahead 14 / behind 1 relative to PR #229 head). Do not merge either branch mechanically. PR #239's exact-head tests do confirm 35 factory patches and settings persistence on its own integrated tree.

### Current firmware decision

PR #239 is the leading v1.05 **development candidate** with strong exact-head host, persistence, target-build, SHA-256 and FM1Kit static recovery evidence. It is not release-ready until required firmware metadata is resolved, and not hardware-accepted until the owner completes L4 physical tests. Keep PR Draft/HOLD. The detailed exact-head supervision findings and package hash were also posted on PR #239: https://github.com/d5vnphr62h-lang/moog55/pull/239#issuecomment-8300753745.


## 8. Proposed ADR — M55 Validator Framework (2027-01-02, Control Room review)

- Source: Patch Workshop proposal, “ADR-XXX — M55 Validator Framework als releasekritische kernvoorziening”.
- Control Room disposition: **ACCEPT IN PRINCIPLE as an architecture priority in development; NOT YET ACCEPTED as a normative schema contract or mandatory main/release gate.**
- Recorded review: `docs/adr/ADR-PROPOSED-M55-VALIDATOR-FRAMEWORK-2027-01-02.md`, commit `b11979c4f19c8c2d88927e0bfb8e192397c33cbf`.
- PR #237 review comment: https://github.com/d5vnphr62h-lang/moog55/pull/237#issuecomment-8300783110

### Verified contract corrections
- Actual patch fields are `schema/id/name/index/origin/play/modules/params/cables/fx/macros/seq/arp/s960`; do not impose unverified `schemaVersion`, `patchName`, `engine` or `sceneChain` fields.
- `macros` contains four parameter-ID strings, not four numeric values.
- 15-character LCD name limit confirmed in `web/model.js`.
- Maximum 12 cables confirmed by `engine-c/m55_dsp.h`.
- Current patterns are `seq.patterns`, 16 × 16; model note range 24–96; gate/accent are numeric 0..1 in Tier P validation, not binary-only gate.
- Moog 960 representation is 3 × 8 with stage enum 0..2; the #237 schema correction matches WebPlayer runtime, but firmware parity remains unproven.

### Gaps before normative acceptance
- PR #237 currently has Tier P shape + WebPlayer model validation and INFO/WARNING semantic diagnostics, not the complete stable ERROR/WARN/INFO contract.
- Firmware patch-load/parameter parity and audio parity are separate missing evidence.
- `tests/run_all.sh` invokes legacy `tools/build_patches.js`, not `tools/m55-patch.js`; the new validator is not yet a mandatory release gate.
- No exact-head workflow run was returned for PR #237 HEAD `74abe4b73c58dd622b6430955b4c67f13d79c2ba` in the queried commit-run evidence. Status: NOT-OBSERVED.
- PR #237 covers 33 candidates + 13 canonical source records, not the 10 additional candidates in #228 or two in #232. PR #228/#232 branches are divergent from #237 ancestry; their candidate files are not included in #237's current test tree.

### Required next steps
1. Keep #237 Draft; obtain exact-head CI evidence and ensure the workflow can validate PR updates and the eventual release path.
2. Integrate #228/#232 candidate files into a shared test corpus or deliberate stacked validation branch, with complete stable-ID/count assertions.
3. Define versioned diagnostics, exit semantics, paths and severity policy.
4. Add explicit JS/C patch-load parity fixtures, distinct from DSP numerical parity.
5. Wire the validator into the actual release gate and prove ERROR exit propagation.
6. Keep C validator research isolated until crash/abort root causes and regressions are documented; do not weaken assertions.

No code, patch data, factory bank, firmware, or release workflow was changed by this ADR review. No merge, flash, release or licence change is authorized.


## Control Room action plan — 2027-01-02

The integrated ownership and remediation decision is recorded in [MOOG_CONTROL_ROOM_ACTION_PLAN_2027-01-02.md](MOOG_CONTROL_ROOM_ACTION_PLAN_2027-01-02.md) on branch `audit/control-room-action-plan-2027-01-02`.

Key dispositions:
- PR #239 remains Draft/HOLD and NOT APPROVED FOR FLASH; repair and further tests must use separate branches.
- Firmware owns BPM-focus lifecycle, firmware state transitions and target package.
- MIDI owns USB/BLE transport, enumeration, source-scoped note ownership and controller acceptance.
- WebPlayer owns browser runtime and parity evidence only.
- Patchframework owns schema/semantic validation and full 35-patch validation.
- Native C11 validator/SPSC remains M55 firmware architecture work; host evidence does not establish FM-1 target lock-free or real-time suitability.
- RemoteFM1/AUv3 is an M55 core/package integration route, not a standalone DAW build. Keep `.rfm1`, native `.fwsc` and WebPlayer distinct.
- InterSpecs owns generic contracts and evidence methods only; no M55 runtime dependency or product-specific queue/mapping code is transferred.

Control Room coordination comments were posted to:
- Moog PR #239: https://github.com/d5vnphr62h-lang/moog55/pull/239#issuecomment-8301218143
- Moog PR #237: https://github.com/d5vnphr62h-lang/moog55/pull/237#issuecomment-8301218599
- Moog issue #208: https://github.com/d5vnphr62h-lang/moog55/issues/208#issuecomment-8301219019
- InterSpecs PR #21: https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/21#issuecomment-8301216657
- InterSpecs PR #19: https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/19#issuecomment-8301217138
- InterSpecs PR #18: https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/18#issuecomment-8301217636

These are coordination decisions and review instructions only. No PR was merged, no firmware flashed, no release performed, and no product code, patch bank, licence or protected checklist changed.
