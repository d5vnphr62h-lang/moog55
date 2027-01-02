# Moog Control Room — Audit Baseline and Handover

**Date:** 2027-01-02  
**Status:** Preliminary cross-repository audit baseline; historical audit in progress  
**Purpose:** Shared, reviewable starting point for the Moog Control Room audit. This document is intended to let an independent auditor (including Claude) review the same findings, constraints, and open questions without treating preliminary observations as final conclusions.

## 1. Scope and repository boundaries

The Moog Control Room covers five product/workstream domains:

1. Moog Modeler 55 core engine and patch framework.
2. Moog Pocket 55 firmware running on FM-1.
3. Moog 55 WebPlayer.
4. Moog 55 DAW capabilities and host integration.
5. FM-1 as a physical MIDI control panel for Moog 55.

These are not five independent repositories. The primary product repository is:

- `d5vnphr62h-lang/moog55`

Related repositories:

- `d5vnphr62h-lang/fm1une` — separate FM Tune/FM1UNE firmware-first project; selected DSP, MIDI and firmware engineering methods may be reusable, but its product runtime and protocol must remain distinct.
- `d5vnphr62h-lang/fm1-interop-specs` — generic interoperability, transport, evidence and validation contracts.
- `d5vnphr62h-lang/rs760-for-fm1` — separate Roland S-760 project; reuse only generic interfaces/contracts where justified. Do not treat it as a Moog subproject.

## 2. Owner constraints and decision rules

- No PR merges, firmware flashing, or licence changes without explicit owner approval.
- Firmware-first: the real FM-1 firmware is the product source of truth; the WebPlayer must emulate its behaviour and interface.
- A feature on a branch or in an open PR is not integrated merely because it exists there.
- A test result applies only to the exact tested commit, configuration, target and environment. Do not transfer a PASS to later commits without evidence.
- Keep project-specific runtimes and MIDI profiles separate. Reuse generic contracts and test methods, not incompatible product mappings.
- Record inspected scope, decisions, rationale, changes, test evidence and remaining gaps in the relevant repository.
- Verify SHA-256 when comparing firmware build artefacts.
- Physical FM-1 MIDI enumeration and connectivity are explicit regression/acceptance criteria.
- The owner is the head developer; do not make code or branch integration changes beyond the explicitly authorised audit-note work.

## 3. Moog55 baseline observations

Repository: `d5vnphr62h-lang/moog55`

Main HEAD observed during this audit:  
`d9aaad41b8e04cef414bef512988ea83ebb64688`

This is a time-stamped observation, not a claim that main cannot have advanced since inspection.

### 3.1 Mainline and firmware-first gap

The inspected main tree contains the C and JS engines, WebPlayer, MIDI code, tests and patch infrastructure. No complete `firmware/` product application was present on the inspected main tree. Firmware-first work appears on branches and in open PRs and must be reconciled before claiming mainline product parity.

### 3.2 Branch divergence

The following branch comparisons against main were observed with a common historical merge base:

`6599fbe2ca55b19b6f9aac30f1c9566a55d63430`

| Branch | Ahead | Behind |
|---|---:|---:|
| `claude/m55-integration-2026-12-31` | 1135 | 46 |
| `integration/m55-ui-seq-2026-12-31` | 920 | 46 |
| `integration/m55-audit-pr191-2026-12-30` | 910 | 46 |
| `claude/m55-base-2026-12-28` | 844 | 46 |
| `integration/m55-first-flash-2026-12-29` | 871 | 46 |

These counts indicate substantial divergence and integration risk. They are not a merge recommendation. Reconstruct commit lineage, unique changes, dependencies and lost features before proposing a base.

### 3.3 Historical audit anchor

Issue #168, “LAATSTE OVERDRACHT”, is a required historical reference:

https://github.com/d5vnphr62h-lang/moog55/issues/168

Its prior audit classified 97 PRs as:
- 24 already present,
- 11 to port,
- 41 requiring tests,
- 21 to reject.

This classification must be revalidated against current source and exact commits. Existing test evidence in the issue (including scheduler, filter/voice-stealing, retrigger, C/AudioWorklet parity, clipping/fold-down and persistence checks) must not be assumed to cover later commits.

### 3.4 Patch bank and validator

Observed facts and risks:
- Main historically contains 12 factory patch JSON files; INIT is a RAM-only concept.
- Branch/PR work expands the bank, including PR #229 (firmware bank expansion to 35 factory patches), PR #224 (WebPlayer bank expansion), and PR #230 (Patch Framework / Tier P).
- These changes are not established as integrated into main by the inspected baseline.
- PR #229 checks were reported green for commit `b90826b2ea8fb7547352fb0fba5857e6b8c4c46c`.
- PR #230 checks were reported green for commit `96d0184772a497e124e39629b7a301fc85d99632`.
- Green CI does not prove physical hardware compatibility, correct bank loading, or musical fidelity.

The owner previously confirmed that `tools/build_patches.js` invokes `M55MODEL.validate()` for `patches/*.json` and generates `web/patches.js` and `docs/PATCH_LIBRARY.md`; the CI workflow inspected at that time did not invoke this validator. This should be rechecked against current HEAD and workflows.

### 3.5 Patch Matrix

The main engine baseline was observed with:
- `M55_MAX_VOICES = 8`
- `M55_MAX_CABLES = 12`
- eight destination ports in the current C engine.

An expanded route inventory on an audit branch described 14 destinations. Do not adopt that expanded inventory without checking the actual renderer, engine routing and tests on the candidate integration commit.

### 3.6 MIDI profile boundaries

Keep these profiles explicitly distinct:
1. Stock FM-1 V16.
2. RemoteFM1.
3. Native M55 firmware running on FM-1.

Relevant PRs include #213 (native M55 MIDI controller profile), #215 (WebPlayer integration) and #217 (firmware MIDI contract). The audit has not established complete physical USB-C and BLE-MIDI traffic evidence across all paths.

Historical MIDI PRs #38, #41, #42, #45 and #70 were merged. PR #54 (automatic FM-1 port selection) was closed without merge; later implementations must be checked for functional coverage rather than assuming it was replaced.

### 3.7 DAW scope

No separate DAW repository was identified. DAW capability is a workstream within the Moog ecosystem. Open acceptance areas include MIDI clock/transport, tempo and sequencer synchronisation, multiple independent instrument tracks, arrangement/song structure, MIDI recording/playback, DAW host communication (including GarageBand) and physical FM-1 control.

An internal step sequencer alone does not establish a full DAW.

## 4. FM1UNE cross-project findings

Repository: `d5vnphr62h-lang/fm1une`  
Main HEAD observed: `5234384030888fe8ec7c127a6da5972d382341a0`

Main had recent merges including PR #24 (firmware-first feature parity) and PR #25 (multi-source live audio ingress), as well as other feature work. The following are open draft audit/integration tracks observed during inspection:

- #76 — full repository and Interspecs audit; branch `audit/full-repo-interspecs-2027-01-02`.
- #78 — WebPlayer parameter registry and MIDI CC semantics.
- #77 — native MIDI host, firmware router and disconnect resynchronisation.
- #70 — firmware MIDI router and pitch profiles with channel-safe note ownership.
- #68 — native iOS CoreMIDI host and source-aware WebPlayer.
- #65 — YIN detector parity.
- #63 — output protection and character DSP.

The PR #76 audit document identified important distinctions:
- A 27-note logical UI is not proof of physical FM-1 key mapping.
- Browser capture/Web MIDI is not equivalent to native physical audio I/O or OS MIDI.
- ARP was not implemented in the inspected main baseline.
- ECHO/LFO labels do not prove dedicated DSP implementation; sequence FX punch markers were metadata.
- Browser local storage is not equivalent to FM-1 internal-memory persistence.
- C sequence supports up to 32 steps while the visible WebPlayer UI showed 1–16.
- The PI32v2 target CI probe was an isolated silence/tone probe, not a full product firmware image or flashable package.
- Full target audio I/O, DMA/codec/USB audio integration, target MIDI adapter, panel mapping and persistent preset storage were not established by that probe.
- Main WebPlayer MIDI had limitations including no SysEx, broad input-handler attachment, first-output auto-selection, channel-1-only handling and incomplete source arbitration/reconnect/state synchronisation.

PR #78's candidate mapping audit found CC semantics that require owner review. Examples recorded there include CC30 as EQ high-pass, CC31–33 EQ controls, CC34–37 sequencer controls, CC27/28 input/output level and CC29 bypass. Treat the registry as a candidate, not an approved product contract, until reconciled with source and accepted by the owner.

Resolve overlap/stacking between #68, #70 and #77 by exact source and commit review. Do not conflate FM1UNE MIDI protocol or runtime with Moog M55.

## 5. Interspecs reuse boundary

Repository: `d5vnphr62h-lang/fm1-interop-specs`  
Main HEAD observed: `b2b2a24300fe1dfb92ee4d6dfe47887d8eaf7009`

The central validation proposal defines six evidence levels:
- L0 static/specification,
- L1 deterministic host fixtures,
- L2 project CI,
- L3 host/platform integration,
- L4 physical hardware,
- L5 end-to-end project integration.

A PASS at one level does not imply a PASS at a higher level.

Ownership boundary:
- Interspecs owns reusable transport semantics, generic USB/BLE MIDI fixtures, test methods, evidence format, host compatibility and campaign templates.
- Product repositories own product mappings, DSP, UI, parser, firmware and product-specific tests.
- No product runtime dependency on Interspecs should be introduced.

Evidence should identify exact commit, device, firmware, host, transport, direction and test vector. Use explicit states such as PASS, FAIL, BLOCKED, UNSUPPORTED, NOT-RUN, INCONCLUSIVE and NOT-APPLICABLE.

The proposed campaigns distinguish host-only protocol/CI checks from physical FM-1 enumeration, USB MIDI, BLE GATT, mapping, reconnect, echo/note ownership and WebPlayer/DAW end-to-end tests.

Open Interspecs tracks include #19 (central validation hub), #21 (Moog Remote Controller/AUv3 audit), #18 (standard MIDI host compatibility), #20 (reusable firmware research), #16 (Android BLE-MIDI) and #15 (downstream boundary sync).

The central validation and Moog audit branches were observed as significantly ahead of main and two commits behind it. Reconcile this divergence before treating either draft as canonical.

PR #21's review distinguishes AUv3 instrument (MIDI/control input, generated audio output) from AUv3 effect (host-routed audio input and processed audio output). Public RemoteFM1IOS source is reference/test evidence, not proof of Moog M55 compatibility or GarageBand physical acceptance. Interspecs' proposed SysEx framing is not the RemoteFM1 panel protocol, stock FM-1 MIDI protocol or audio protocol; do not retrofit it as such.

## 6. Cross-project evidence and integration rules

Classify reusable findings as:
- SHARED-PROTOCOL
- SHARED-PLATFORM
- PROJECT-IMPLEMENTATION
- PROJECT-INTEGRATION
- HARDWARE-COMBINATION
- NOT-TRANSFERABLE

For every claimed feature, record:
- source repository and branch,
- exact commit SHA,
- PR/issue reference,
- implementation location,
- dependencies and conflicts,
- tests and exact tested commit,
- test level (L0–L5 where applicable),
- hardware/host/transport details,
- status and unresolved risks.

Do not infer physical acceptance from host tests, a target probe, source code, a UI label, or a successful CI run alone.

## 7. Required next audit work

1. Reconstruct Moog55 PR lineage across #3–230 in bounded ranges. For each relevant PR, record base/head, merge state, merge commit, unique commits, files, dependencies and current presence on main/candidate branches.
2. Recheck global PR counts using complete pagination; previous endpoint observations were inconsistent, so earlier aggregate totals must not be repeated as verified facts.
3. Audit the branch chain and explicitly compare the user's required ranges 163→168 and 168→190 for lost, duplicated or unintegrated features.
4. Inspect and reconcile Moog PRs #143–145, #186–195, #213–230 and their integration branches.
5. Revalidate exact CI runs and test evidence for candidate commits, not just PR-level historical green status.
6. Cross-check FM1UNE #76/#77/#78 against current main and each other.
7. Cross-check Interspecs #18/#19/#21 and resolve branch divergence.
8. Produce one dependency/integration matrix for all five Moog workstreams and the related repositories.
9. Only after the audit, propose a sequenced implementation plan. Do not merge or flash firmware.

## 8. Explicitly not concluded

This document does **not** claim:
- that any open PR or audit branch is integrated,
- that any firmware branch is ready to flash,
- that physical FM-1 MIDI/audio acceptance has passed,
- that the WebPlayer is fully firmware-equivalent,
- that the Moog DAW is feature-complete,
- that candidate patch banks or parameter registries are approved,
- that historical test results cover current branch heads,
- or that the historical audit is complete.

## 9. Independent audit request

Please independently verify every factual claim against repository source, PR metadata, commit ancestry and workflow evidence. Correct or qualify any stale observation. In particular, identify:
- missing or lost functionality,
- duplicate or conflicting implementations,
- branch/PR dependency order,
- untested hardware boundaries,
- discrepancies between documentation and source,
- and the safest candidate integration base.

Keep the audit read-only unless the repository owner separately authorises implementation changes. This branch is an audit handover baseline, not a merge request or product release branch.
