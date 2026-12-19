# M55 integrated post-V16 acceptance plan

Status: **planned / not yet executed**. This document defines acceptance tests; it does not claim that every mechanism is implemented. Keep the physical FM-1 on stock V16 until a separate, explicitly approved flash decision.

## Scope and gate

The integrated bench phase is intended to detect three classes of failure:

1. MIDI echo / feedback loops and duplicate event admission.
2. Stuck notes, source-ownership errors and queue-priority failures.
3. Stale state after reconnect, detach or preset changes.

Run host tests first, then physical tests on the approved firmware build. A host PASS is not a hardware PASS. Record firmware commit, PR heads, test binary/build identity, transport, source, channel, timestamps and monitor evidence.

## Implementation status at this baseline

| Capability | Current evidence / implementation | Acceptance status |
|---|---|---|
| Reject incoming panel traffic on channel 15 | PR #106 input filter | Host-testable; hardware not tested |
| Accept mapped absolute parameter CC40–54 on channel 16 | PR #106 | Host-testable; hardware not tested |
| No MIDI-thru for incoming notes/CC | PR #106 behavior | Host-testable; physical loop test pending |
| Source+channel-scoped CC123 | PR #106 | Host-testable; physical disconnect test pending |
| Note Off queue reserve / panic fallback | PR #106 + engine C regression | Host-testable; target timing not yet proven |
| General same-source echo token / duplicate-event suppression across USB and BLE | Not established by PR #106 | **Not implemented / must be designed or explicitly proven elsewhere** |
| Cross-transport deduplication of one physical event | Not established | **Not implemented / must not be assumed** |
| FullState, generation IDs and stale-state rejection | Not implemented in current bridge/firmware contract | **Blocked — future protocol work** |
| RESYNC protocol and reconnect reconciliation | Documented architecture intention only | **Blocked — future protocol work** |
| Partial 14-bit MASTER input-pair invalidation on detach | Not established; PR #104 emits MASTER pair | **Not implemented / not yet specified for input** |
| Native preset bank | 12 factory + four persistent user patches; INIT is a separate RAM working buffer | PR #105 contract; host tests available |

## Important preset-index correction

The durable bank contains **16 stored patches**: factory 1–12 and user 1–4. INIT is a separate RAM working buffer and is not a stored patch. Therefore, if the UI presents INIT as a selectable position between factory and user patches, the selectable sequence is:

- Positions 1–12: factory patches.
- Position 13: INIT (RAM working buffer; not stored).
- Positions 14–17: four user patches.

Do not encode “positions 14–16” as the complete user bank: that would silently reduce the bank to three user patches and contradict PR #105. Firmware zero-based indices currently described in the PR contract are factory 0–11, INIT 12, and user 13–16.

## A. MIDI echo and feedback

### A1. Channel separation

- Verify musical key Note On/Off remains on channel 1 in the M55 panel-output implementation.
- Verify panel button/encoder output uses channel 15.
- Verify incoming channel-15 panel messages are ignored by the M55 input path.
- Verify parameter CC40–54 is accepted only on channel 16.
- Verify channel-1 CC40–54 and unknown CCs are ignored.
- Record raw MIDI bytes and decoded channel/message. Do not infer the stock V16 mapping from the M55 custom mapping.

Expected evidence: PR #104/#106 host tests plus a hardware monitor capture after the approved firmware is installed.

### A2. Same-source echo

- Send a known Note or CC through USB-C, then separately through BLE.
- Observe whether the same event returns from the host/DAW to the originating input.
- Verify no second DSP trigger or repeated parameter mutation occurs.
- Distinguish the existing protections (no MIDI-thru and channel-15 rejection) from a true source-token/echo-cache mechanism. PR #106 does not establish a general echo-token cache.

If a host loop can re-inject channel-16 CCs, add an explicit source/route policy and test it; do not mark this test PASS merely because channel 15 is filtered.

### A3. USB-C + BLE concurrently

- Run only after each isolated transport passes.
- Inject one physical event and capture both transport streams and the DSP admission log.
- Determine whether the device presents one event twice, whether the host duplicates it, or whether the events are distinct source-owned events.
- Verify duplicate suppression only if a defined identity/correlation mechanism exists. Otherwise document the behavior and keep simultaneous routing disabled.

### A4. DAW feedback loop

- With monitoring enabled, test FM-1 → host → FM-1 using a patchbay/DAW route.
- Watch for repeated CCs, pitch drift, repeated Note On and stuck Note Off.
- GarageBand iOS should not be assumed to provide generic MIDI learn or full transport/mixer mapping.

## B. Stuck notes and queue priority

### B1. Multi-source ownership

- Hold the same pitch from source A and source B.
- Send Note Off or CC123 from A only.
- Confirm the note remains active while B still owns it.
- Release B and confirm the gate closes.

PR #106 has host acceptance coverage for cross-source CC123 ownership. Add equivalent coverage for ordinary Note Off if not already present.

### B2. Lost Note Off / CC123 / PANIC

- Simulate a missing Note Off in host tests.
- Send CC123 for the exact source and channel; verify only that ownership is released.
- Exercise the panic fallback when the critical queue is exhausted.
- Verify gate closure without heap allocation or flash writes in the release path.

Record whether “PANIC” is an explicit input command or the existing internal queue-exhaustion fallback; do not treat them as interchangeable.

### B3. Queue saturation

- Flood parameter CCs while sustaining a multi-note chord.
- Verify CC coalescing remains bounded and Note Off retains the reserved queue capacity.
- Verify noncritical CV/Note On traffic cannot consume the critical reserve.
- Record dropped-event counters and the exact queue occupancy at each transition.

PR #106's C regression verifies the 16-entry Note Off reserve under host conditions. It does not yet prove target timing or worst-case behavior on the FM-1.

### B4. Disconnect during sustain

- Sustain notes, then disconnect USB-C or terminate BLE.
- Record whether source teardown releases all notes owned by that transport.
- Reconnect and verify no stale note ownership remains.

If source teardown does not currently synthesize source-scoped releases, classify this as a firmware gap, not a test failure to work around by manually pressing keys.

## C. RESYNC, generation IDs and preset bank

### C1. Stale fullState rejection

- Define a monotonically increasing generation/revision authority before testing.
- Create a newer local edit and then deliver an older host/AUv3 snapshot.
- The older snapshot must be rejected without changing the active patch or persistent bank.

**Blocked:** fullState and generation-ID rejection are not implemented in the current M55 bridge/firmware contract. This is a future protocol acceptance test, not a current PR #105/#106 test.

### C2. Partial 14-bit MASTER pair at detach

- PR #104 emits MASTER as a 14-bit CC7/CC39 pair on channel 15.
- Define whether the receiving side treats this as an atomic pair and how it expires/discards an incomplete pair.
- Send MSB without LSB, then detach/reconnect or change source.
- Verify the partial value cannot combine with a later session's LSB.

**Blocked pending specification/implementation:** do not assume input-side pair buffering or detach invalidation exists merely because output emits the pair.

### C3. Sixteen stored presets plus INIT

- Verify factory positions 1–12, INIT position 13, and user positions 14–17.
- Verify four user patches survive save/reload.
- Reject out-of-range or stale references without writing another slot.
- Explicitly reject any legacy mapping that aliases or truncates the fourth user patch.

PR #105 host acceptance verifies USER 4 at zero-based index 16. Browser-side patches remain a separate state domain; no native-bank synchronization is currently implemented.

### C4. INIT and active rendering

- Edit INIT while audio is active, then switch away and back.
- Exercise any future RESYNC/preset handoff while voices are active.
- Verify no torn patch snapshot, generation regression, silent bank corruption or unexpected flash write.
- Confirm patch snapshots cross the existing bounded queue and are consumed at a defined audio-frame boundary.

**Partially blocked:** the existing patch handoff can be host-tested, but RESYNC/generation behavior cannot pass until that protocol exists.

## HOLD / FAIL rules

Mark integrated acceptance **FAIL / HOLD** if any test permits:

- A duplicate DSP trigger caused by an echo or a single event arriving twice.
- A stuck gate after all owners have released or after a source disconnect.
- A Note Off/PANIC path being starved by noncritical traffic.
- A lower-generation snapshot overwriting newer state.
- INIT or a stored user patch being overwritten by an invalid/stale reference.
- An incomplete MASTER pair leaking across source/session boundaries.

Mark tests **BLOCKED / NOT IMPLEMENTED** where the protocol or mechanism does not yet exist. Never convert BLOCKED into PASS based on a design note or a host test of a different mechanism.

No PR merge or firmware flash is authorized by this checklist.
