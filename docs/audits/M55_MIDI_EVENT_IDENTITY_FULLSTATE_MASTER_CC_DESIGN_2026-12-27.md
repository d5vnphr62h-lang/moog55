# M55 MIDI event identity, state reconciliation and MASTER CC pair — design review

**Status:** Review draft; not implementation approval  
**Baseline:** PR #150 candidate `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f`  
**Scope:** Source-level protocol and state-machine design only  
**Non-goals:** Firmware changes, transport wire-format changes, timing constants, release claims, or physical validation

## 1. Evidence baseline

The current candidate's source-level behavior has these properties:

- MIDI source IDs are partitioned by transport and channel (USB, BLE-host, BLE-device, and TRS ranges).
- Note ownership is tracked per source ID and pitch. Repeated Note On from the same source/pitch is idempotent; the engine receives Note On on the first owner and Note Off after the final owner releases.
- Input is not forwarded as MIDI-thru. Input channel 15 is ignored; CC40–54 on channel 16 are accepted. CC123 is source/channel scoped.
- USB cleanup is driven by a changed `plat_midi_out_link()` generation and releases the USB source range at that reconnect boundary; the source comments explicitly say this is not an immediate physical-detach signal. BLE-host and BLE-device source ranges are released after a 100 ms observed falling-edge debounce. These are source-level policies, not measured disconnect guarantees.
- The pinned fm1-base ABI defines `plat_midi_in_from()` as the output route corresponding to the **last packet returned by `plat_midi_in()`**, and requires it to be read at that call site. In pinned `device/plat_fm1.c`, each USB/TRS dequeue updates the value; each BLE dequeue passes its address to `ble_midi_in()`. In pinned `device/radio.c`, `ble_midi_in()` assigns `TO_BLE_DEV` or `TO_BLE_HOST` from the dequeued packet's cable tag before returning it. Therefore the M55 call sequence (`plat_midi_in()` followed immediately by `plat_midi_in_from()` inside the same loop iteration) is source-attributed per packet; it is not a stale global link-state guess.
- The pinned host simulator follows the same contract: `host/plat_host.c` assigns `midi_in_from` from the input port and BLE cable tag on each dequeue. Existing M55 `basic.txt` exercises USB versus one generic BLE source, but does not demonstrate interleaved BLE-host and BLE-device ownership in the M55 app.
- **Build-scope qualification:** M55's `firmware/app/fm1.toml` enables `ble = true` and `ble_stack = "own"` but does not enable `ble_central = true`. The fm1-base build configuration documents `ble_central = true` as the switch that defines `FM1B_BLE_CENTRAL`; without it, the target remains BLE-peripheral-only. The BLE-device/central source range is therefore present in the app's conditional source logic and platform ABI, but is not part of the currently configured M55 target. Do not claim simultaneous BLE-host + BLE-device operation for this candidate until that feature is deliberately enabled, built and validated.
- `update_panel_master()` emits CC7 then CC39 with status `0xBE` (MIDI channel 15) to USB and BLE. The ingress path explicitly drops channel 15 (zero-based nibble 14) before CC decoding, so this panel-originated pair is not accepted as inbound control.
- The dedicated inbound parameter channel is MIDI channel 16 (status nibble `0xF`). On that channel, CC40–54 are mapped; CC7 and CC39 reach the control decoder but are ignored by its default case. No inbound MASTER pair assembly exists.

These protections do **not** establish event-level echo suppression, cross-transport deduplication, state snapshot/reconciliation, or inbound MASTER pair assembly. Source ownership idempotency is not event identity.

## 2. Event identity and echo semantics

### 2.1 Separate concepts

Keep the following identities distinct:

1. **Source identity:** transport endpoint plus MIDI channel; used for ownership and disconnect cleanup.
2. **Logical event identity:** identifies one originating event, independent of how many transports carry copies of it.
3. **Transport delivery identity:** identifies one delivery attempt on one link; useful for diagnostics and retry accounting.

A source ID must not be overloaded as an event ID. Two independent sources may legitimately send the same pitch/value at nearly the same time.

### 2.2 Preferred suppression contract

- A component that originates a logical event assigns an origin token and monotonically increasing sequence (scoped to an origin/session).
- Any bridge that mirrors the event preserves that identity; it must not mint a new logical identity for a forwarded copy.
- A receiver suppresses a duplicate only when the same origin/session and sequence are observed again within the defined replay domain.
- The receiver also validates event type and payload consistency. Reuse of an identity with conflicting content is a protocol error, not a second event.
- Cache capacity, expiry and wrap/session rollover must be bounded and specified. Expiry is a resource/replay policy, **not** a heuristic for guessing that two similar MIDI events are duplicates.
- Events that arrive without correlation metadata remain independent. Do not deduplicate them by pitch, value, timestamp proximity, or payload hash alone; doing so can discard legitimate simultaneous input.

### 2.3 Compatibility and fallback

Legacy MIDI 1.0 messages do not carry a general event ID. Therefore transparent event-level deduplication across arbitrary USB/BLE bridges cannot be guaranteed without an agreed envelope or bridge metadata. Until such metadata is negotiated, retain the current conservative behavior and report the limitation. No heuristic time-window filter is approved by this document.

## 3. FullState and RESYNC

### 3.1 State model

A snapshot should describe the authoritative logical state needed to resume operation, not merely replay a guessed list of Note On messages. At minimum, the design must decide whether it includes:

- active note ownership (origin/source, channel, pitch, and ownership generation);
- relevant controller values, including MASTER state;
- active patch/preset identity and any state revision needed by the receiving endpoint;
- transport/session generation and snapshot revision.

The snapshot schema must explicitly distinguish state that is authoritative from transient events that cannot be reconstructed.

### 3.2 Reconciliation handshake

Proposed state machine:

1. **Link down:** invalidate the link session; stop accepting deltas from its prior session.
2. **Link up:** establish a new session generation and negotiate protocol capabilities.
3. **RESYNC request:** receiver reports its last accepted generation/revision, if any.
4. **FullState response:** sender returns a complete, internally consistent snapshot tagged with generation and revision.
5. **Validate then commit:** receiver validates the whole snapshot and capacity constraints before applying it atomically. No partial state mutation on validation failure.
6. **Resume deltas:** subsequent events carry the same session generation and ordered revision/sequence information.
7. **Gap or stale generation:** reject out-of-order/stale deltas and request RESYNC rather than guessing missing state.

### 3.3 Note ownership safety

- Reconciliation must not create phantom owners or release a note still owned by another live source.
- Ownership must be keyed by stable logical source identity plus generation; reconnecting endpoints must not inherit stale ownership accidentally.
- A source disconnect invalidates only that source's ownership in the relevant session.
- A snapshot replacement must define how old owners are retired and new owners installed as one atomic transition.
- If the snapshot is incomplete, malformed, too large, or from an obsolete generation, keep the prior committed state (or enter a documented safe-muted state); never partially apply it.

### 3.4 Open design decisions

Before implementation, specify: maximum snapshot size; maximum active-note entries; sequence width and rollover; generation allocation; ordering guarantees per transport; duplicate cache capacity/expiry; RESYNC retry/backoff; timeout values based on measured link profiles; and behavior when the sender cannot provide a complete snapshot.

## 4. MASTER CC7/CC39 pair

The current output path emits CC7 and CC39 as a pair, but the inbound decoder does not assemble or apply that pair. Treating the two controller messages as unrelated updates risks exposing a transient or mismatched 14-bit value.

Proposed receiver contract for review:

- Key pending MSB state by source/session and MIDI channel, not globally.
- Interpret CC7 as the MSB and CC39 as the LSB only for the explicitly designated MASTER parameter mapping.
- Define whether the pair commits on LSB arrival, on a framing/envelope boundary, or through an explicit atomic command. Do not assume the two messages are adjacent or indivisible on every transport.
- Define a bounded pending-pair lifetime from measured transport behavior; do not choose an arbitrary constant in this design draft.
- Invalidate pending state on source disconnect, session-generation change, channel reset, relevant all-sound/all-notes-off handling, conflicting new MSB, and timeout.
- Define handling for LSB without MSB, repeated MSB, duplicate delivery, and interleaving from different sources.
- Apply the decoded value atomically and document scaling/rounding between the 14-bit MIDI value and internal MASTER representation.
- Preserve current inbound behavior for other CCs unless a separately reviewed mapping explicitly changes it.

## 5. Required tests before implementation acceptance

### Host/unit tests

- Same logical event mirrored over two transports with preserved identity is applied once.
- Same pitch/value from two independent origins is applied twice and retains two ownership claims.
- Same identity with conflicting payload is rejected and diagnosed.
- Identity rollover/session restart cannot suppress a new event.
- Duplicate-cache capacity and expiry are deterministic and bounded.
- Stale-generation and out-of-order deltas are rejected; RESYNC is requested.
- FullState validates and commits atomically; malformed/oversized snapshots leave committed state unchanged.
- Disconnect/reconnect clears only the correct source generation and cannot leave stuck notes.
- CC7/CC39 pair assembly is isolated per source/channel; LSB-first, missing-LSB, repeated-MSB, interleaving, timeout, disconnect, duplicate and reset cases are covered.
- 14-bit conversion is tested at 0, 1, midpoint, maximum and rounding boundaries.

### Integration/target tests

- USB and BLE link loss/reconnect behavior is measured on target hardware.
- ISR/main-loop ownership and snapshot commit concurrency are tested under the actual firmware execution model.
- Timing, memory and queue bounds are measured under worst-case event and reconnect load.
- Physical MIDI behavior is checked independently; host simulation is not evidence of hardware transport behavior.

## 6. Acceptance and governance

This document is a review aid, not an approved protocol specification. It intentionally does not introduce event IDs, alter wire formats, choose timeout constants, or change firmware behavior.

Any implementation proposal must:
- state the compatibility/versioning strategy;
- show bounded memory and queue calculations;
- define ownership and concurrency explicitly;
- include deterministic host tests for the cases above;
- provide target timing/resource evidence;
- keep physical validation separate from host CI.

PR #150 remains Draft/HOLD. No merge, flash, licence change, or candidate-branch modification is authorized by this document.
