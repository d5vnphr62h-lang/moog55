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
- the event ring reserves its final 16 usable entries for Note Off; if even that region fills, an audio panic flag is raised;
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
| `engine-c/m55_dsp.h` | `5451318e9a9fa940e6a0b0729e50f45285f4334f` | Event ring capacity 128, critical reserve 16; target queue explicitly assumes single-core PI32v2 SPSC and warns not to enable CPU2/add another producer without replacing this path |
| `engine-c/m55_dsp.c` | `429a17fc857c641547cfbd383d84dd7da05ce94b` | Non-critical events are rejected when free slots reach the critical reserve; critical API accepts Note Off only; dropped counters are producer-owned |
| `engine-c/test_spsc_threads.c` | `9f22042df5b837cf4da6f07ff80a101bca71e51d` | Host pthread stress test exercises 50,000 events and 50,000 patch updates |

### Refined conclusions

1. The 16-entry reserve is a real engine-level admission rule, not just documentation. It is implemented in the queue push path.
2. The firmware app adds source ownership above the engine queue. One engine gate is maintained per pitch while multiple local/external owners can hold it. This is different from Roland's per-activation voice handles.
3. When even critical Note Off enqueue fails, the app requests a global panic. The audio side discards stale queued events before closing voice gates; the main-loop side clears ownership and emits external releases. This is a two-sided recovery barrier, but it is not the FM Tune session-generation recovery coordinator.
4. The PI32v2 SPSC implementation is explicitly single-core. The header warns that adding CPU2 or another producer requires replacing the synchronization path. Interspecs must not prescribe one lock-free queue recipe for all projects.
5. The host pthread SPSC test is concurrency stress on the host implementation. It does not prove the PI32v2 interrupt/critical-section behavior or physical USB/BLE timing.

The first note's proposed shared principles remain valid, with this added qualification: **queue concurrency topology and synchronization must be proven per target**. A common SPSC label is not sufficient if producer count, ISR priority, CPU count or memory model differs.

