# Moog Control Room — integrated action plan and cross-project decisions

**Date:** 2027-01-02  
**Status:** Control Room coordination decision; documentation only  
**Control Room base:** `audit/control-room-baseline-2027-01-02` at `6d575039140354a9d1cb02845e068457eb3a02f8`  
**Action-plan branch:** `audit/control-room-action-plan-2027-01-02`  
**Primary firmware candidate:** PR #239, `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`

## 1. Executive decisions

1. PR #239 remains the only primary integrated firmware candidate for the current v1.05 evaluation. It remains Draft/HOLD and is **NOT APPROVED FOR FLASH**.
2. PR #241 is retained only as a historical comparison. It is not a separate integration step.
3. No candidate firmware branch is to be modified directly as part of this coordination plan. Corrections and additional tests must be prepared on separate branches and reviewed against the candidate baseline.
4. Firmware owns firmware state transitions, sequencer lifecycle, factory-bank integration and target package identity.
5. MIDI owns USB/BLE transport behaviour, device enumeration acceptance, MIDI source ownership, disconnect cleanup, controller mapping and physical MIDI test design. It does not independently rewrite firmware sequencer logic.
6. WebPlayer owns browser UI/runtime and browser-to-firmware parity evidence. Browser tests do not establish physical FM-1 controller behaviour.
7. Patchframework owns patch schema, semantic validation and candidate-to-factory promotion evidence. Factory promotion and persistent slot changes remain separate owner decisions.
8. The native C11 validator and SPSC queue are M55 firmware architecture work. They are not an independent DAW and do not become an InterSpecs runtime dependency.
9. InterSpecs owns generic cross-project contracts, terminology, evidence classes and reusable test vectors. Product-specific runtime, mappings, DSP, patch semantics and queue implementation remain in their owning repositories.
10. The M55 DAW/AUv3 route is not a proposal to build a standalone DAW. The current documented target workflow is physical FM-1 control → RemoteFM1 iOS app → M55 core/package running in RemoteFM1 → AUv3 host route in GarageBand. The M55 `.rfm1` core/package, native FM-1 `.fwsc` firmware and browser WebPlayer are distinct deliverables. The route remains unproven end-to-end for M55.

No merge, flash, release, deployment, licence change, branch deletion or persistent factory-bank change is authorized by this plan.

## 2. Current evidence and blockers

### 2.1 PR #239

Baseline: `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`

Reported exact-head runs:
- `53258819678` — full host suite: SUCCESS.
- `53258819706` — FM-1 host acceptance: SUCCESS.
- `53258819658` — user-patch/settings persistence: SUCCESS.
- `53258819655` — target package workflow: SUCCESS for target build; FM1Kit repeated audit job was queued in that run. Byte-identical FWSC package evidence is available from the code-identical earlier package run described in the PR.

These are host/package results, not physical FM-1 acceptance.

The separate final pre-flash audit reports:
- BLE status/lifecycle: PARTIAL; advertising state and timeout not fully demonstrated.
- USB MIDI and note ownership: PARTIAL; host ownership tests are useful, physical USB enumeration is absent.
- BPM focus lifecycle: FAIL; focus can remain active after preset selection or HOME transition.
- Factory bank: PARTIAL; 35 patches render and migration tests exist, but all 35 sequencer records have not been exhaustively checked.

**Decision:** no flash. The BPM-focus lifecycle is a concrete functional blocker. The other partial areas remain acceptance gaps, not presumed passes.

### 2.2 Native C11 validator / SPSC handover

Handover document:
`docs/design/M55_CONTROL_ROOM_HANDOVER_2027-01-02.md`

Handover commit:
`c8c0e0d2e1e665ae4bfb0dc8639147c5a38fade6`

Current TSan branch head in the handover:
`d88087e1b770c3ccadfaf74d8824dff6f7279975`

Reported host evidence:
- Policy Run 3: `53258471974`, strict O2 and ASan/UBSan pass.
- TSan Run 6: `53260622063`, wrapper and baseline pass under strict `-Werror`, no warning and no TSan race report.
- Offline GCC 14.2.0 bundle integrity: 9/9 source blob SHA-1 and 9/9 SHA-256 verified.

Open items:
- Actual offline GCC 14.2.0 execution and raw logs: NOT-RUN.
- Main gates G1–G3: NOT-VERIFIED.
- FM-1 target T1 (atomic lock-free properties and real-time suitability): NOT-VERIFIED.
- Full validator/commit transaction review: OPEN.
- H3 remains NOT VERIFIED; protected checklists remain unchanged.

**Decision:** accept the architecture as a review candidate only. Do not integrate it into main or make it a mandatory release gate until the open evidence and transaction review are complete.

### 2.3 InterSpecs and RemoteFM1/AUv3 boundary

InterSpecs PR #21 is documentation-only, Draft/Open, based on PR #19. Its current head is `326a38e3d7e5f37d4c2e4ed89882185a7fb6c3ba`.

The owner-confirmed intended DAW route recorded there is:
**physical FM-1 → RemoteFM1 iOS app → M55 instrument/core running in RemoteFM1 → AUv3 in GarageBand on iPhone.**

Do not describe this as building a new DAW or a new AUv3 host. The M55-side missing work is the compatible M55 core/package and its adapter, mappings and acceptance evidence. The external RemoteFM1 AUv3 implementation is a reference/integration target, not proof of an M55 `.rfm1` package.

Keep these separate:
- M55 native firmware package: `.fwsc`.
- M55 RemoteFM1 core/package: `.rfm1`.
- M55 WebPlayer: browser runtime; not an AUv3 package.
- AUv3 instrument: MIDI/control input and generated audio output.
- AUv3 effect: host audio input, processing and audio output.

Historical 2026-12-16 owner-reported RemoteFM1 Bluetooth evidence (keys, audio, presets and REC path worked; full encoder/button mapping incomplete) must remain distinct from stock FM-1 V16 USB-MIDI observations. Neither proves complete two-way panel support or the M55 `.rfm1`/GarageBand chain.

## 3. Workstream ownership and execution order

### WS-FW — M55 Firmware and Architecture

**Owner:** Firmware workshop  
**Primary repo:** `moog55`

Responsibilities:
1. Investigate and propose the BPM-focus reset fix for preset selection and HOME transitions, plus all equivalent lifecycle exits.
2. Add regression tests proving K1 returns to the selected step parameter after focus exit/reset and Moog 960 behaviour is unchanged.
3. Verify firmware version label/code and target package identity for any proposed successor candidate.
4. Preserve firmware MIDI enumeration and existing source ownership behaviour.
5. Complete the native C11 validator/SPSC work package described in section 5.

Do not change PR #239 candidate branch directly. Use a separate repair branch based on the exact candidate SHA, and identify every ported change.

### WS-MIDI — M55 MIDI Controller and Transport

**Owner:** MIDI workshop  
**Primary repo:** `moog55`; generic contract proposals go to `fm1-interop-specs`.

Responsibilities:
1. Validate BLE lifecycle states: disabled, advertising, connecting, connected, disconnect and timeout/retry.
2. Validate physical USB-MIDI device enumeration before and after BLE activation, disconnect and reconnect.
3. Validate source-scoped note ownership: disconnecting BLE must not release USB/local/sequencer-owned notes, and vice versa.
4. Review event parser, running status/realtime handling, queue overflow, panic and RESYNC behaviour.
5. Validate physical controller semantics separately for stock FM-1 V16 and RemoteFM1 custom firmware. Do not infer one profile from the other.
6. Review Pattern BPM physical interaction and confirm actual button labels before ENV is accepted as the definitive shortcut. Firmware remains owner of BPM lifecycle code.
7. Return generic, product-neutral contract gaps to InterSpecs; keep M55 mapping/runtime implementation in `moog55`.

### WS-WEB — M55 WebPlayer

**Owner:** WebPlayer workshop  
**Primary repo:** `moog55`.

Responsibilities:
1. Keep PR #213/#215 controller profile and UI ancestry explicit.
2. Reconcile PR #233 Pattern BPM behaviour with firmware focus lifecycle and test reset cases on browser side.
3. Prove browser behaviour only at the browser level; do not claim physical MIDI control from browser tests.
4. Keep patch bank/editor integration and firmware parity tests explicit.
5. Do not treat PR #195 or any isolated feature branch as integrated unless exact source ancestry is proven.

### WS-PATCH — Patchframework and Factory Bank

**Owner:** Patchframework workshop  
**Primary repo:** `moog55`.

Responsibilities:
1. Continue PR #237 as a Draft validator candidate; verify exact-head CI.
2. Extend batch coverage to candidate records from PRs #228 and #232, after confirming exact files and ancestry.
3. Formalize stable ERROR/WARN/INFO semantics and diagnostics without weakening checks.
4. Review JS/C validation parity and release-gate integration.
5. Validate all 35 factory sequencer records and keep candidate validation, factory promotion, slot allocation, firmware integration and physical audition as separate states.
6. Keep the validator ADR accepted in principle only; no normative or mandatory release-gate claim yet.

### WS-REMOTE — M55 RemoteFM1 / AUv3 core integration

**Owner:** M55 Firmware/Architecture workshop, coordinated with MIDI workshop  
**Primary repo:** `moog55`; InterSpecs provides neutral contracts only.

Responsibilities:
1. Treat Moog issue #208 and PRs #143–#145/#147 as the M55 RemoteFM1 implementation lineage to reconcile.
2. Establish exact current branch ancestry and determine what protocol adapter, runtime adapter, core glue and packaging already exist.
3. Specify the actual `.rfm1` package/core target and compatibility with RemoteFM1; do not conflate it with `.fwsc` or WebPlayer.
4. Validate panel protocol capability negotiation and supported subsets; preserve the distinction between stock V16 and RemoteFM1 custom firmware.
5. Keep AUv3 instrument and effect roles separate; do not add an audio-effect path unless M55 has an explicit supported audio-input contract.
6. Build and inspect a real M55 `.rfm1` package before making package/host claims.
7. Plan physical RemoteFM1 and GarageBand acceptance separately, with exact app/iOS/host/build identities.

This is a M55 core integration workstream, not a standalone DAW project.

## 4. InterSpecs decisions and cross-project rules

Repository: `d5vnphr62h-lang/fm1-interop-specs`.

1. InterSpecs remains a neutral contract/evidence repository, not a shared product runtime.
2. Reusable generic concepts include transport-specific decoding, normalized MIDI events, source/connection identity, bounded buffering, concurrency ownership, source-scoped disconnect cleanup, deterministic overflow recovery and resynchronization.
3. Product-specific queue implementation, M55 MIDI profile, parameter/CC map, DSP, patch semantics, RemoteFM1 adapter and firmware logic remain in `moog55`.
4. FM1UNE PR #77 may be reviewed as an independent implementation reference. Do not copy its runtime or FM Tune-specific CC meanings into M55.
5. InterSpecs v0.2/v0.3 SysEx framing is not required for ordinary M55 Note/CC/pitch-bend/clock/transport or RemoteFM1 panel integration. Do not retrofit v0.3 DATA/ACK/NACK framing into the RemoteFM1 protocol.
6. If a generic SPSC/concurrency contract is proposed for InterSpecs, express it as transport-neutral producer/consumer and bounded-queue invariants. Do not standardize M55-specific C structs, capacities, memory layout or implementation.
7. Every cross-project test reference must retain runner project, exact tested commit, test layer and explicit non-claims. Central fixture tests do not certify downstream production adapters or hardware.
8. Keep InterSpecs PR #21 Draft. Keep PR #18 and #19 Draft unless their owners separately review and authorize state changes. No merge is requested by this plan.

## 5. Native C11 validator / SPSC action gates

The architecture workshop must complete these in order:

**A. Offline compiler execution**
- Execute the verified nine-file source bundle with the actual offline GCC 14.2.0 host.
- Preserve exact compiler identity, commands, raw build/run logs, exit codes and SHA-256 manifest.
- Separate strict C11 `-Werror`, O2 policy, ASan/UBSan, and TSan wrapper/baseline results.

**B. Main gates G1–G3**
- Run the exact existing gate commands on the intended base/commit.
- Report each independently with exact SHA and logs.
- Do not modify protected checklists to manufacture a pass.

**C. FM-1 target T1**
- Prove target atomic lock-free properties using the actual FM-1 target toolchain and target evidence.
- Assess callback boundedness and real-time suitability.
- Host sanitizer/TSan evidence cannot satisfy T1.

**D. Validator transaction review**
- Verify validation occurs before sanitization and before enqueue.
- Verify registry/policy evaluation, report consistency and commit eligibility apply to the exact candidate.
- Verify `m55_engine_try_set_patch()` is called only after all checks pass.
- Verify validation failure and queue-full preserve UI snapshot, `patch_head` and `patch_tail`.
- Verify UI snapshot changes only after successful enqueue.
- Preserve existing queue; no second queue, persistence, SAVE or flash side effects.

**Decision gate:** only after A–D are reviewed may Control Room consider a proposal for integration or release-gate status. Until then the validator is an architecture candidate, not a mandatory release gate.

## 6. PR #239 pre-flash remediation sequence

1. Firmware workshop prepares a separate BPM lifecycle repair branch from exact PR #239 SHA.
2. MIDI workshop independently completes BLE lifecycle and USB enumeration/source-ownership test design and available host tests.
3. Patchframework workshop completes full 35-patch sequencer-record validation.
4. Firmware/MIDI jointly review interactions and confirm no duplicate ownership or conflicting reset logic.
5. Run all relevant host, persistence, target-package and static package checks on one exact integrated successor HEAD.
6. Recalculate and independently verify artifact SHA-256.
7. Control Room performs source/ancestry/evidence review.
8. Only after all software gates pass may owner-authorized physical L4 acceptance be scheduled.

No flash is permitted before step 8 is completed and explicitly approved by the owner.

## 7. Required workshop handoff format

Every material workshop update must create/update a durable note in its owning repository and report:
- workstream and repository;
- branch and full HEAD SHA;
- PR/issue and base SHA;
- inspected/changed/decided items and rationale;
- exact test commands, run IDs, environment and tested SHA;
- unrun/unobserved tests marked NOT-RUN/NOT-OBSERVED;
- remaining risks and dependencies;
- link to this Control Room plan.

The Control Room independently checks branch/HEAD and evidence before updating status. Workshop recommendations do not authorize merge, flash, release or persistent data changes.

## 8. Immediate priorities

**P0 — prevent unsafe flash:** PR #239 BPM-focus reset; BLE lifecycle and USB enumeration gaps; full factory sequencer-record validation.

**P1 — stabilize shared architecture:** native C11 offline compiler, G1–G3, T1 and transaction review; source-aware MIDI queue/router contracts.

**P2 — converge WebPlayer and firmware control:** controller profile, Pattern BPM interaction, HOME/patch reset parity and branch ancestry.

**P3 — establish RemoteFM1 core path:** reconcile #143–#145/#147, define/build M55 `.rfm1`, then plan GarageBand acceptance.

**P4 — generic cross-project alignment:** InterSpecs contract/evidence updates only where a demonstrable generic gap exists. Do not make InterSpecs a dependency for M55 product code.

## 9. Explicit non-authorizations

This action plan does not authorize:
- merge of any PR or branch;
- firmware flash or release/deployment;
- modification of the PR #239 candidate branch;
- persistent factory-bank reorder or slot reassignment;
- licence/author metadata changes;
- branch deletion;
- changes to protected checklists.

**Control Room conclusion:** proceed with parallel, ownership-separated remediation and evidence collection. Integrate only after exact-head evidence converges. PR #239 remains Draft/HOLD and NOT APPROVED FOR FLASH.
