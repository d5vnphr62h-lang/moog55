# M55 Pocket — complete review handoff for Claude

**Date:** 2026-12-17  
**Project:** M55 Pocket — Moog System 55-inspired instrument on M-VAVE FM-1  
**Purpose:** independent technical review of the newly supplied handoff bundle and the current repository. This document is a review brief, not an instruction to merge or rewrite code.

## 1. Non-negotiable project contract

- This project is the Moog Modular System 55 / M-VAVE FM-1 project. Roland S-760 material is out of scope.
- Preserve the recognisable FM-1 control surface: 240×240 logical display, eight encoders (MASTER, SELECT, PRESETS, ALGORITHM, KNOB1–KNOB4), twelve function keys, octave controls and exactly 27 musical keys F3–G5 (16 white, 11 black). Piano keys are never menu navigation.
- Internal memory only; no SD-card dependency.
- Keep all 13 existing patches and their provenance labels intact.
- Keep `dsp-c/` frozen at v0.3.1. Do not edit it.
- MPL-2.0 is the selected licence for M55-authored core code. Preserve upstream notices. GPL-3.0-only RemoteFM1 code must not enter the MPL core.
- No claims of physical FM-1, USB/BLE, iPhone, GarageBand/AUv3 or firmware functionality without target-specific tests.
- Browser player, iOS/AUv3 and physical firmware are separate targets/adapters; do not imply parity without evidence.

## 2. New material supplied on 2026-12-17

The owner supplied three PDFs and two ZIP archives. The COMPLETE archive is the most useful source snapshot:

### COMPLETE archive
`M55_Pocket_Chat_Handoff_2026-12-17_COMPLETE.zip`

Contents:
- `source/m55-pocket-full-v0-8-source.txt` — standalone v0.8 source, 239,106 bytes; SHA-256 `942bd8099f8585994dbab98fb4c849f467c3691fba8e71296ccaab14289c211f`.
- `source/m55-pocket-full-source.txt` — older source snapshot, 239,106 bytes; SHA-256 `e892ccb22318874126fa54f6ac82246abdfefbbd70e336432ef86276f15db353`.
- `assets/m55-claude-patch-library.json.gz` — compressed JSON patch library; SHA-256 `fcb4154c2db7e6f45aaf3a39974ce5033fdb652cc8ba50d18c7fb7dbf6edb450`; decompression and JSON parse succeeded; exactly 13 patch records.
- `assets/system55-front-panel.png` — System 55 front-panel visual reference.
- `repository/pages/_index.tsx`, `_index.module.css`, `_index.pageLayout.tsx`, `base.css` — Floot wrapper snapshot.
- `repository/static__dev__system-prompt.md` — Floot project prompt snapshot.
- `docs/PROJECT_HANDOFF_NL.md`, `CHAT_CONTEXT.md`, `PROJECT_HISTORY_SUMMARY.md`, `README.txt`.

The two source files are not identical despite equal byte length. Do not assume one is a harmless duplicate. The source archive is a handoff snapshot, not a licence grant. Do not copy the full v0.8 HTML/CSS/JS into the repository until provenance/rights for the original UI are resolved or the affected code is replaced. Existing audit identifies a release blocker: original FM-1 player HTML has no explicit licence notice and verbatim HTML/CSS portions were copied into `web/index.html` and `web/style.css`.

### Additional PDFs
1. `M55_Pocket_Ontwerp_960_FM1_961_962_2026-12-17.pdf`
2. `M55_Pocket_Datamodel_Validatie_Testmatrix_2026-12-17.pdf`
3. `M55_Pocket_Bijdrage_921A_911_902_2026-12-17.pdf`

Key design content:
- Historical Moog 960 is 3 independent rows × 8 stages (24 CV settings), with per-stage NORMAL / SKIP / STOP, selectable 2/4/8 V row range, optional Row C timing-CV, clock/start/stop/manual trigger/shift and parallel CV outputs plus stage trigger.
- Keep this distinct from the FM-1 digital Pattern Mode: 16 steps, note/rest/accent, BPM, division, gate length, swing, record and up to 16 slots where supported. Never label this digital extension as a historical 960.
- ARP is a separate digital extension, not a standard 1974 System 55 module.
- 962 sequential switch is complementary to the 960, with up to 24 stages and explicit row/source-to-destination selection.
- 961 is a signal/trigger interface: audio threshold to V-trigger and S-trigger ↔ V-trigger conversion with defined pulse/switch duration.
- 921A drives a bank of 921Bs through internal pitch and pulse-width harness buses, not ordinary front-panel patch cables. PDF contribution describes 2× 921A and 6× 921B in the 1974 inventory; one driver can support up to 12 921Bs.
- Each 921B requires independent parameter/runtime state and distinct sine/triangle/saw/rectangle outputs. Distinguish internal freqBus/widthBus, fmDC and fmAC, PWM and sync.
- 911 is a four-parameter contour T1/T2/Esus/T3 with switch-state semantics (closed/held vs opened), not a generic one-shot ADSR. Retrigger should start from current contour level.
- 902 instances have independent state; linear/exponential control response and 80 dB dynamic range are described in the contribution.
- Deterministic STOP/PANIC must cancel scheduled events/timers, release active notes and force gates low.

### Datamodel and validation draft
The supplied schema is labelled `0.6.0-draft`. It separates `moog960`, `moog962`, `moog961`, `fm1PatternMode`, signal types and cable provenance. It is a design proposal, not an implemented contract. Review edge cases before adoption:
- all-SKIP rows / bounded step-advance behaviour;
- STOP semantics and reset/hold behaviour;
- 962 rowSequence, rollover and routing validity;
- conversion direction and exact event-vs-switch semantics in 961;
- migration of all 13 legacy patches without changing their meaning;
- avoid implicit AUDIO/CV/GATE/TRIGGER conversions;
- event cancellation and stale timeout prevention on STOP/PANIC.

## 3. Reported test status — do not overstate

The PDF test matrix marks new 960/961/962 and SAFE tests as NOT TESTED. It also records older audit statuses:
- AUD-01 C11 DSP regression: PASS (per 15 Dec audit).
- AUD-02 threading/memory: PASS (per 15 Dec audit).
- AUD-03 JS Worklet vs C parity: PASS (per 15 Dec audit).
- AUD-04 JS engine/patches/transport: PASS (per 15 Dec audit).
- AUD-05 C++17 header compatibility: FAIL (`atomic_uint` issue).
- AUD-06 C filter stability sweep: FAIL (four combinations saturate).
- AUD-07 headless Chromium UI smoke: NOT TESTED.
These are reported historical audit outcomes, not newly reproduced in this handoff. Verify exact test commands/evidence before relying on them.

## 4. Existing repository / PR context to preserve

At handoff time, open PRs include #13–#18 and other earlier PRs. In particular:
- #13 RemoteFM1 MIDI/AudioWorklet test page; keep separate and do not merge without resolving root LICENSE/UI provenance and review feedback.
- #15 C engine and licence audit.
- #16 experimental module-graph runtime slice; still not production AudioWorklet/C-engine integration; JS allocations in sample loop; 904A is a 1-pole placeholder.
- #17 Gemini guide, mobile handoff, recovered backlog and 1974 catalogue.
- #18 repository map, MPL policy and removal of one byte-identical duplicate reference HTML; original canonical file retained.
Do not merge, close, retarget or delete any existing PR/branch as part of this review.

## 5. Requested Claude review tasks

Please perform a fresh, evidence-based review against the current default branch and relevant open PR branches:

1. **Source comparison:** diff the two archived standalone source snapshots and compare v0.8 with the current repository/Floot wrapper. Identify what is actually new, missing, duplicated or incompatible. Do not assume the Floot CDN URL is the repository's current source.
2. **Functional audit:** inspect audio start/resume, note-on/off, voice allocation, VCO/VCF/VCA/911 envelope, patch cable graph, 960 sequencing, 962 chaining, FM-1 Pattern Mode, ARP, save/load, MIDI input/output and failure recovery. Classify each as implemented, partial, stub, broken or unverified.
3. **Hardware/UI contract:** verify 27-key count and MIDI span F3–G5, eight encoder mapping, twelve function keys, display dimensions and landscape/portrait behaviour. Distinguish source inspection from actual iPhone/Android/FM-1 tests.
4. **DSP semantics:** review 921A/921B bus model, 911 switch-state envelope, 902 independent instances, 960 NORMAL/SKIP/STOP, 961 conversions and 962 24-stage routing. Identify contradictions and specify deterministic semantics before implementation.
5. **Patch migration:** validate all 13 existing patches; propose schema migration that preserves exact existing data and provenance.
6. **Realtime safety:** inspect allocations in sample loops, event queue bounds, NOTE_OFF priority, panic/stop cancellation, thread safety and JS/C parity.
7. **Licensing/provenance:** verify source ownership/licence before importing archived v0.8 source or compressed Claude patches. Keep the existing UI-provenance release blocker explicit.
8. **Tests:** add or propose tests only where safe; run relevant tests and report exact commands/results. No hardware claims unless hardware was actually used.
9. **Deliverable:** write a concise review report with file/line references, severity, evidence, recommended next patch order, test plan and explicit NOT TESTED labels. Do not make broad refactors in the review branch.

## 6. Repository clutter — conservative policy

Do not delete files simply because they are old, large, or look duplicated.
- PR #18 already removed the exact duplicate `reference/original_fm1_player.html` while retaining `reference/original/fm1-system55-webplayer.original.html`. Do not repeat this deletion.
- Earlier `review/patches_v0.6/` snapshots were checked and differ from current patch files; preserve them.
- Keep `dsp-c/` frozen.
- Do not delete historical webplayer versions, patch assets, audit evidence, original references, or branches/PRs until provenance, dependency and unique-content checks are complete.
- First produce a clutter inventory classifying: canonical/current, active implementation, historical but unique, generated/build output, exact duplicate, obsolete but evidence-bearing, and unknown provenance.
- Safe cleanup candidates should be limited to proven byte-identical duplicates, redundant generated artifacts with reproducible sources, and stale documentation links. Submit deletions in a separate PR, not mixed into feature work.

## 7. Expected response

Return:
- top 10 findings ranked by severity;
- a file-by-file comparison table;
- implemented/partial/stub/broken/unverified feature matrix;
- precise blockers and proposed issue/PR breakdown;
- clutter inventory with proposed actions and why;
- tests run with commands and outputs;
- questions that require owner decisions.

Do not claim to have tested the real FM-1 or mobile browsers unless you did.
