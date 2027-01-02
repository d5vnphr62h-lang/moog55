# M55 firmware gap audit — 2027-01-02

**Audit origin:** `67bb45fe4e2d85ca822000c5d30805202ed9b603`  
**PR #203 integration merge commit:** `ee88c5c93bd73a1d379d3955d48fb388c1e27cbd`  
**Roadmap:** Issue #168  
**Scope:** Native M55 / FM-1 firmware only. WebPlayer, FM Tune, Interspecs and Roland projects are separate.

## 1. Claude roadmap reconciliation

The final ordered plan superseded earlier GPT-1…GPT-5 handovers:

1. GPT-2 — user-patch accent schema 5: legacy boolean 0/1 migrates to 0/127; schema-5 values 0..127 remain literal.
2. GPT-8 — expand factory bank from 14 to 32; preserve original 14 order and INIT as RAM-only.
3. GPT-9 — expand persistent user slots from four to eight, preserving existing object IDs and first four storage addresses.
4. GPT-3 — settings bank-v2 migration after bank/index changes: legacy INIT 14 → 32 and USER 1–4 indices 15–18 → 33–36; corrupted/short records safely default; preserve 960 override.
5. Exact-commit host, persistence/storage, target and FM1Kit package/recovery checks; release gate PASS; record firmware-file SHA-256 and screenshots.
6. GPT-7 — SELECT cursor, module box/bar controls, reversible OFF/ON snapshots and SAVE/reload acceptance.
7. After the owner hardware acceptance checkpoint, proceed with Patch Matrix in separate, owner-approved firmware phases. WebPlayer remains a separate workstream; only shared contracts may be aligned.

GPT-5 was replaced by GPT-6, which required the ordered integration of #186 → #190 → #187 (including #184/#185), retaining the dual-NOR workflow fix. GPT-4 was explicitly revoked by the owner: the six approved song patterns must remain unchanged.

PR #196 records GPT-2, GPT-3, GPT-7, GPT-8 and GPT-9 as implemented. The current #203 firmware candidate descends from that integration. This is the correct lineage; the earlier manually reconstructed #194 branch was not an acceptable substitute.

## 2. Current code and CI evidence

### Candidate #203 — merged into integration

- Branch: `work/m55-controls-redraw-2026-12-31`
- Base: `claude/m55-integration-2026-12-31`
- Original exact firmware head: `67bb45fe4e2d85ca822000c5d30805202ed9b603`.  
- Latest PR #203 candidate head after playback regression tests and audit integration: `d6cfbc0db9b75409f5e4d1e9cdb9f58aa094b67a`.  
- PR #203 merged into `claude/m55-integration-2026-12-31` at `ee88c5c93bd73a1d379d3955d48fb388c1e27cbd`.
- PR #203 was marked Ready after all exact-head checks passed and merged into its intended integration base on 2027-01-02. It was not merged to `main`.
- PR #209 live SEQ/960/ARP edit implementation was already included in the PR #203 candidate before this integration merge.
- Exact-head push host run `53227268226`: SUCCESS.
- Exact-head C/JavaScript host run `53227273583`: SUCCESS.
- Exact-head FM-1 host run `53227273547`: SUCCESS.
- Exact-head persistence + FM1 base storage run `53227273685`: both jobs SUCCESS.
- Exact-head target + FM1Kit recovery run `53227273673`: both jobs SUCCESS.

### Exact-head target package

- Exact-head package/recovery workflow `53227273673`: target job `164831765218` SUCCESS; FM1Kit static package/recovery job `164831952372` SUCCESS. Report artifact `18436546906` states `passes=true`, `worst=note`; identity FM-1_1200, chip-key encryption/checksums, both flash-chip support, saved-data sector separation, install/leave compatibility and Transporter recovery all PASS. The single NOTE concerns post-install update-loader compatibility; it is not a failed gate.
- Artifact ZIP `18436935896`: 836,646 bytes; SHA-256 `97c3881ef58243ebe156ea63d8a605c3529fa35d6247366be958b2449502157e`.
- `m55pocket.fwsc`: 617,092 bytes; SHA-256 `373b1a13813f70f2aabbe8b6d08d80d4b4233ee3a2edee5db547e7afb059996b`; package manifest agrees.
- FM1Kit report artifact `18436546906`: `passes=true`, `worst=note`; all required static package/recovery checks pass. The only NOTE is post-install update-loader compatibility.
- Simulator screenshots exist and were inspected; they are not physical-device evidence.

### Preset-isolation follow-up #211

PR #211 added host-only assertions for SEQ, 960 and ARP after changing preset and editing the newly selected patch. The strengthened final head `4f7daa678e0d6a01e3efcb04f2a19e3a8374b081` captures the pre-switch playback snapshots and compares them byte-for-byte after the new-preset edits.

- Exact-head host run `53226773877`: SUCCESS.
- Exact-head user-patch persistence run `53226773913`: SUCCESS.
- PR #211 was marked Ready and merged into PR #203 on 2027-01-02.
- Merge commit: `c0496b217494c29dd50c8201c44390ddb7578234`.
- Changed files are limited to `firmware/app/app.c` (PLAT_HOST-only test hooks) and `firmware/app/tests/basic.txt`; no production playback semantics were changed.
- This is host/persistence evidence only. It is not a target package or physical hardware test.
- This host/persistence evidence is separate from target/package/recovery evidence; exact-head target and FM1Kit results are recorded in the preceding section.

## 3. Completed implementation — do not reimplement

- GPT-2 accent schema 5 and legacy boolean migration.
- GPT-3 settings bank-v2 migration and 960 override preservation.
- GPT-8 32 factory patches; INIT remains RAM-only.
- GPT-9 eight persistent user slots.
- GPT-7 SELECT cursor, ALGORITHM group navigation, module OFF/ON snapshots, parameter-bar editing and save/reload behaviour.
- #181 control-surface and Cable View data/UI slice.
- #186 HOME patch view and boot-to-HOME behaviour.
- #190 six approved patterns and independent Moog 960 sequencer.
- #184/#185/#187 DUO DSP/ownership/panic test lineage.
- #209 live edits synchronised into active SEQ/960/ARP playback while the displayed preset remains the playback source; preset change breaks that link.
- Host acceptance asserts all 32 factory entries are named, retrievable and render non-zero audio. Very low peak levels on some patches still warrant listening/level review; non-zero host output is not proof of good perceived loudness.

## 4. Remaining firmware gaps and risks

### F1 — FM1Kit package/recovery gate (CLOSED — PASS)

The exact #203 head `d6cfbc0db9b75409f5e4d1e9cdb9f58aa094b67a` was audited in workflow `53227273673`, job `164831952372`. Report artifact `18436546906` confirms `passes=true`, `worst=note`, bound to FWSC SHA-256 `373b1a13813f70f2aabbe8b6d08d80d4b4233ee3a2edee5db547e7afb059996b`. Identity, chip-key encryption/checksums, both flash-chip support, saved-data sector separation, install compatibility and Transporter recovery pass. The one NOTE concerns post-install update-loader compatibility; it is not a failed gate.

### F2 — Physical FM-1 acceptance (OPEN)

No physical acceptance result is recorded for the exact package built from head `d6cfbc0db9b75409f5e4d1e9cdb9f58aa094b67a` / FWSC SHA above. Host and static package checks do not prove boot, display, input, audio, CPU/XRUN, storage, MIDI or BLE behaviour.

Before any flash, read the still-open Android recovery audit PR #179 and confirm actual device identity, JEDEC, full backup/export and a tested restore path. PR #180 is closed unmerged, but its dual-NOR source contract is present in the release gate; it is not physical proof of both chip variants.

Required physical acceptance: boot/version, HOME layout, SELECT versus SEL, K1–K4 on HOME and module pages, SAVE/overwrite/reload, SEQ/960/ARP live edits, preset change, STOP/restart, no stuck notes, sustained audio, CPU/XRUN, USB MIDI, BLE MIDI and reconnect.

### F3 — Known MIDI enumeration regression (OPEN)

The owner previously reported that the FM-1 stopped appearing as an available MIDI device after a later firmware install. This has not been closed by current host tests. Test USB MIDI enumeration/descriptors and BLE MIDI advertising/connection on the exact candidate. Keep enumeration separate from iOS Safari's lack of Web MIDI.

No protocol changes without a current raw USB/BLE MIDI log. The expected M55 panel protocol is channel 15 Note IDs 0–13 and CC16–22 relative-64; musical keys remain channel 1. A controller-only mode is not implemented and must not be implied.

### F4 — Patch Matrix / real cable editing (NOT IMPLEMENTED)

Owner decision in #168 comment `8291576353` requires HOME as active patch overview and EDIT to open the Patch Matrix as the primary DIY patching workspace. Current firmware has HOME patch display and Cable View, but Cable View is read-only. The full physical workflow to select jacks, add/remove/reroute cables, adjust amount and save is not implemented.

The patch-editor transaction layer and compatibility validation are not equivalent to a production audio graph. The production renderer must execute every displayed route. Required phased work: control design approval → read-only Matrix navigation → add/remove cable → amount → persistence, with audio-path tests at each stage.

### F5 — Production PatchGraph completeness (OPEN)

Do not claim unrestricted System 55 patching. The current UI/cable representation has bounded route coverage; the production renderer is not a general freely routable PatchGraph. Confirm every supported module/port route is executed by the production C engine, and expose unsupported/normalled routes accurately. Add deterministic render tests for each route family.

### F6 — VCF bypass (NOT INCLUDED)

GPT-7 deliberately treats VCF as ALWAYS ON. A true VCF bypass requires a separate engine change and tests. Do not simulate bypass by merely dimming the UI or disabling a cable.

### F7 — USB host audio can mute M55 synthesis (SOURCE-CONFIRMED POLICY, HARDWARE EFFECT OPEN)

At the candidate source, `usb_host_audio_active` becomes true when USB audio OUT alternate setting is active, and the M55 synth render gain is set to zero in that state. HOME does not show the `USB AUDIO` / `M55 AUDIO` status line. This may produce silence when a host activates USB OUT but supplies no audible samples. It is not proven to have caused the earlier owner incident.

Clarify the intended audio policy before changing it. Add host tests for OUT-alt inactive, active-with-silence, active-with-audio and transitions while notes are held; expose the current source/mute reason on HOME.

### F8 — Display and input latency (HARDWARE OPEN)

HOME redraws were reduced to avoid audio-driven repaint; host slow-LCD tests exist. However, the pinned fm1-base LCD DMA/synchronisation path can block the main loop, and a full 240×240 frame is expensive on the newer slow panel. Simulator screenshots do not prove physical readability, no pixel noise, acceptable frame latency or responsive controls under load. Measure actual draw duration, input-poll interval, CPU and XRUNs on the device.

### F9 — 952 DUO hardware acceptance (OPEN)

DUO source ownership, voice handoff, panic and disconnect tests pass in host harnesses. This does not prove two simultaneous voices on the physical FM-1. Confirm at least two independently sounding notes, overlap/release ordering, USB/BLE source overlap and no stuck gates on hardware.

### F10 — Production 911 contour scope (SEPARATE / NEEDS OWNER PRIORITY)

PR #204 is a separate Draft against `main`, not part of #203. The current production C engine already uses per-voice dual-911 processing in the dual-envelope path, while the legacy single-envelope path still uses `envelope_step()`. PR #204 proposes routing the normal production envelope through the 911 contour primitive. This is a separate DSP scope decision and must not be silently pulled into the current firmware candidate.

### F11 — Factory patch name / index audit (CLOSED — source cross-check)

The stale-document warning was not a live firmware mismatch. The cited `firmware/docs/M55_EXTRA_PATCH_BANK_PLAN.md` is absent from the current integration branch. The current native generated factory table `firmware/app/factory_patches.c`, `PRESET_NAMES` in `firmware/app/app.c`, and canonical JSON records agree on all 32 factory display names and their index order. Slot 31 (factory-32 / UI preset 31) is `DISCO CIRCUIT`; slot 32 (factory-33 / UI preset 32) is `CHARIOTS FIRE`. The existing slot 14 label `SOLAR BRASS VAR` is a separate legacy factory entry, not an alias for `CHARIOTS FIRE`. `SOLAR BRASS` is documented as a WebPlayer display-only alias; it is not the native factory payload name.

All 32 native factory labels and the additional `M55 INIT` / `USER 1`–`USER 8` UI labels are within the 15-character display limit. The eight added factory sources remain `REACTOR PULSE`, `REACTOR BASS`, `CHROME PLUCK`, `AFTERGLOW PAD`, `LONG ARC BASS`, `RAINGLASS GTR`, `DISCO CIRCUIT`, and `CHARIOTS FIRE`, with canonical JSON IDs `factory-16` through `factory-21`, `factory-32`, and `factory-33` respectively. No rename is required or authorised.

### F12 — Patch loudness/listening review (OPEN)

The host acceptance only requires non-zero render output. At least some new patches have very low measured peak output (for example AFTERGLOW PAD in the recorded host run). This is not automatically a defect, but all 32 patches need a controlled listening/level check on the actual output path before claiming balanced factory-bank usability.

## 5. Sequencer regression test review

The first green PR #211 head (`2599ae88`) asserted only that playback differed from the newly edited UI patch. The stronger final test at `4f7daa67` captures the pre-switch SEQ/960/ARP playback snapshots and compares them byte-for-byte after editing the new preset. Exact-head host and persistence runs `53226773877` and `53226773913` passed. This test-only change is now merged into #203 at `c0496b217494c29dd50c8201c44390ddb7578234`.

Also test the exact owner-requested live parameters while running: tempo, step note, gate/accent, 960 row/CV/clock, and ARP rate/mode/octaves/swing. Current broad sync assertions do not individually prove every control reaches the scheduler at the intended tick boundary. Physical audio acceptance remains separate.

## 6. Recommended next order

1. PR #203 is merged into `claude/m55-integration-2026-12-31` at `ee88c5c93bd73a1d379d3955d48fb388c1e27cbd`; exact-head host, persistence, target package and FM1Kit static recovery checks passed.
2. F11 factory patch name/index audit is closed. No rename is required.
3. Physical FM-1 acceptance remains owner-controlled. CI and static recovery checks are not a substitute for the owner's hardware test; do not flash without explicit approval.
4. Patch Matrix is the next major firmware UI/product gap. Its control mapping and phased acceptance design are in Draft PR #216. Obtain owner approval before implementation; then proceed read-only navigation → add/remove → reroute/amount → persistence, with production-renderer route tests for each enabled tuple.
5. Based on physical evidence, address MIDI enumeration, audio routing/mute visibility and LCD/input latency.
6. Keep VCF bypass and PR #204 production-envelope change separate until explicitly prioritised.
7. Keep WebPlayer code separate. Align only portable contracts where source comparison proves the mapping and owner approves the direction.

## 7. WebPlayer cross-project boundary

The WebPlayer work remains a separate product/workstream and is not a firmware dependency. Its current native M55/FM-1 controller profile is tracked in Draft PR #213, stacked on WebPlayer PR #207. The accompanying source audit records the panel protocol: musical keys on channel 1, panel buttons on channel 15, and CC16–22 relative-64. This is useful as a shared protocol reference only; it is not proof of physical USB/BLE interoperability and does not replace raw hardware MIDI logs.

Portable candidates for alignment are the patch schema, module/port/parameter identifiers, MIDI semantics and deterministic cross-runtime fixtures. Browser-only AudioWorklet, Web Audio, browser storage, iOS HUD and renderer implementations must not be copied into native firmware. The native C engine and physical FM-1 remain the firmware source of truth. No WebPlayer PR or runtime code is merged into the firmware candidate by this audit.

## 8. Governance

No merge to `main`, firmware flash, release/deployment, licence change or branch deletion is authorised by this audit. Internal PR-to-candidate-branch merges are permitted when the change is firmware-scoped, exact-head CI is green and the merge does not bypass target/recovery or physical acceptance gates. Preserve the six approved sequencer patterns. Record exact commit, test run, package SHA-256 and evidence boundary for every subsequent step.
