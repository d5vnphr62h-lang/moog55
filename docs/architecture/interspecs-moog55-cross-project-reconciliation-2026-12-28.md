# Moog Modeler 55 — Interspecs cross-project reconciliation

Date: 2026-12-28
Status: **DRAFT / PROJECT-SPECIFIC CONCLUSIONS / DOCUMENTATION ONLY**.

Shared coordination plan: [fm1-interop-specs cross-project reconciliation plan](https://github.com/d5vnphr62h-lang/fm1-interop-specs/blob/docs/fm1-firmware-research-cross-project-2026-12-27/docs/cross-project-reconciliation-plan-2026-12-28.md).

## 1. Own conclusions first

The FM1UNE recovery-coordinator proposal is **not** a Moog firmware design. Moog Modeler 55 is a synthesizer with local keyboard, sequencer/arpeggiator and external MIDI control. Its primary continuity problem is event identity, note ownership, route capture, bounded event delivery and state convergence—not microphone PCM window continuity or YIN detector re-priming.

The useful cross-project abstraction is therefore narrower:

- attach explicit source, semantic domain, owner and route identity to internal events;
- keep realtime DSP work separated from USB/BLE, UI, display and host feedback;
- use bounded queues with explicit overflow behavior;
- preserve critical Note Off/STOP/PANIC handling under saturation;
- version snapshots/RESYNC so stale host state cannot overwrite newer local state;
- keep exact source/commit and evidence class with every implementation claim.

Do **not** import FM Tune's detector profiles, raw-PCM generation semantics, YIN thresholds, RMS gates, analysis window sizes, pitch guard/slew reset order or vocal effects policy into M55. Do not treat Roland's sample-page generation/cancellation model as equivalent to MIDI note ownership either.

The current Moog documents describe a proposed central router and a narrower implemented firmware input slice. They must not be conflated: the complete cross-source router, two-way state convergence and simultaneous USB/BLE routing are not all implemented merely because the architecture document describes them.

## 2. Audited source/document identities

### Moog project audit baseline

- Cross-project audit document: `docs/audits/REPOSITORY_CLEANUP_CROSS_PROJECT_AUDIT_2026-12-28.md`, blob `108e97805bae068223b7c0ec8444c499c67f6931`, branch `docs/moog55-cross-project-audit-2026-12-28`.
- Candidate PR #163 HEAD recorded by that audit: `2cac52e8f04b13afb2f4336f97abd450e0bdc771`.
- PR #150 remains Draft/HOLD; PR #163 remains Draft; no merge is inferred.
- PR #163 host validation run `52343193408` and target package run `52343193467` succeeded on the named exact head, but the separate FM1Kit static package/recovery audit was still pending/rerun in the audit snapshot.
- These are host/target-build results, not physical FM-1 MIDI/audio validation or PI32v2 WCET evidence.

### Relevant Moog documents

| File | Blob | What it establishes |
|---|---|---|
| `docs/FM1_EVENT_ROUTING.md` | `ed2b4e8e66c10d73309736e8d7e509b64caf93c0` | Proposed normalized event model, source/domain/timestamp/channel/type/owner/route, bounded DSP queue, separate host-feedback queue, note ownership and RESYNC authority |
| `docs/FM1_MIDI_TWOWAY_BLE.md` | `490d980a1df678c5ecee2d13bce44bc4628b9c43` | Stock V16 vs RemoteFM1 protocol separation, Web MIDI capability limitations and USB/BLE evidence boundaries |
| `docs/FIRMWARE_ROADMAP.md` | `ed542fe8232ece582ee05000c6d8343620560439` | Firmware audio callback integration, target SDK/ABI gate, conservative voice budget and hardware rollback constraints |
| `docs/FM1_HARDWARE_CAPACITY_AUDIT.md` | To be re-fetched before any capacity claim | Hardware resource observations require exact baseline and must not be generalized from other firmware |
| `README.md` | main branch README blob `006c72af41ff44e65a52ad1167c0250670af248b` | Product surface, tests and host-vs-hardware caveat |

The audit document additionally records Moog PR #158 as a design review of MIDI event identity / FullState / MASTER CC, PR #156 as a broader evidence and workspace-lifetime review, and PR #114 as downstream BLE observation. These are project audit references, not proof that all proposed protocol behavior is implemented.

## 3. M55-specific state and transport contract

### 3.1 Event identity

The M55 event-routing proposal distinguishes:
- source identity (USB, BLE, local key, encoder/button, sequencer, arpeggiator);
- semantic domain (note/gate, parameter, clock/transport, feedback, resync);
- logical event identity and owner token;
- transport endpoint and captured route.

MIDI 1.0 does not itself carry a general source/origin token. The application must attach identity at ingress. Pitch/time heuristic deduplication is not an acceptable replacement for explicit identity.

### 3.2 Note ownership and critical release

The proposed routing contract requires Note Off to release only the matching owner and captured route. The firmware input slice described in §11 of `FM1_EVENT_ROUTING.md` is narrower but concrete:
- Note On/Off accepted on channels 1–14;
- channel 15 reserved for the M55 panel-output subset and ignored as musical input;
- channel 16 carries absolute CC 40–54 only;
- CC123 releases notes owned by the exact input transport+channel token;
- the event ring is a 128-slot SPSC ring with 127 usable entries (one slot distinguishes full from empty); non-critical events are rejected once only the final 16 usable entries remain, and Note Off may consume that reserve; if the ring is completely full and a critical Note Off cannot be enqueued, a global audio-panic request is raised;
- incoming events are not MIDI-thru'd;
- parameter updates are coalesced in the main loop and published through a bounded SPSC patch queue for audio-boundary consumption.

These are M55-specific semantics. Interspecs may index the reusable principle—critical release must survive bounded queue pressure—but must not prescribe M55's channel map, ring capacity or exact panic behavior to Roland or FM Tune.

### 3.3 RESYNC and state convergence

M55's RESYNC proposal requires authority, snapshot-vs-delta identity and a generation/version. A reconnect snapshot must not overwrite a newer local edit. This is a strong candidate for a shared Interspecs lifecycle rule, provided the generic contract remains agnostic about which project state is authoritative.

### 3.4 Realtime separation

The M55 design separates:
- DSP event queue, consumed at sample/frame boundaries;
- host-feedback queue, non-realtime and coalescible where safe;
- USB/BLE MIDI output routes;
- UI/display and LED feedback.

No USB/BLE API, display rendering, logging or blocking host I/O belongs in the audio callback. This is reusable at principle level. Queue sizes, reserved slots, event priorities and exact callback topology remain M55-specific.

## 4. Explicit non-applicability from FM Tune and Roland

| Other-project concept | M55 disposition |
|---|---|
| FM Tune YIN Option B / PR #54 decimated profile | Not applicable; M55 is not using the FM Tune vocal pitch detector |
| FM Tune PCM analysis ring / full fresh-frame re-prime | Not applicable as a detector requirement; only generic discontinuity and stale-state principles may transfer |
| FM Tune pitch guard/slew/shifter/dynamics/EQ reset mask | Not applicable to M55's synth voice lifecycle without separate source evidence |
| Roland sample-page request generation/cancellation | Not a substitute for M55 MIDI owner tokens or Note Off routing |
| Shared SPSC/buffer ownership/evidence rules | Applicable as a reusable design principle, subject to each project's own queue and ISR topology |

## 5. Proposed M55 tests to cross-index in Interspecs

These are test proposals, not claims that the entire router is implemented:

1. **Owner isolation:** local key, USB and BLE hold the same pitch; releasing one owner leaves the others active.
2. **Captured route:** output/channel changes while a note is held; Note Off uses the route captured at successful Note On.
3. **Critical queue reserve:** saturate ordinary event capacity; Note Off/STOP/PANIC remain serviceable; test the explicit all-capacity-exhausted panic path.
4. **No echo:** USB ingress is not echoed to USB; BLE ingress is not echoed to BLE; bridge forwarding requires explicit route configuration.
5. **RESYNC generation:** stale snapshot is rejected after a newer local edit; reconnect state is reconciled under the declared authority.
6. **Feedback isolation:** LED/display/parameter feedback cannot re-enter the musical event path.
7. **Timing isolation:** BLE latency spike and host-feedback backlog do not block the audio callback.
8. **Transport disconnect:** affected owners/routes are deterministically released; no silent failover to a different output.

For every run record exact source SHA, test blob, toolchain/build flags, workflow ID and evidence class. Host mock-port tests are not physical USB/BLE proof.

## 6. Reconciliation back to Interspecs

Reusable findings to index in `fm1-interop-specs`:
- event identity is distinct from transport-delivery identity;
- MIDI 1.0 needs application-level origin/owner metadata;
- critical release events need an explicit bounded-overflow policy;
- host feedback and realtime musical events need separate paths;
- RESYNC needs authority plus snapshot/delta generation/version semantics;
- target/physical transport validation must remain distinct from host tests.

Keep these M55-only in this repository:
- channel 1–14 / 15 / 16 allocation;
- CC40–54 map;
- exact 128-entry event-ring capacity and 16-entry Note Off reserve;
- M55 patch queue and patch snapshot semantics;
- synth module routing, sequencer/arpeggiator behavior and patch-bank policy.

## 7. Open questions and next evidence

- Reconcile PR #163 and the latest PR #150/#156/#158/#165 candidate identities before attaching any new CI claim.
- Re-read the current source for the native event ring, SPSC patch queue, note-owner token and panic flag; document exact source/test blob SHAs in the next audit pass.
- Confirm whether the proposed RESYNC generation is already represented in implementation or remains design-only.
- Keep stock V16 and RemoteFM1 protocol profiles separate; BLE discovery and one-note capture do not prove reconnect, multi-key, latency or host-to-device writes.
- Complete pending FM1Kit package/recovery audit before describing the target package workflow as fully green.

## 8. Governance

Documentation-only. No M55 source, DSP baseline, preset, tests, PR metadata, firmware package, hardware or license changed. PR #150 remains Draft/HOLD; no merge or flash is performed or authorized by this note.


## 9. Source-level confirmation — native M55 event queue and panic path

A follow-up source inspection was performed after the first project note. These findings refine the architecture-document reading.

| Source | Blob | Source-observed detail |
|---|---|---|
| `firmware/app/app.c` | `59c1f641b71b822273624c90b92add067101f951` | Per-note source-owner bitsets; owner mutation and event publication coordinated under `plat_lock`; Note Off uses critical enqueue; panic has main-loop ownership reset and audio-thread queue-flush halves |
| `engine-c/m55_dsp.h` | `10ba93e534d9150ddd09805102c70cb01e9e64b5` (PR #165 branch, includes additive `M55_EVT_NOTE_PITCH`) | 128-slot ring / 127 usable entries, 16-entry critical Note Off reserve; target queue explicitly assumes single-core PI32v2 SPSC and warns not to enable CPU2/add another producer without replacing this path |
| `engine-c/m55_dsp.c` | `429a17fc857c641547cfbd383d84dd7da05ce94b` | Non-critical events are rejected when free slots reach the critical reserve; critical API accepts Note Off only; dropped counters are producer-owned |
| `engine-c/test_spsc_threads.c` | `9f22042df5b837cf4da6f07ff80a101bca71e51d` | Host pthread stress test exercises 50,000 events and 50,000 patch updates |

### Refined conclusions

1. The 16-entry reserve is a real engine-level admission rule, not just documentation. It is implemented in the queue push path.
2. The firmware app adds source ownership above the engine queue. One engine gate is maintained per pitch while multiple local/external owners can hold it. This is different from Roland's per-activation voice handles.
3. When even critical Note Off enqueue fails, the app requests a global panic. The audio side discards stale queued events before closing voice gates; the main-loop side clears ownership and emits external releases. This is a two-sided recovery barrier, but it is not the FM Tune session-generation recovery coordinator.
4. The PI32v2 SPSC implementation is explicitly single-core. The header warns that adding CPU2 or another producer requires replacing the synchronization path. Interspecs must not prescribe one lock-free queue recipe for all projects.
5. The host pthread SPSC test is concurrency stress on the host implementation. It does not prove the PI32v2 interrupt/critical-section behavior or physical USB/BLE timing.

The first note's proposed shared principles remain valid, with this added qualification: **queue concurrency topology and synchronization must be proven per target**. A common SPSC label is not sufficient if producer count, ISR priority, CPU count or memory model differs.



## 10. Follow-up review against the PR #165 source head

The owner supplied the reconciliation conclusions above and selected **M55_952_MONO_RETRIG as a per-patch setting**. This section records the source re-check and the resulting implementation boundary.

### 10.1 Exact current source blobs reviewed

| File | Blob on PR #165 branch | Confirmation |
|---|---|---|
| `firmware/app/app.c` | `59c1f641b71b822273624c90b92add067101f951` | 96 source tokens in `note_owners[128][12]`; owner mutation and event publication under `plat_lock`; Note Off uses critical enqueue; two-sided panic barrier |
| `engine-c/m55_dsp.c` | `1a4180b906b275e132e88cdedb39dd6edfe6c298` | non-critical admission stops at 16 free entries; critical API only accepts Note Off; queue discard is audio-consumer-only |
| `engine-c/m55_dsp.h` | `10ba93e534d9150ddd09805102c70cb01e9e64b5` | ring constants, SPSC comment, panic-discard contract, and additive mono pitch-only event |
| `engine-c/modules/m55_952_ctrl.c` | `9a4ea1e6afd9f9fb9060764d78fc36ddeeeb320c` | current standalone helper API; not yet app-integrated |

### 10.2 Queue capacity wording

`M55_EVENT_QUEUE_CAP = 128` describes the ring array size. The head/tail sentinel implementation leaves **127 usable entries**. Of those usable entries, the non-critical path refuses admission when 16 or fewer free entries remain. The critical Note Off path can consume those 16 reserved entries. A further Note Off that finds the ring completely full cannot be queued and requests global panic through the app layer.

Do not describe this as 128 simultaneously queued events.

### 10.3 Panic barrier — both sides confirmed

- **Main-loop half:** `reset_note_ownership_after_panic()` snapshots which external output notes require release, clears `note_owners`, `midi_output_owners`, `arp_midi_owners` and `arp_note_refcount`, stops sequencer/arpeggiator state, clears the ownership-reset barrier, then sends external Note Off messages from main-loop context.
- **Audio half:** `app_render()` consumes the panic request; `panic_audio_thread()` discards pending engine events before closing every voice gate and entering release where needed. It then clears the audio-pending barrier.
- **Admission barrier:** `owner_change()` rejects new ownership while either side remains pending.

This is a coordinated global recovery boundary, not a per-source recovery coordinator and not FM Tune pitch recovery.

### 10.4 Source identity mismatch found in the standalone 952 helper

The app's current source token space is wider than the helper's initial `(four source kinds, 0..15 channel)` model. The app allocates USB tokens 0–15, BLE tokens 16–47 (two BLE directions/profiles), TRS tokens from 48, local key tokens from 64, plus sequencer/arpeggiator tokens 91 and 92. A helper that only accepts KBD27/USB/BLE/TRS plus a 0–15 channel cannot faithfully represent all of those identities.

The helper must not duplicate the app's 96-token source identity space. The PR #165 implementation now keeps `note_owners[128][12]` as the sole authoritative source-owner table and feeds only accepted `owner_change()` transitions into a per-pitch refcount/priority selector. Thus CC123 and disconnect cleanup remain scoped by the app's exact source token before the helper sees a decrement. The helper is reset in the main-loop panic ownership-reset half.

### 10.5 Owner decision — patch-local 952 configuration

The owner selected **per-patch** configuration. The intended contract is now implemented on Draft PR #165:

- Each patch carries `mode`, `priority` and `retrigger rule` in `m55_patch_t`.
- Factory patch retrieval explicitly initializes all 12 factory patches to OFF / LOW / ANY_NEW_KEY, and the 952 edit page locks factory patch controls OFF.
- INIT and user patch slots expose the settings on the existing SELECT page cycle while EDIT is enabled.
- User patch persistence is schema 4. Schemas 1/2/3 migrate in RAM with 952 OFF / LOW / ANY_NEW_KEY defaults; no automatic flash rewrite. The next explicit SAVE writes schema 4.
- A patch-local setting change while notes are held is deferred until the existing owner table is empty.
- The feature remains monophonic. This is not authorization for polyphony or duophonic audio.

### 10.6 Evidence and implementation status

Draft PR #165 now links the controller into `firmware/app/app.c`, stages it through `firmware/sync_engine.py`, and lists it in `firmware/app/fm1.toml`. The helper receives accepted app owner transitions and is not a second owner table. The patch model, schema-4 persistence and panel edit page carry the per-patch configuration. Exact-head host validation, persistence tests and PI32v2 target package build have passed; FM1Kit package/recovery audit remains queued. No physical FM-1 validation or target WCET claim is made.

No FM Tune pitch-recovery code or detector concepts are imported.


## 10. Current project-status comparison — exact PR heads (2026-12-28)

This later pass supersedes any earlier statement that the exact-head FM1Kit audit is merely queued. It also distinguishes the current PR #150 head from the base snapshot used by stacked PR #163.

### 10.1 Current branch and PR graph

| Item | Exact head / base | State | Interpretation |
|---|---|---|---|
| `main` | `1d26a9df839d86fc3f7d576098d504b62ca99c76` | Current default branch | Contains later WebPlayer/MIDI auto-selection and bundle updates |
| PR #150 | head `8d22de188c2a014ef45703990b289ca45b04b434`; base `audit/m55-user-patch-harness` | Draft/open | Firmware integration candidate; latest head has host and persistence runs, but no exact-head target run was returned |
| PR #163 | head `2cac52e8f04b13afb2f4336f97abd450e0bdc771`; base SHA `d6c66756e63133505a45dc9b60c69d10efd5dcc3` on PR #150 candidate line | Draft/open | BLE diagnostic formatting fix stacked on an earlier PR #150 snapshot |
| PR #165 | head `cb5c1a568ba79fda11b37b8fd6b179dce8cd79ce`; base PR #163 head `2cac52e8f04b13afb2f4336f97abd450e0bdc771` | Draft/open | Adds standalone 952 controller and engine pitch-only handoff; app adapter remains absent |

PR #150's current head is one documentation commit ahead of the SHA used as PR #163's base. The functional candidate lineage is therefore related, but the latest branch heads are not identical.

### 10.2 Exact-head CI status

| Candidate | Workflow/run | Result | What it proves |
|---|---|---|---|
| PR #150 head `8d22de1...` | host validation #52350698198 | PASS | Host validation on PR #150 exact head |
| PR #150 head `8d22de1...` | user-patch persistence #52350698124 | PASS | Storage/persistence harness on PR #150 exact head |
| PR #163 head `2cac52e...` | host validation #52343193408 | PASS | Host validation on exact PR #163 head |
| PR #163 head `2cac52e...` | target workflow #52343193467 | target job PASS; FM1Kit audit job CANCELLED | Target package built; complete package/recovery audit is not proven on this exact head |
| PR #165 head `cb5c1a5...` | host validation #52355139135 | PASS | Host validation on exact PR #165 head |
| PR #165 head `cb5c1a5...` | user-patch persistence #52355139033 | PASS | Persistence harness on exact PR #165 head |
| PR #165 head `cb5c1a5...` | target workflow #52355139103 | target job PASS; FM1Kit audit job CANCELLED | Target package built on exact PR #165 head; full package/recovery audit not proven |

The PR #165 target package is recorded as 616,895 bytes with SHA-256 `223e28a1ebc15cb37036327fa65396328fe0a94b20721b1543f4d6be4a8ace69`. The workflow's overall conclusion is failure because the separate FM1Kit audit job was cancelled; do not describe the complete workflow as green. The earlier PR #163 body references a successful FM1Kit audit for older commit `c34bc3a9574aeda7fa826898dac6ed3a1d7c1c96`; that older result is not exact-head evidence for `2cac52e...` or `cb5c1a5...`.

### 10.3 Branch divergence from current main

GitHub compare results:
- PR #150 head vs current `main`: candidate has 725 commits not in main; current main has 31 commits not in the candidate.
- PR #165 head vs current `main`: candidate has 766 commits not in main; current main has 31 commits not in the candidate.

The 31 main-side commits include later FM1LINK sole-input auto-selection, preservation/migration of explicit no-input selection, and standalone WebPlayer source/bundle updates. These are not merely irrelevant metadata: they affect the current WebPlayer/MIDI user path and need a deliberate source-level reconciliation before any final candidate integration. Do not solve this by blind merge or assume the older candidate branch is current.

### 10.4 Engineering conclusion and next gate

The 952 controller has advanced:
- permanent P1-1 911 regressions are in the canonical suite;
- the 952 helper is host-tested, including source/channel ownership and capacity cases;
- `M55_EVT_NOTE_PITCH` is present in the target-built engine and preserves the 911 envelope during mono pitch handoff.

But the standalone `m55_952_ctrl.c` is not linked into the app firmware. The opt-in configuration surface and app/MIDI adapter are still missing. Therefore this is **engine/host-tested plus target-package-built**, not a completed FM-1 mono-retrigger feature.

Next order:
1. reconcile the 31 main-side commits against the PR #150/#163/#165 candidate line, especially FM1LINK auto-selection and WebPlayer bundle parity;
2. run the FM1Kit package/recovery audit to completion on exact PR #165 head;
3. only then design and test the app/MIDI adapter and opt-in config, preserving default OFF and all factory patch OFF states;
4. run host and target evidence again on the resulting exact head;
5. keep physical mapping, hardware audio and flash gates separate.

No code, tests, PR metadata, firmware, hardware or license changed in this status audit. No merge or flash is performed or authorized.


## 11. Follow-up implementation evidence — per-patch 952 mode and app ownership integration

**Latest exact PR #165 head:** `388bb1459ca39ce25eb2c099101752692856f95c`  
**Status:** Draft; host and target build proven on this exact head; FM1Kit static package/recovery audit queued.

### 11.1 Current source blobs

| File | Blob | Role |
|---|---|---|
| `firmware/app/app.c` | `6e5b3b68a0aab434a9031d7748754b5a93e61933` | Patch-local config activation, owner transition routing, pitch-only handoff, deferred config and panic reset |
| `engine-c/m55_dsp.h` | `4afce553259cb7b024a50655f93927de15d39146` | Patch-level 952 enums/fields and mono pitch event |
| `engine-c/m55_dsp.c` | `3db0fd61c5204c5a464c0476fdedb723af3c0e66` | Patch sanitization and pitch-only event handling |
| `engine-c/modules/m55_952_ctrl.h` | `8752a37743039205c092dc3bbf88668126b10ce4` | Bounded priority selector interface |
| `engine-c/modules/m55_952_ctrl.c` | `3a21710a1cc17451affcbd365e8bef133335df43` | Per-pitch owner refcounts, priority and retrigger selection |
| `firmware/app/user_patches.c` | `7327ccc5780fa90c17da468554b1b0b3fe634f35` | Schema-4 save/load and schema-1/2/3 migration |
| `firmware/app/factory_patches.c` | `9d5ee59efd430d8c2a8d16d28e9d85d5f26b2406` | Factory OFF defaults |
| `firmware/sync_engine.py` | `4f4be2e700ead686082d0f3ff4bc3bfb1c7a4e93` | Stages 952 module and header for target build |
| `firmware/app/fm1.toml` | `46cc2ccec07ca6f208c97283a4861bfa28edd860` | Links `dsp/m55_952_ctrl.c` into native app |
| `firmware/app/tests/panic_ownership_harness.c` | `9aec9b4f9e93a8dedc33326ae4270f9f25366289` | App-level 952 routing, same-pitch transport owner isolation and both panic orderings |
| `firmware/app/tests/cc_handoff_harness.c` | `d2bda2a49a680980ae977ab122ea7d974b01df34` | Links helper while testing app CC handoff |
| `firmware/app/tests/user_patches_harness.c` | `474a205d6f67524bc980f96fa390651ac6726fdc` | Schema-4 round-trip and schema migration tests |
| `firmware/generate_factory_patches.py` | `bb8e8e2e38cf357c03771817cd88fbfcc20cbc1d` | Regenerated factory output preserves OFF / LOW / ANY_NEW_KEY defaults |

### 11.2 Ownership integration

- `note_owners[128][12]` remains the source of truth for 96 app owner tokens.
- The helper stores only per-pitch reference counts and last-note ordering. It receives one increment/decrement only after the app has accepted the corresponding source-owner transition.
- The helper therefore does not attempt to reinterpret USB/BLE/TRS/local/sequencer/arpeggiator source identities.
- A patch configuration change is deferred while any owner remains held; it is applied only after the old owner set is empty.
- A final gate release uses the existing critical Note Off path. A pitch-only handoff uses the non-critical event path; if that event cannot be queued, the app requests the existing global panic rather than leaving the engine voice inconsistent with the owner table.
- The panic reset clears the helper alongside the app ownership tables. The existing two-sided main-loop/audio panic barrier remains in force.

### 11.3 Per-patch configuration and storage

- Patch fields: `m55_952_mode`, `m55_952_priority`, `m55_952_retrig_rule`.
- Factory slots are explicitly OFF and locked OFF in the 952 panel page.
- INIT and user slots expose OFF/MONO RETRIG, LOW/HIGH/LAST and NONE/ANY NEW KEY/NEW EXTREME.
- Schema 4 stores the settings. Schema 3/2/1 migration defaults all old patches to OFF / LOW / ANY_NEW_KEY in RAM. Migration does not write flash until an explicit SAVE.
- No global settings object controls this feature.

### 11.4 Exact-head evidence

- Host validation run `52361435895`: PASS.
- Persistence/storage run `52361435894`: PASS, including schema-4 round-trip, schema-3, schema-2 and schema-1 migration, corrupt-record rejection and fail-closed behavior.
- PI32v2 target package run `52361435959`: target build PASS.
- App-level `M55-952-APP-01`: PASS for first gate, ANY_NEW_KEY retrigger, LOW priority, pitch-only handoff, final release and deferred patch-setting change.
- Additional app-level same-pitch transport-owner test: PASS; releasing one of two source tokens does not release the other source's still-held pitch.
- App-level panic ownership tests: both reset-before-audio and audio-before-reset orderings PASS.
- Canonical 911 and 952 C suites PASS.

Target package:
- `m55pocket.fwsc`: 616,895 bytes.
- SHA-256: `b38f16b402378c721928c70fed70477e2ecc3842865111bea518a0cec6908ce9`.
- Image: 183,136 B; RAM code: 3,752 / 32,768 B; RAM `.data+.bss`: 40,924 / 98,304 B; pool: 227,780 / 344,064 B.

The separate FM1Kit static package/recovery audit remains queued (latest job #161954636634). No hardware flash, physical validation or PI32v2 WCET proof is claimed.


## 12. Superseding exact-head audit status — 2026-12-28

The earlier statement in §11.4 that the FM1Kit audit remained queued is superseded by the completed exact-head run.

- PR #165 exact head: `388bb1459ca39ce25eb2c099101752692856f95c`.
- Host validation #52361435895: PASS.
- User-patch persistence #52361435894: PASS.
- Target package job #161954119808 in run #52361435959: PASS.
- FM1Kit static package/recovery audit job #161954636634 in the same run: PASS.
- Target package SHA-256: `b38f16b402378c721928c70fed70477e2ecc3842865111bea518a0cec6908ce9` (616,895 bytes).

The current PR #165 head includes the app-level 952 owner routing, pitch-only handoff, panic ownership tests and schema-4 persistence path. This supersedes older PR #165 snapshots that described the helper as not yet linked into the app. The remaining evidence boundary is unchanged: target-toolchain and static audit evidence are not physical FM-1 validation, WCET proof or authorization to flash.

Central evidence records are indexed in Interspecs under `M55-952-001`, `M55-PERSIST-001`, `M55-FWBUILD-001` and `M55-AUDIT-001`.
