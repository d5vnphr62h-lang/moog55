# Moog Control Room — audit index and working map
Date: 2027-01-02
Repository containing this control record: `d5vnphr62h-lang/moog55`
Branch: `audit/control-room-baseline-2027-01-02`

## Purpose

This branch is the durable cross-project audit and decision index for the Moog ecosystem. It is documentation-only. It does not replace product repositories, branch ownership or owner approval.

## Repository map

| Repository | Role | Boundary |
|---|---|---|
| `d5vnphr62h-lang/moog55` | Main Moog Modeler 55 project: core engine, native FM-1 firmware, WebPlayer, sequencer, patch bank, MIDI and DAW-related work | The five Moog product workstreams are largely product domains within this repository, not five separate repositories. |
| `d5vnphr62h-lang/fm1une` | FM Tune/FM1UNE firmware-first project, WebPlayer and its own MIDI/DSP implementation | Separate product. Reuse generic test methods/contracts only where applicable; no assumed M55 runtime coupling. |
| `d5vnphr62h-lang/fm1-interop-specs` | Generic FM-1 interoperability, transport, fixture and evidence contracts | Contract/test-method owner, not product runtime owner. |
| `d5vnphr62h-lang/rs760-for-fm1` | Roland S-760/FM-1 project | Separate product. Reuse only explicitly compatible interface/test methods. |

## Moog workstream map

| Workstream | Primary source/evidence location | Key branches/PRs identified so far |
|---|---|---|
| M55 core / DSP | `moog55`, `engine-c/`, C/JS engine tests | Main baseline; #204 production 911 contour candidate; earlier #82/#128/#157/#88/#80 evidence in Issue #168 history. |
| Pocket 55 native FM-1 firmware | `moog55/firmware/` | #169 → #178 → #190 first-flash line; #181/#186 control/HOME line; #196 broader 32-patch integration; #218 Patch Matrix Phase 1; #229 35-patch bank. |
| WebPlayer firmware parity | `moog55/web/`, `dist/`, `patches/` | #191 parity on #190; #195 32-patch editor line; #213/#215 native M55 controller profile; #224 35-patch expansion. |
| DAW / sequencing | Native Pattern SEQ, Moog 960, ARP, MIDI transport and host integration within `moog55` | #190 independent 960 and six song patterns; #209 live SEQ/960/ARP edit path; #211 preset/playback isolation; future transport/arrangement work remains separate from a complete DAW claim. |
| FM-1 MIDI control | Native firmware panel protocol and WebPlayer MIDI adapters | #213/#215 M55 controller profile; #217 firmware-side contract; #223 BLE pairing screen. Physical USB-C/BLE captures remain open. |
| Patch Matrix / cable editor | Native firmware patch model, route compatibility and renderer tests | #216 design; #218 read-only Phase 1; #220/#225 route audits; Phase 2 editing remains gated on renderer-effect evidence and owner-approved control mapping. |
| Patch bank / authoring | Canonical patch JSON, firmware generator, WebPlayer generator, migration harnesses | #221/#222 shared data; #224 WebPlayer 35 bank; #226/#229 firmware 35 bank; #227/#230 authoring framework and candidate validation. |

## Current architecture rules

1. Native FM-1 firmware is the primary product/source of truth for M55.
2. WebPlayer emulates and validates firmware behavior, controls, bank ordering, sequencer semantics and supported parameters. Browser-local persistence is not the same as FM-1 internal storage.
3. Stock FM-1 MIDI, RemoteFM1, native M55 FM-1 MIDI, Web MIDI and AUv3 are distinct profiles/protocol paths. Do not combine them under a generic “FM-1 MIDI” label.
4. Interspecs owns reusable transport/test/evidence contracts; product repositories own runtime, mappings, DSP, UI and product acceptance.
5. A structural compatibility tuple does not prove a rendered effect. A host test does not prove target timing. A target package does not prove physical hardware.
6. Evidence must name exact commit, test environment, device/firmware/host, transport direction and validation level.
7. PR state and merge target must be explicit. A PR merged into a feature branch is not mainline integration.
8. Keep candidate patches separate from persistent factory bank. INIT remains RAM-only. Do not promote candidates based solely on schema validity.
9. Keep known unsupported features explicit: no native chorus; no separate square oscillator enum; macro labels/defaults are not supported by the current macros array.
10. No merge, firmware flash or license change without owner approval.

## Audit documents

### Baseline and exact evidence
- [Control Room audit baseline](MOOG_CONTROL_ROOM_AUDIT_BASELINE_2027-01-02.md)
- [PR lineage/status snapshot](PR_LINEAGE_STATUS_SNAPSHOT_2027-01-02.md)
- [Exact-head checks and integration status](EXACT_HEAD_CHECKS_AND_INTEGRATION_STATUS_2027-01-02.md)
- [PR194 ancestry reconciliation](PR194_ANCESTRY_RECONCILIATION_2027-01-02.md)
- [PR229 factory bank and settings migration review](PR229_FACTORY_BANK_AND_SETTINGS_MIGRATION_REVIEW_2027-01-02.md)

### Historical PR lineage and source audits
- [PR lineage #163–#190](M55_PR_LINEAGE_163_190_2027-01-02.md)
- [Branch divergence #186/#187/#188 versus #190](M55_BRANCH_DIVERGENCE_186_187_188_VS_190_2027-01-02.md)
- [PR190 patch test and sequencer text audit](PR190_PATCH_TEST_AND_SEQUENCER_TEXT_AUDIT_2027-01-02.md)
- [PR lineage #191–#202](M55_PR_LINEAGE_191_202_2027-01-02.md)
- [PR lineage #203–#212](M55_PR_LINEAGE_203_212_2027-01-02.md)
- [PR lineage #213–#230](M55_PR_LINEAGE_213_230_2027-01-02.md)

## High-priority unresolved integration questions

1. **Firmware branch selection:** #196 is the broader 32-patch firmware integration line; #194 is a separate corrective integration branch with ten unique commits. Reconcile those unique commits and the exact source/test deltas before choosing a single integration base.
2. **Firmware bank:** #229 is the better-evidenced 35-patch candidate (host, persistence, target and FM1Kit static package checks), but still needs settings migration test strengthening and physical acceptance. #226 is a divergent parallel implementation.
3. **WebPlayer parity:** #224 is the WebPlayer 35-patch candidate; #229 is the firmware 35-patch candidate. Their Git histories diverge from an old common base, so rerun content-level parity against the exact selected heads.
4. **Patch Matrix:** #218 is read-only Phase 1. #225 validates typed compatibility tuples but does not prove all renderer effects. Phase 2 cable editing remains blocked on the missing effect-level matrix and approved control semantics.
5. **MIDI:** #213/#215/#217 provide source-level M55 mapping; physical USB-C and BLE captures, reconnect, echo prevention and DAW tests remain open.
6. **WebPlayer input:** #210 identifies absent microphone and audio-file ingestion on the standalone WebPlayer line. Choose the firmware-parity WebPlayer line before implementing input.
7. **DUO coverage:** #187's full ownership/panic harness is present in #196, but not in #190/#194 source. Recheck exact current head and test evidence.
8. **Core 911:** #204 is a separate main-based production C-engine change; reconcile with firmware-synchronized C source before assuming firmware integration.
9. **Sequencer text:** KARN EVIL 9 and TD SCHULZE descriptions at #190 still describe 960 operation while structured patch mode is Pattern; correct user-facing text in the selected bank.
10. **Test coverage:** #190's patch test expects 13 JSON files while the exact tree contains 15 (14 factory + INIT), and the inspected #190 host workflow does not run that test. Later #198/#202/#196 correct the count for the 33-entry bank; ensure the selected current workflow executes it.

## Validation-level vocabulary

Use the Interspecs six-level model:
- L0 static/spec;
- L1 deterministic host fixtures;
- L2 project CI;
- L3 host/platform integration;
- L4 physical hardware;
- L5 end-to-end project integration.

A PASS at one level does not imply a PASS at a higher level. Record BLOCKED, UNSUPPORTED, NOT-RUN, INCONCLUSIVE and NOT-APPLICABLE explicitly where appropriate.

## Update protocol

For every new audit pass:
1. Record exact PR base/head refs and SHAs.
2. Record direct ancestry/compare results.
3. Inspect source and workflow files, not only PR descriptions.
4. Record exact check runs and artifacts.
5. Identify missing integrations and source-level contradictions.
6. Add a dated evidence note here and update this index.
7. Do not change product code or merge/flash without explicit authorization.
