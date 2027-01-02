# M55 USB/BLE integration and FM-1 hardware acceptance audit

**Date:** 2027-01-02  
**Repository:** d5vnphr62h-lang/moog55  
**Candidate:** PR #239 — Draft / HOLD  
**Audited candidate HEAD:** `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`  
**Audit branch base:** same exact SHA  
**Scope:** source and CI evidence review; no flash, merge, release, deployment or firmware behavior changes.

## 1. Executive result

The candidate contains the firmware-side BLE peripheral re-enable/status screen, source-aware note ownership, and Pattern BPM focus described below. Exact-head host tests establish software behavior for the tested fixtures, but they do **not** establish physical USB enumeration, BLE advertising/pairing, transport MIDI traffic, simultaneous USB/BLE isolation, reconnect recovery, or physical control legends. Those remain **NOT-RUN** until the owner approves a firmware version for hardware testing.

The strongest architecture conclusion is that M55 already has source-token note ownership and per-source release paths. This is not yet equivalent to proving independent ownership for arbitrary multiple endpoints of the same transport class: the source token scheme is class/channel based. The actual USB/BLE overlap and disconnect scenario must be exercised on hardware.

## 2. Exact refs and dependencies

| Item | Ref | Role / disposition |
|---|---|---|
| M55 integrated candidate | PR #239, branch `firmware/m55-next-2027-01-02`, HEAD `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d` | Primary integration target; Draft/HOLD; unchanged by this audit |
| BLE peripheral pairing | PR #223, `firmware/home-ble-pairing-2027-01-02`, source head `a1cec6a5f23fd774b2dc05acdf769a632f12ed42` | Ported into #239 |
| Pattern BPM UX | PR #231, `firmware/m55-sequencer-bpm-ux-2027-01-02` | Ported into #239; firmware workshop owns logic |
| Factory bank | PR #229 | 35 factory patches; not modified here |
| Patch Matrix tests | PRs #235/#236 | Test-only renderer coverage |
| WebPlayer controller profile | PR #213 | Separate WebPlayer branch; M55 profile, not physical proof |
| WebPlayer integrated candidate | PR #215 | Separate WebPlayer branch; Chromium proof only |
| WebPlayer BPM counterpart | PR #233 | Separate branch; must be reconciled before claiming firmware/WebPlayer parity |
| InterSpecs | fm1-interop-specs PR #22 | Applicability note only; no normative spec change |
| Generic native/router reference | fm1une PR #77 (consolidates #68/#70) | Reusable contract/reference only; not M55 implementation |

PR #239 base branch is `feature/m55-patch-matrix-phase1-2027-01-02` at `d486be09f8c4175ca8187901fc26bea29941cacf`. Its head is `firmware/m55-next-2027-01-02` at the audited SHA above. PR #239 remains open and Draft.

## 3. BLE lifecycle and UI

### Source-confirmed design

The candidate uses FM-1 as a **BLE-MIDI peripheral**, advertising to a phone/computer. It does not enable the optional BLE central scan role. The pinned platform API distinguishes:
- `plat_ble_state()`: stack state;
- `plat_ble_radio()`: radio/advertising readiness;
- `plat_ble_linked()`: established link;
- `plat_ble_connected()`: connected MIDI state/subscription;
- `plat_ble_enable(1)`: enable/re-enable peripheral behavior.

HOME long press uses an 800 ms threshold, calls `plat_ble_enable(1)`, and opens the dedicated Bluetooth status screen. Short HOME is deferred until release; a recognized long press suppresses the short action. `APP_BLE_AT_BOOT 1` is enabled. BLE release cleanup is debounced for 100 ms in the application source.

### Lifecycle evidence matrix

| State / transition | Firmware evidence | UI representation | Acceptance |
|---|---|---|---|
| BLE disabled | Platform OFF state is part of the documented state mapping | OFF | Source-reviewed; physical NOT-RUN |
| Advertising / pairing | Radio-ready + no linked client is used to infer pairing/advertising | PAIRING | Derived UI state; no dedicated platform “advertising” enum established here |
| Connecting | No separately proven platform CONNECTING event in reviewed API contract | UI may infer from intermediate link/radio state | **Not independently source-proven**; needs explicit state trace |
| Connected | Platform linked/connected state | CONNECTED | Source mapping reviewed; physical NOT-RUN |
| Disconnect | Host/device link snapshots and delayed drop handling | Returns to PAIRING/OFF according to platform state | Source-reviewed; physical NOT-RUN |
| Connection timeout | No distinct timeout callback/state confirmed in reviewed app/API evidence | Likely falls back to pairing/failed state | **Not independently proven** |
| Reconnect | HOME can re-enable peripheral; platform state is polled | PAIRING then CONNECTED if observed | Host-level behavior only; physical NOT-RUN |
| Failed start/recovery | FAILED / STARTING appear in state mapping; platform start/re-enable API documented | FAILED / STARTING | Recovery after actual stack failure not physically tested |

**Finding:** OFF, STARTING, FAILED and CONNECTED map to platform states; PAIRING is inferred from radio-ready without a linked peer. A distinct CONNECTING state and a real connection-timeout signal are not established by the reviewed evidence. Do not describe the UI as having eight independently firmware-reported states. Add timestamped transition traces or narrow the UI vocabulary if the platform cannot distinguish them.

### USB interaction

The app tracks USB generation separately from BLE host/device link state. BLE enable/disable does not, at source level, call a USB MIDI teardown API. This is not proof that the USB device remains enumerated across radio lifecycle changes. Physical enumeration is **NOT-RUN**.

## 4. USB-MIDI and enumeration

PR #239 CI reports host suite, FM-1 host acceptance, persistence and target package success on the exact candidate SHA. Those checks do not enumerate a physical USB device on a host computer.

| Scenario | Host evidence | Physical result |
|---|---|---|
| USB enumeration after boot | Not a physical USB host test | NOT-RUN |
| USB enumeration after BLE enable | No host-level proof of USB descriptor visibility | NOT-RUN |
| USB enumeration after BLE disconnect | No physical proof | NOT-RUN |
| USB enumeration after BLE reconnect | No physical proof | NOT-RUN |
| USB while sequencer runs | Firmware host logic only | NOT-RUN |
| USB while controller controls are used | Firmware/profile tests only | NOT-RUN |

The earlier report that FM-1 disappeared as a MIDI device remains a release-blocking hardware regression until repeated against the approved candidate. Record the OS/device manager view and USB MIDI port name before and after each BLE transition. Do not infer the cause from current source alone.

## 5. MIDI router, ownership and recovery

### M55 runtime evidence

At the audited app source:
- `note_owners[128][OWNER_BYTES]` is the authoritative internal note-owner bitmap.
- `midi_output_owners` separately tracks externally transmitted note ownership.
- `arp_midi_owners` and `arp_note_refcount` preserve MIDI source ownership while notes are routed through the arpeggiator.
- Sequencer and arpeggiator use reserved owner tokens 91 and 92.
- TRS source base is 48; local keys base is 64. USB and BLE source bases are declared in the routing code and must be preserved in the implementation-level review.
- `owner_change()` is idempotent for duplicate Note On from the same source. The engine receives a Note On only on zero-to-one ownership transition and Note Off only when the last owner releases the pitch.
- BLE host/device disconnects are independently tracked and release their source ranges after a 100 ms debounce.
- USB link generation is observed separately; reconnect generation is available as a cleanup trigger. Immediate physical-detach timing remains unproven.
- Queue release exhaustion requests a panic. Panic uses a two-sided barrier: ownership reset and audio-side flush must both finish before new Note Ons are accepted.

### Required scenario matrix

| Test | Source/sequence | Current evidence | Result |
|---|---|---|---|
| M1 | USB Note On, then BLE different pitch | Ownership architecture exists; no physical combined capture | NOT-RUN |
| M2 | Keep USB pitch held; disconnect BLE | Per-source BLE cleanup in source | Source-reviewed; hardware NOT-RUN |
| M3 | Verify USB pitch remains sounding | No physical evidence | NOT-RUN |
| M4 | Repeat with sequencer + BLE disconnect | Sequencer reserved owner is distinct | NOT-RUN |
| M5 | Repeat with local key + BLE disconnect | Local owner range is distinct | NOT-RUN |
| M6 | Same pitch from USB and BLE; release one source | Shared pitch gate is ref-counted by owner bitmap | Source-reviewed; hardware NOT-RUN |
| M7 | Duplicate Note On / velocity-zero Note Off | Idempotent ownership and Note Off path | Existing host/profile tests; physical NOT-RUN |
| M8 | Echo prevention between USB/BLE and host output | Separate input/output owner tables; no end-to-end physical echo capture | NOT-RUN |
| M9 | Parser reset / Running Status | Generic parser contract evidence is stronger in FM1UNE #77 / InterSpecs; M55 firmware parser reset needs exact source-specific test proof | NOT-RUN / no M55 claim |
| M10 | Realtime MIDI bytes during running status | Generic contract only unless M55 parser fixture proves it | NOT-RUN |
| M11 | Queue overflow and panic | M55 panic barrier exists in app source; exact-head overflow fixture evidence must be separately linked | Source-reviewed; test evidence not independently established in this audit |
| M12 | Disconnect then reconnect RESYNC | No explicit full state-snapshot/resync handshake established | NOT-RUN; do not claim protocol RESYNC |

**Important limitation:** source ownership tokens are fixed transport-class/channel tokens, not arbitrary persistent endpoint identifiers. If two independent BLE peers or two USB endpoints can be active concurrently, verify whether they collapse into one source token. If so, endpoint identity must be added before claiming isolation at that granularity.

### InterSpecs boundary

FM1UNE #77 consolidates #68/#70 and provides a useful reference for source-aware native CoreMIDI endpoint routing, parser reset, disconnect ownership cleanup, bounded queue and overflow propagation. It explicitly documents that its portable C router does not represent concrete endpoint IDs and is single-owner/single-thread, not ISR-safe. Treat it as a reference, not as M55 production code.

InterSpecs v0.3 is proposal-only / not implemented / not hardware-validated. Its USB-MIDI Event Packet and BLE-MIDI framing, reassembly, ACK/NACK and SysEx rules are generic transport proposals. Ordinary M55 MIDI 1.0 Note/CC/clock traffic does not require adopting that SysEx framing. Reuse only generic lifecycle, bounded-buffer and test principles. Keep M55 channel maps and parameter semantics in moog55; do not import FM Tune pitch/DSP/CC semantics.

## 6. Controller and Pattern BPM interaction

The integrated PR #239 description and host acceptance evidence state:
- ENV toggles Pattern-only BPM focus.
- K1 adjusts BPM, clamped to 30–300.
- SEL exits focus.
- K1 returns to selected-step note editing.
- Moog 960 clock-Hz behavior is unchanged.

The source-level BPM audit says K1 is the step-note editor outside focus and that the 960 has a separate Hz-based control model. Firmware workshop owns this logic; this report does not modify it.

**Physical label gate:** the audit explicitly treated ENV as a candidate and required inspection of the exact FM-1 panel legends/artwork before final acceptance. No physical panel photograph/inspection was available in this audit. Therefore ENV is **not approved by this audit** as the final shortcut label.

| Test | Expected | Result |
|---|---|---|
| Pattern editor, focus off: K1 changes selected note only | Note edit; BPM unchanged | Host acceptance reported PASS |
| ENV activates focus | BPM focus visible | Host acceptance reported PASS |
| Focus on: K1 changes BPM only | 30–300; note unchanged | Host acceptance reported PASS |
| SEL exits focus | Focus off; K1 resumes note editing | Host acceptance reported PASS |
| HOME / patch change while focus active | No stale/ambiguous focus state | Requires explicit transition test evidence; NOT-RUN here |
| PLAY / STOP / REC during focus | Transport/recording unaffected | Host report covers patterns/transport generally; focused physical control sequence NOT-RUN |
| Moog 960 | Existing Hz behavior unchanged | Host evidence says 960 unchanged; physical NOT-RUN |
| Physical legends | ENV label matches selected shortcut | NOT-RUN; owner panel inspection required |

## 7. WebPlayer and DAW/AUv3

| Component | Status |
|---|---|
| M55 MIDI controller firmware | Controller event generation exists; physical USB/BLE acceptance pending |
| WebPlayer M55 profile (#213/#215) | Explicit profile and Chromium tests; physical USB/BLE and iOS Safari acceptance pending |
| WebPlayer BPM (#233) | Separate candidate; must be reconciled with integrated #215 and firmware #239 |
| Native iOS CoreMIDI host | FM1UNE #77 is a reference implementation/candidate, not a M55 host integration |
| AUv3 instrument | No working M55 AUv3 instrument target demonstrated |
| AUv3 effect | No working M55 AUv3 effect target demonstrated |
| GarageBand end-to-end | Not proven |

Chain status:

`FM-1 → USB/BLE MIDI → iOS CoreMIDI/Web MIDI host → M55 AUv3 instrument → audio out`

- FM-1 MIDI source: firmware support exists; physical enumeration/advertising/traffic not proven.
- Transport to iOS: Web MIDI is unavailable in iOS Safari; native CoreMIDI host route is a separate implementation requirement.
- DAW host bridge: no complete M55 CoreMIDI-to-AUv3 host bridge evidenced.
- M55 instrument AUv3: missing.
- Audio output in GarageBand: missing end-to-end evidence.
- AUv3 effect is a distinct audio-in/audio-out target, not an instrument substitute.
- WebPlayer is a browser application, not an AUv3 component.
- PR #197 remains architecture/documentation research only.

No GarageBand compatibility claim is justified.

## 8. Physical FM-1 hardware acceptance protocol

**Precondition:** only run after owner explicitly approves the exact firmware version and package SHA-256. Do not flash as part of this audit. Record the currently installed version before changing anything.

For every row record: firmware version, package SHA-256, FM-1 serial/board identifier as permitted, host OS/device, cable/adapter, paired peer, setup, expected, observed, PASS/FAIL/BLOCKED, timestamp, photo/log evidence reference and tester.

| ID | Test setup / action | Expected behavior | Result now |
|---|---|---|---|
| H01 | Boot FM-1, USB-C to host, inspect MIDI device list | Stable M55 MIDI input/output enumerated | NOT-RUN |
| H02 | Send USB Note On/Off from host | Correct pitch/velocity, no stuck note | NOT-RUN |
| H03 | Hold HOME ≥800 ms; inspect BLE scan | FM-1 advertises as BLE-MIDI peripheral | NOT-RUN |
| H04 | Pair/connect phone or computer | Connection screen transitions to connected state | NOT-RUN |
| H05 | Send BLE Note On/Off | Correct pitch/velocity, no stuck note | NOT-RUN |
| H06 | Hold USB note A; hold BLE note B; disconnect BLE | B releases; A remains sounding | NOT-RUN |
| H07 | Same pitch held from USB and BLE; release USB only | Pitch remains until BLE also releases | NOT-RUN |
| H08 | Repeat H06 with sequencer active | BLE cleanup does not stop/release sequencer notes | NOT-RUN |
| H09 | Repeat H06 with local FM-1 key held | BLE cleanup does not release local key | NOT-RUN |
| H10 | Disconnect/reconnect BLE repeatedly | No duplicate/stuck notes; state returns to connected | NOT-RUN |
| H11 | Observe USB MIDI device list through H03–H10 | USB MIDI remains enumerated and usable throughout | NOT-RUN |
| H12 | Start/stop/record pattern; use BPM focus | ENV/K1/SEL behavior correct; PLAY/STOP/REC remain clear | NOT-RUN |
| H13 | Inspect physical panel legends against BPM shortcut | Shortcut label is physically accurate and discoverable | NOT-RUN |
| H14 | Run Moog 960 sequence and manipulate controls | Existing Hz/960 behavior unchanged | NOT-RUN |
| H15 | Inject dense MIDI/realtime traffic; exercise overflow recovery | No permanent stuck note; panic barrier recovers cleanly | NOT-RUN |

Attach raw MIDI logs for USB and BLE separately and together. Capture OS MIDI-device lists before BLE activation, while connected, after disconnect and after reconnect. Photograph the physical controls and status screen. Do not use a screenshot of a WebPlayer simulation as proof of hardware behavior.

## 9. Joint findings / ownership

| Finding | Owner | Required action |
|---|---|---|
| BLE CONNECTING and timeout state are not independently evidenced | M55 firmware owner | Expose real platform transition or document UI inference; add transition tests |
| USB enumeration continuity is unproven | M55 firmware + hardware tester | Execute H01/H03/H10/H11 and attach OS logs |
| Multiple-source note isolation | M55 MIDI owner | Execute H06–H09 including same-pitch overlap |
| Endpoint identity granularity | M55 MIDI owner | Confirm whether multiple same-class endpoints can coexist; add endpoint token only if supported/required |
| Parser Running Status/realtime | M55 MIDI owner + InterSpecs owner | Add M55-specific parser fixture; use InterSpecs as generic contract only |
| RESYNC handshake | M55 MIDI owner | Define only if state reconstruction is needed; current source evidence does not establish a full handshake |
| ENV physical legend | Firmware workshop + owner | Inspect physical FM-1 legends before final shortcut acceptance |
| BPM lifecycle on HOME/patch change | Firmware workshop | Add explicit focus-reset/retention tests; no logic change from this audit |
| WebPlayer parity | WebPlayer owner | Reconcile #215 and #233 with #239; test iOS native bridge separately |
| AUv3 / GarageBand | DAW/AUv3 owner | Implement and prove M55 AUv3 instrument + host route; effect remains separate |

## 10. Acceptance decision and next steps

**Current disposition: software architecture reviewed; physical integration not accepted yet.**

1. Keep PR #239 Draft/HOLD and unchanged.
2. Resolve/trace BLE CONNECTING and timeout semantics; ensure UI distinguishes only states the platform can support.
3. Confirm USB MIDI enumeration through BLE lifecycle using physical OS logs.
4. Execute the simultaneous-source hardware protocol H06–H09 with USB/BLE/local/sequencer and same-pitch overlap.
5. Add exact M55 parser/queue fixtures for Running Status, realtime, overflow and disconnect; avoid attributing generic InterSpecs/ FM1UNE coverage to M55.
6. Verify HOME/patch transitions and PLAY/STOP/REC during BPM focus; inspect physical legends before accepting ENV.
7. Reconcile WebPlayer #215/#233 with #239; separately plan native CoreMIDI/AUv3 work.
8. Only after owner-approved firmware and package hash, schedule physical testing. No flash is authorized by this report.

## 11. CI evidence at candidate HEAD

PR #239 body records the following exact-head run results for `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`:
- Repository host suite: [run 53258819678](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819678) — SUCCESS.
- FM-1 host acceptance: [run 53258819706](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819706) — SUCCESS.
- Persistence harness: [run 53258819658](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819658) — SUCCESS.
- Target package: [run 53258819655](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819655) — target build SUCCESS; repeated FM1Kit job was queued at the recorded update. The same FWSC bytes/hash passed FM1Kit on the code-identical pre-documentation head in run 53258449402.

These are CI/host/static package results only. They are not hardware acceptance.

## 12. Control Room handoff

- Primary candidate: [PR #239](https://github.com/d5vnphr62h-lang/moog55/pull/239), exact HEAD `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`.
- BLE source PR: [#223](https://github.com/d5vnphr62h-lang/moog55/pull/223).
- WebPlayer controller: [#213](https://github.com/d5vnphr62h-lang/moog55/pull/213), integrated WebPlayer candidate [#215](https://github.com/d5vnphr62h-lang/moog55/pull/215), BPM counterpart #233.
- InterSpecs applicability note: [#22](https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/22).
- FM1UNE generic router reference: [#77](https://github.com/d5vnphr62h-lang/fm1une/pull/77), consolidating #68/#70.

**Control Room decision required:** authorize a physical test session only after selecting the exact approved firmware version and verifying its FWSC SHA-256. No merge, flash, release or deployment was performed by this audit.
