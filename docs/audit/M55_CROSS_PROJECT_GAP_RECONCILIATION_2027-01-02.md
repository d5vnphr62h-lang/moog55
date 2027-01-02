# M55 cross-project audit gap reconciliation — 2027-01-02

**Owning repository:** `d5vnphr62h-lang/moog55`  
**Branch:** `audit/m55-cross-project-gap-reconciliation-2027-01-02`  
**Base:** `audit/control-room-baseline-2027-01-02`  
**Scope:** documentation-only audit handoff; no product source, firmware, patch data, MIDI map, or test implementation changed.

## 1. Purpose and decision

Reviews of FM Tune, Roland S-760 × FM-1 and FM1-INTERSPECS expose several reusable engineering requirements that must also be explicit in the M55 product repository. InterSpecs is the owner of generic contracts and cross-project fixture definitions; **moog55 remains the owner of M55 runtime behavior, parameter meanings, MIDI mappings, patch schema and product acceptance**.

This note brings the M55-specific obligations into the M55 repository so they are not left only in FM Tune, Roland or InterSpecs documentation.

No FM Tune or Roland implementation is imported. Their source findings are attributed and treated as audit inputs, not as proof that M55 already conforms.

## 2. Source material inspected

### FM Tune

- FM1UNE PR [#77 — native MIDI host, source-aware router and disconnect resync](https://github.com/d5vnphr62h-lang/fm1une/pull/77), branch `fix/midi-router-disconnect-resync-2027-01-02`, reported HEAD `d6187db9481a4584629780b17a5e237f03459dbb`.
- FM1UNE PR [#78 — source-derived parameter registry and CC/documentation consistency](https://github.com/d5vnphr62h-lang/fm1une/pull/78), reported HEAD `ee0d1620071d2a386b037b17da2690dccecb0090`.

### Roland S-760 × FM-1

- Roland PR [#41 — CD-ROM WAV bank import and isolated patch playback](https://github.com/d5vnphr62h-lang/rs760-for-fm1/pull/41), reported HEAD `ad9d7bc497dd775bd58e0f34aef9ef217215c05d`.
- Roland PR [#45 — raw Partial SMT component parameter decoder](https://github.com/d5vnphr62h-lang/rs760-for-fm1/pull/45), reported HEAD `75f9fd35805415f4ef1a6f6966a4efc40d5f5a48`.

### FM1-INTERSPECS

- PR [#19 — central validation hub and test catalogue](https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/19), Draft/Open/Unmerged when inspected. The fetched PR metadata reported head `3aab0bedafbc1654dafcbfc1107b39efd34576f3`; a later PR comment separately reported `1f571bd222ca70d66598cf0efc5e4b90497f5523`. Treat that SHA discrepancy as requiring a fresh ref check before using either as current CI evidence.
- PR #19 comments contain M55 source-review findings on EDIT gating, the partial inbound CC map, WebPlayer/firmware parity and proposed control/display acceptance.
- The InterSpecs catalogue defines generic synthetic adapter lifecycle vectors, but explicitly does not certify production M55 adapter conformance or physical USB/BLE transport.

## 3. M55 gaps and required product-side records

### M55-MIDI-01 — source ownership and disconnect cleanup

**Origin:** FM Tune PR #77; generic principles also represented in InterSpecs PR #19.

FM Tune's portable router work explicitly addresses:
- source-aware note ownership;
- resetting partial parser state on source disconnect;
- releasing notes owned by the disconnected source;
- preserving notes owned by other sources;
- bounded queue overflow and panic propagation;
- Running Status and interleaved MIDI real-time handling;
- explicit single-owner/single-thread semantics rather than an unsupported lock-free or ISR-safe claim.

**M55 obligation:** define and verify equivalent M55 behavior for every supported source class (physical/local FM-1 keys, USB MIDI, BLE MIDI, sequencer/arpeggiator and any external controller source actually enabled). A disconnect or source reset must not release another source's held notes. Parser state, note ownership and queued events must be reconciled as one lifecycle operation.

**Required M55 evidence:**
1. Source identity and ownership model, including whether concrete endpoint IDs are required in addition to USB/BLE/LOCAL classes.
2. Deterministic tests for overlapping same-pitch notes from two sources, source-specific Note Off, disconnect while notes are held, parser reset during a partial message, reconnect, queue overflow and panic recovery.
3. Explicit thread/ISR/queue contract for each ingress path. Do not label the router lock-free or ISR-safe without implementation and target evidence.
4. M55-local adapter conformance against InterSpecs lifecycle vectors, with exact source SHA and test run.

**Status:** GAP TO VERIFY / IMPLEMENT. FM Tune passing tests are not M55 evidence. InterSpecs synthetic fixtures are not proof that the M55 production adapter conforms.

### M55-MIDI-02 — native iOS MIDI host lifecycle

**Origin:** FM Tune PR #77's Swift/WKWebView/CoreMIDI host and JavaScript bridge; generic host/adapter lifecycle methods in InterSpecs PR #19.

M55 WebPlayer must not assume browser Web MIDI is available on iOS WebKit. If M55 provides a native host bridge, its contract must explicitly cover permission/availability, port enumeration, selected input/output, explicit no-device state, disconnect, reconnect, same-device identity, stale-port invalidation, echo prevention and teardown. No silent failover to a different device is acceptable unless the user-facing policy explicitly allows it.

**Required M55 evidence:**
- M55-owned bridge/adapter architecture and message contract;
- lifecycle tests for enumerate/select/none/disconnect/reconnect/reselection and no silent failover;
- inbound/outbound echo tests;
- iOS host/simulator evidence followed by physical iPhone + FM-1 USB/BLE evidence.

**Status:** NOT ESTABLISHED BY THIS AUDIT. FM Tune's Swift bridge is a reference for lifecycle design, not an M55 implementation. Do not claim iOS native MIDI support from browser mocks or generic InterSpecs tests.

### M55-MIDI-03 — parameter registry and complete control coverage

**Origin:** FM Tune PR #78; M55-specific source review recorded in InterSpecs PR #19.

The M55 source review in InterSpecs records an inbound channel-16 CC40–54 map and its transforms, but explicitly says this 15-CC subset does not cover all exposed controls. The noted uncovered groups include envelope/dual-911, LFO depth/waveform, FX/reverb and sequencer settings.

**M55 obligation:** maintain one source-derived registry for every externally controllable M55 parameter. For each parameter record stable ID, owning subsystem, firmware storage/runtime field, WebPlayer control, MIDI direction/channel/CC or other transport, value range and transform, EDIT/lock precondition, persistence behavior and audible/runtime destination. Explicitly classify controls as mapped, local-only, unsupported, read-only or not yet implemented.

Add source-consistency tests so documented mappings cannot drift from firmware and WebPlayer source. Add coverage tests to ensure every exposed control has a declared route or an explicit exclusion.

**Boundary:** do not copy FM Tune CC20–37 values or semantics into M55. M55's channel-16 CC40–54 subset is M55-specific and is not a complete mapping merely because it is documented in InterSpecs.

**Status:** PARTIAL DOCUMENTATION; COMPLETE REGISTRY AND END-TO-END CONTROL COVERAGE NOT ESTABLISHED.

### M55-CONTROL-01 — EDIT-gate preconditions and physical control acceptance

**Origin:** M55 source review documented in InterSpecs PR #19 follow-up (2026-12-27).

The InterSpecs source review reports that `edit_mode` is statically zero-initialized; `app_input_only()` dispatches K1–K4 to `edit_parameter()` only while EDIT is enabled, and drains deltas while locked. Page selection remains available with EDIT off. The screen displays EDIT ON/OFF. This source finding does not prove what mode was active during any earlier owner hardware test.

**M55 obligation:** every encoder/parameter acceptance record must state the visible EDIT state, page, selected parameter, input source, expected delta, observed state mutation and audible/runtime result. A test with EDIT OFF is not evidence that editable parameter control works. A test with EDIT ON must separately verify that locked behavior remains safe.

**Required retest:** physical FM-1, with EDIT visibly ON, exercise each applicable K1–K4 route, observe the displayed value and confirm the corresponding sound/runtime change. Repeat with EDIT OFF to verify the documented lock behavior and page navigation.

**Status:** SOURCE FINDING RECORDED; OWNER PHYSICAL RETEST REQUIRED. No physical pass is claimed here.

### M55-PATCH-01 — provenance, raw-value preservation and semantic confidence

**Origin:** Roland PRs #41 and #45.

Roland's work provides two transferable audit methods:
- source-image identity and generated-artifact SHA-256 are recorded; inferred properties such as the default 44.1 kHz output rate are explicitly labelled as assumptions rather than source facts;
- raw SMT values that lack a verified interpretation are preserved without normalization or invented semantics, including unresolved pan/filter values and unexplained stereo-pair layouts.

**M55 obligation:** apply the same discipline to patch candidates and factory-bank data:
1. Record source/reference identity, attribution, source revision/hash where available, and every transformation.
2. Separate source facts, inferred musical/technical interpretation, approximation and unsupported fields.
3. Preserve unknown or unsupported raw patch fields when safe and schema-compatible; do not silently coerce them into a guessed meaning.
4. Keep structural schema validity separate from musical fidelity, target compatibility, audible behavior, factory-bank inclusion and physical audition.
5. Record exact generated firmware/package SHA-256 and the exact patch-bank source commit for any delivered candidate.

**Status:** GOVERNANCE REQUIREMENT FOR PATCH FRAMEWORK AND FACTORY BANK. This does not imply Roland's SMT format or sample semantics apply to M55.

### M55-PARITY-01 — firmware/WebPlayer control and DSP parity

**Origin:** InterSpecs PR #19 architecture and control/display acceptance discussion; FM Tune PR #78's source-vs-documentation test method.

The M55 product repository owns parity. InterSpecs provides reusable acceptance structure only. Each exposed control needs separately evidenced edges:
- feature discovery / control exposure;
- input and mapping route;
- state mutation and persistence;
- DSP/runtime handoff;
- display feedback;
- audible/output behavior.

A browser control changing a UI value does not prove firmware state mutation or audible effect. A firmware target build does not prove the control is exposed or reachable. A documented CC mapping does not prove physical MIDI delivery.

**Required M55 evidence:** source-derived registry tests, firmware/WebPlayer parity fixtures for supported controls, host tests, target build evidence, and separate physical FM-1 acceptance for the controls that require hardware.

**Status:** PARTIAL / OPEN. Existing M55 control-map documentation covers only a subset; no blanket parity claim is made.

## 4. Roland-specific findings deliberately not transferred

The following remain Roland product concerns and must not be copied into M55:
- S-760 CD-ROM/FAT layout, Sample/Partial/SMT byte maps and stereo pair semantics;
- Roland WAV naming, PCM extraction and sampler playback behavior;
- Roland's 27-key note-number mapping and S-760 patch/sample identity model.

Only the transferable methods (source hashing, explicit assumptions, raw-value preservation, source-specific note ownership and layered evidence) are adopted as M55 audit requirements.

## 5. InterSpecs contract boundary

InterSpecs remains the canonical home for generic:
- transport lifecycle vectors and synthetic adapter replay;
- host compatibility and platform lifecycle methods;
- validation levels and evidence schema;
- reusable source-ownership, reconnect, echo and queue-failure test patterns.

M55 remains canonical for:
- M55 runtime source identity and note ownership implementation;
- M55-specific MIDI channel/CC/controller mappings;
- M55 parameter registry and transformations;
- M55 EDIT gating, persistence, DSP and UI semantics;
- M55 patch schema, factory bank and musical acceptance.

A green InterSpecs workflow validates the central fixtures/catalogue only. It does not certify M55 production code or physical FM-1 behavior.

## 6. Minimum M55 action register

| Priority | M55 action | Owning area | Acceptance evidence |
|---|---|---|---|
| P0 | Reconcile source-aware note ownership, disconnect cleanup and panic semantics against current M55 runtime | Firmware / MIDI | Deterministic source-isolation and disconnect tests on exact M55 HEAD |
| P0 | Publish complete source-derived parameter registry; explicitly mark unmapped controls | Firmware + WebPlayer | Registry/source consistency and coverage tests |
| P0 | Add EDIT ON/OFF preconditions to physical K1–K4 acceptance and perform owner retest | Firmware / hardware | Recorded device, firmware, mode, route, value and audible result |
| P1 | Establish whether M55 iOS WebPlayer requires a native CoreMIDI bridge; specify lifecycle before implementation | WebPlayer / MIDI | Architecture decision plus lifecycle tests and iOS device evidence |
| P1 | Add M55-specific parity edges for control → state → DSP → display → output | Firmware + WebPlayer | Exact-head host/target/browser evidence plus physical acceptance where applicable |
| P1 | Apply provenance/raw-value/assumption discipline to patch candidate and firmware-bank ingestion | Patch framework | Source ledger, schema/semantic validation and package hash manifest |

This is an audit action register, not permission to change product runtime, mappings, patch content, release state or firmware. Implementation work should be performed on the appropriate existing M55 feature branches after source review and branch ancestry checks. Keep this reconciliation branch documentation-only.

## 7. Validation and limitations

- Repository/PR metadata and the cited PR descriptions/discussions were inspected.
- This commit adds documentation only.
- **No tests were run for this documentation change.**
- No M55 source, MIDI mapping, patch JSON, firmware package or WebPlayer code was changed.
- No physical FM-1, iPhone, BLE, USB-MIDI or GarageBand test was run.
- FM Tune PR #77/#78 evidence remains scoped to FM Tune's exact commits.
- Roland PR #41/#45 evidence remains scoped to Roland's exact commits.
- InterSpecs PR #19 synthetic/central evidence does not establish M55 adapter conformance.
- The InterSpecs PR head SHA discrepancy noted above must be resolved by a fresh GitHub ref/workflow query before treating its latest reported CI as current.

## 8. Control Room handoff

Control Room coordination baseline:
[MOOG_CONTROL_ROOM_WORKSHOP_STATUS_2027-01-02.md](https://github.com/d5vnphr62h-lang/moog55/blob/audit/control-room-baseline-2027-01-02/docs/audit/MOOG_CONTROL_ROOM_WORKSHOP_STATUS_2027-01-02.md)

Operating model:
[MOOG_CONTROL_ROOM_OPERATING_MODEL_2027-01-02.md](https://github.com/d5vnphr62h-lang/moog55/blob/audit/control-room-baseline-2027-01-02/docs/audit/MOOG_CONTROL_ROOM_OPERATING_MODEL_2027-01-02.md)

Bring each resolved M55 action, exact branch/HEAD, test evidence, open risk and next step back to the Moog Control Room. Update this record or add a dated follow-up when an action is implemented; do not mark an item complete from a plan or central synthetic fixture alone.
