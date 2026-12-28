# M55 PR #150 — host evidence register

**Snapshot date:** 2026-12-27  
**Firmware candidate:** `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f`  
**Candidate PR:** [#150](https://github.com/d5vnphr62h-lang/moog55/pull/150)  
**Status:** evidence register only; candidate remains Draft / HOLD.

This document maps already completed host tests to exact source revisions and workflow runs. It is not a hardware test log, not a release approval, and does not change the existing integrated bench template. The stock-V16 baseline and the M55 candidate are separate evidence domains.

## 1. Candidate build and package audit

| Evidence | Revision / run | Result | Interpretation |
|---|---|---|---|
| Host validation | Candidate SHA `3735289`, run [#1003](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52026453905) | PASS | Exact candidate checkout; validator regression, V16 template-profile check, pinned fm1-base simulator build, canonical C DSP suite, panic ownership harness, CC handoff harness, host benchmark and M55 acceptance script all completed. |
| Persistence | Candidate SHA `3735289`, run [#43](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52026453978) | PASS | Strict host persistence/migration harness and pinned fm1-base NOR storage/pool regression checks. |
| FM-1 target package | Candidate SHA `3735289`, run [#212](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52026448833) | Target PASS; audit job CANCELLED | The target job produced the package. The FM1Kit macOS audit did not execute because no runner was allocated; the overall workflow therefore did not pass. |
| FM1Kit audit | Runner-fix branch `bd52f6f64c5604485295b7f980fc5f5052cb32bd`, run [#214](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52032461281) | PASS | The exact `fm1probe check` audit completed on `macos-15-intel`. Its report says `passes: true`, product `FM-1_1200`, and package SHA-256 `a9fad1149838d81b1d14a9e0f40fc93690bd1685371899603f11ad0e60ebb5d9`. This matches the target package built from candidate SHA `3735289`; the audit run itself was executed from the separate runner-fix branch, not from PR #150. |

The FM1Kit report found package identity, chip key/checksums, both flash chips, saved-data sector safety, install paths and recovery path passing. One informational note concerns post-install update checking; it is not an audit failure.

The target package reported:
- Image: 180,892 bytes.
- `.ram_text`: 3,752 / 32,768 bytes.
- `.data + .bss`: 40,204 / 98,304 bytes.
- Pool: 227,672 / 344,064 bytes.

**Release metadata remains unresolved:** `firmware/app/fm1.toml` lacks author, licence, install, repository and screenshot metadata. Do not select or change a licence without the owner's decision. A passing package audit does not make this a release-ready package.

## 2. Host evidence mapped to acceptance criteria

The following observations are present on candidate SHA `3735289` and were exercised by host validation run #1003 unless stated otherwise.

| Acceptance criterion | Source / test | Host evidence | Boundary |
|---|---|---|---|
| Channel-16 CC40–54 mapping | `firmware/app/tests/basic.txt` | Each mapped CC is injected; expected patch fields are asserted. | Does not prove physical MIDI delivery. |
| Non-channel-16 and unknown CC rejection | `basic.txt` | Channel-1 CC40 and unknown channel-16 CC99 leave the tested cutoff unchanged. | Host simulator only. |
| Channel-15 panel-message rejection | `basic.txt` | Incoming channel-15 Note On is ignored as a synth note. | Not a general same-source echo cache. |
| Incoming CC not sent back to input transport | `basic.txt` | The injected channel-16 CC is followed by an explicit no-output assertion for that same USB packet. | Does not prove a full DAW round-trip or feedback-loop behavior. |
| CC update coalescing | `firmware/app/tests/cc_handoff_harness.c` | A 128-message CC burst publishes exactly one patch snapshot after the main-loop flush. | Deterministic host handoff; not ISR concurrency or target scheduling. |
| INIT working-buffer isolation | `cc_handoff_harness.c` | An INIT edit updates the INIT working mirror; a non-INIT edit does not mutate that mirror. | Does not by itself prove every UI/save path or physical persistence behavior. |
| No platform save call from CC ingress | `cc_handoff_harness.c` | The real app MIDI ingress path is exercised with a mock `plat_store_save()`; the call count remains zero. | Mocked API only; not flash-controller instrumentation. |
| Note Off reserve / queue overflow | Canonical C DSP regression suite in run #1003 | Engine critical-queue reserve and overflow regression tests pass. | Engine host test; does not establish worst-case target timing. |
| Multi-source Note Off ownership | `basic.txt` | Same-pitch USB/BLE and physical-key overlaps are released only after the final owner sends Note Off. | Physical transport behavior remains untested. |
| CC123 and panel PLAY panic | `basic.txt`, `panic_ownership_harness.c` | Source-scoped CC123 and local/USB/BLE panic cleanup are exercised. Queue-exhaustion tests exercise both deterministic main-loop/audio-panic orderings. | Not a true ISR/main-loop race, target timing or physical panic test. |
| BLE link flap / sustained loss | `basic.txt` | Short BLE-host flap is debounced; sustained simulated loss releases BLE-owned notes. | Does not prove physical BLE detach or BLE-device-side transition. |
| USB reconnect epoch app logic | `basic.txt` | Synthetic epoch injection exercises the app's epoch handler, including preservation of a concurrent BLE owner. | Does not test fm1-base's physical USB link counter or immediate unplug cleanup. |
| Four user-slot persistence | `user_patches_harness.c`, `basic.txt` | Host persistence harness round-trips all four user slots; simulator acceptance also saves and reloads User 4. | Host storage model / simulator, not physical NOR power-cut validation. |
| UI selection of User 4 | `basic.txt` | User 4 is exercised at internal preset index 16 (the documented 17th selectable position when INIT is counted separately). | Simulator evidence; physical wheel/display behavior pending. |
| S960 schema-2 legacy record above 20 Hz | PR [#154](https://github.com/d5vnphr62h-lang/moog55/pull/154), head `002e0420177926449637f0432f0e8f42c3e7e190` | `test_schema2_legacy_s960_clock_above_20_rejected()` passed in PR host run [#1006](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52092764347). | Additional test on PR #154, not present in the PR #150 candidate SHA. |
| Stereo clipping preserves mono fold-down | PR [#154](https://github.com/d5vnphr62h-lang/moog55/pull/154), same head | Eight-voice high-gain C render regression passed in PR host run #1006. | Additional test on PR #154, not present in the PR #150 candidate SHA. |

PR #154 is exactly two commits ahead of the candidate SHA and its diff is limited to:
- `firmware/app/tests/user_patches_harness.c`
- `engine-c/test_m55_dsp_regression.c`

Its persistence run [#44](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52092764322) also passed. These results must not be attributed to PR #150's current candidate source.

## 3. Still blocked or unproven

### Not implemented / no current acceptance mechanism
- General event-level same-source echo-token/cache suppression beyond the existing per-pitch ownership bitmap (which only makes repeated ownership from the same source ID idempotent).
- Cross-transport deduplication of one event arriving via USB and BLE.
- FullState generation/revision IDs and stale-state rejection.
- RESYNC protocol and reconnect reconciliation.
- Input-side partial 14-bit MASTER-pair expiry/invalidation across detach or source changes.

These are design/implementation gaps, not tests that can be turned green by repeating existing channel filters or host ownership tests.

### Host evidence partial; wider criterion remains open
- CC flood priority across the complete app-to-engine path and target runtime.
- Full disconnect/reconnect acceptance across USB, BLE-host, BLE-device and TRS sources.
- Physical USB detach indication; the current injected epoch test does not simulate it.
- Actual target ISR/main-loop interleaving, interrupt latency and audio-frame boundary timing.
- Physical flash-controller power-cut behavior and actual NOR write instrumentation.

### Physical validation still required

Keep stock V16 observations separate from the M55 implementation:

**Stock V16 baseline**
- USB-C MIDI in: duplicate triggers, stuck notes, observed channels.
- BLE MIDI in with USB physically disconnected: duplicate audio/echo and stuck notes.
- Panel/key/encoder/master output channel capture.
- 3.5 mm local audio and speaker muting.
- iOS audio return and feedback/echo behavior.
- USB + BLE coexistence and whether duplicate notes or emergency panic occur.

**M55 firmware**
- Channel isolation and actual USB-C/BLE input/output captures.
- USB/BLE source ownership, Note Off, CC123, panic and disconnect/reconnect.
- Sustained CC load while holding a polyphonic chord; verify Note Off priority.
- DAW round-trip and audio-return feedback testing.
- INIT/User 1–4 selection, save/reload and no unintended writes.
- Audio output, display/UI operation, physical storage and recovery workflow.

Do not combine the V16 baseline with M55 results. Do not flash the firmware without a separate explicit approval and a completed recovery/rollback procedure.

## 4. Gate interpretation

The checked-in `docs/test-logs/PR106_INTEGRATED_BENCH_TEMPLATE.json` remains an unpopulated template and is deliberately unchanged. Its null fields are not evidence of failure; they are also not passes. This register records the host evidence that can now be traced, but it does not fabricate the missing physical observations or implement missing protocol mechanisms.

Consequently:
- Integrated acceptance remains **HOLD**.
- A successful host workflow or static package audit is not hardware acceptance.
- PR #150 remains Draft/HOLD.
- PR #154 remains a separate test-only Draft.
- No merge, firmware flash, branch rewrite or licence change is authorized by this document.

## 5. Next controlled actions

1. Review PR #154 independently; decide whether its two test-only commits should be carried into a later candidate through a separate approved integration step.
2. Keep the candidate's existing source identity fixed while completing the physical stock-V16 baseline.
3. Run the M55 physical bench only against a separately approved, positively identified build, after rollback/recovery readiness is established.
4. Design and implement the missing echo/dedup/RESYNC/MASTER-pair mechanisms as separate protocol work with their own tests. Do not mark their current acceptance fields as PASS.

## 6. Source-level MIDI path audit

The candidate source was inspected directly at `firmware/app/app.c` (blob `59c1f641b71b822273624c90b92add067101f951`, candidate SHA `3735289`). The relevant path is `midi_source_base()`, `owner_change()`, `midi_input()` and `midi_monitor_links()`.

### What is implemented
- Input source identity is a **transport base plus MIDI channel**: USB uses IDs 0–15; BLE-host and BLE-device use IDs 16–31 and 32–47 respectively; TRS uses its own source range.
- `owner_change()` uses a per-note ownership bitmap. Repeated Note On from the same source ID and pitch is idempotent. The engine receives a Note On only when the pitch transitions from zero owners to one; it receives Note Off when the final owner releases it.
- Incoming MIDI notes are consumed by the M55 note/arp ownership path. `midi_input()` does not forward those incoming note events as MIDI-thru.
- Input channel 15 (zero-based channel 14) is ignored. Input channel 16 is CC-only and the implemented absolute parameter map is CC40–54. CC123 is scoped to the current source ID and channel.
- USB cleanup reacts to a changed `plat_midi_out_link()` generation, which identifies a new connection, not the instant of physical detach. BLE-host and BLE-device falling edges use the configured debounce interval.

### What is not implemented by those mechanisms
- The ownership bitmap is **not an event echo cache**. It deduplicates repeated ownership of the same pitch within the same transport/channel identity; it does not correlate an event that returns through another transport.
- A same-pitch Note On arriving over USB and BLE is represented as two independent owners. The gate is not duplicated while either owner is active, but the two source owners are not deduplicated. A missing or differently routed Note Off can therefore leave ownership behind.
- The current input path accepts USB and BLE concurrently; there is no mutual-exclusion switch in this path. Acceptance must distinguish two legitimate independent sources holding the same pitch (which source ownership supports) from one origin event mirrored onto both transports (which is not deduplicated). Do not label the latter as passing or rely on the former as proof of the latter.
- A local physical key and an incoming USB echo have different owner IDs. The engine avoids a second gate when the pitch is already active, but this is not proof that the echo is recognised or safely discarded. A returned Note On can add a USB owner that persists until a matching release or cleanup.
- The current MIDI 1.0 packet ingress contains no event correlation ID linking a physical/local event to a host-returned copy. A time-window/hash filter would risk suppressing legitimate same-pitch events from independent sources. Safe cross-transport dedup therefore needs an explicit identity/routing contract; it must not be added as an unmeasured heuristic.
- MASTER is emitted as an outbound CC7/CC39 pair, but the inbound channel-16 absolute parameter decoder currently handles only CC40–54. There is no input-side partial MASTER-pair assembly or expiry/invalidation in this path. This criterion remains blocked pending a defined input contract.

**Audit conclusion:** channel separation, no MIDI-thru and source-owned note gates are real protections, but they are not interchangeable with event-level echo suppression or cross-transport deduplication. Keep the corresponding acceptance criteria blocked until the identity and release semantics are explicitly designed and tested.


## 6. Static MIDI ingress / ownership review (candidate source)

Reviewed `firmware/app/app.c` at candidate SHA `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f` (file blob `59c1f641b71b822273624c90b92add067101f951`). This is source inspection, not a new runtime test.

### Implemented behavior observed

- Per-note ownership is represented as a bitset indexed by note and source ID. `owner_change()` is idempotent for a duplicate Note On from the same source; the engine receives one Note On when the first owner appears and one Note Off when the final owner disappears.
- Input source namespaces are separated by transport/direction: USB base 0; BLE base 16 or 32 depending on `plat_midi_in_from() & TO_BLE_DEV`; TRS uses `OWNER_TRS_BASE`. The MIDI channel is added to the transport base.
- Channel 15 (zero-based channel 14) is ignored as reserved outgoing panel traffic. Channel 16 (zero-based channel 15) accepts only the documented CC control map. There is no MIDI-thru in the inspected input path. However, musical key Note On/Off output is sent on MIDI channel 1 to both USB and BLE, and inbound channel-1 Note On/Off is accepted. Therefore absence of MIDI-thru does **not** by itself prevent an external DAW/host loopback from re-entering the app.
- CC123 releases only the current transport/channel source, preserving notes owned by other source IDs.
- USB ownership is cleared on a changed `plat_midi_out_link()` generation. The code comment explicitly says this is a reconnect boundary, not immediate physical detach.
- BLE host and BLE device ownership use separate source ranges and debounced falling-edge cleanup.
- The owner mutation and engine queue publication are protected against the audio ISR by `plat_lock()`; this is the implementation basis for the existing deterministic host panic/ownership tests.

### Confirmed gaps / limits

1. **No generic same-source echo identity:** filtering the reserved outgoing panel channel and omitting MIDI-thru is not equivalent to a packet token/cache. Local musical key events are explicitly transmitted on channel 1 to USB and BLE; an echoed channel-1 event is accepted by the input path and assigned the receiving transport's external source ID. The app layer does not identify it as a return of its own outbound event. Whether a particular host actually loops the packet back is a physical/integration test question, but the code contains no general suppression mechanism.
2. **No cross-transport deduplication:** the same musical event arriving over USB and BLE is assigned distinct source IDs and therefore becomes two owners/events at the app layer. The source-owner logic intentionally preserves independent ownership; it does not prove that the two packets represent one duplicated upstream event.
3. **USB detach timing:** because the app observes the USB generation counter on the output-link API, cleanup is guaranteed only when a new generation is observed, not at the instant of physical detach. Current simulator epoch injection is not physical detach evidence.
4. **No generation-tagged FullState or RESYNC path found in the inspected ingress section:** the existing ownership and panic logic does not establish stale snapshot rejection or transport reconnect reconciliation.

These are not necessarily defects in the existing source-scoped ownership design; they are missing protocol capabilities relative to the broader integrated acceptance contract. The channel-1 loopback path is a concrete risk to test: a returned Note On can create a second source owner, so release behavior depends on the corresponding returned Note Off being delivered and cleaned up. Adding a naïve time-window dedup cache would be unsafe: legitimate repeated notes, overlapping sources and rapid retriggers can be suppressed incorrectly. Any future design must define packet identity/origin, transport direction, bounded cache lifetime, channel/note semantics and reconnect generation before implementation.

### Next implementation prerequisites

- Specify an event identity/origin contract that distinguishes actual transport echoes from legitimate same-note retriggers.
- Specify whether USB/BLE duplicate delivery can be positively identified. If no shared origin/sequence metadata exists, do not infer duplicates from pitch/time alone.
- Define FullState generation and RESYNC state machine, including stale-generation rejection, timeout, bounded queues, disconnect cleanup and note ownership reconciliation.
- Establish a reliable physical USB detach signal or document the reconnect-only cleanup guarantee as a known limitation.
- Add deterministic host tests for each state transition before target timing or hardware validation.

No production code was changed by this review. The acceptance gate remains HOLD.
