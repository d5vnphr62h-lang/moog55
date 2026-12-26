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
| BLE disconnect cleanup | PR #106 debounces `plat_ble_linked()` and `plat_ble_device()` falling edges for 100 ms; a reconnect cancels the pending release. It releases BLE-host IDs 16–31 or BLE-device IDs 32–47 respectively. | Host-link flap + sustained-loss tested; BLE-device transition and physical BLE detach still pending |
| USB source cleanup | PR #106 observes `plat_midi_out_link()` generation changes and releases USB source IDs 0–15 on the next connection | Host-only injected epoch now exercises the app's real epoch handler and USB-only / USB+BLE ownership cases. It does not exercise the fm1-base platform counter or an actual USB reconnect. Immediate USB detach remains unproven |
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

PR #106 now has host acceptance coverage for both cross-source CC123 and ordinary Note Off: USB release must not close a pitch still owned by BLE, and the final BLE release must close it. Physical transport behavior remains pending.

### B2. Lost Note Off / CC123 / PANIC

**Host evidence now present on audit branch head `4573c78247bd8c6d3b275dfc29f32e91857f69a4`:**

- CC123 ownership isolation is exercised in the app-level host acceptance suite: releasing USB ownership does not release a same-pitch BLE or physical-key owner.
- Panel PLAY panic is exercised with local, USB and BLE owners simultaneously holding the same pitch. The host acceptance log confirms the internal note becomes inactive and the local key's USB Note Off is emitted.
- The canonical engine C regression suite passes its pending-event-discard test and event-queue-overflow test, including the reserved critical Note Off capacity.

**Still not proven:**

- A deterministic host characterization now drives the real app-level path using `firmware/app/tests/panic_ownership_harness.c`, which includes the actual `app.c` implementation. It establishes two owned pitches, fills the 128-entry engine ring (125 filler Note Offs after the two initial Note Ons), forces the final Note Off enqueue to fail, then calls `app_render(..., n=0)` to consume panic without advancing DSP.
- Target interrupt timing, audio-frame boundary behavior and physical FM-1 release behavior remain pending.
- No heap allocation or flash write in the release path must be confirmed by source/build inspection and target measurement; host acceptance alone does not establish timing.

Record whether “PANIC” is an explicit input command or the existing internal queue-exhaustion fallback; do not treat them as interchangeable.

**Production correction implemented — queue-exhaustion ownership recovery:**

- `request_audio_panic()` now arms two independent completion flags: main-loop ownership reset and audio-thread panic processing.
- `owner_change()` rejects new note ownership while either side remains pending. `send_owned_key_midi()` likewise blocks new external MIDI Note Ons during the barrier.
- The audio callback remains the sole consumer of the engine event queue. It discards stale events, closes all voice gates, and only then clears the audio-pending side.
- The main loop performs the ownership reset: internal note owners, external MIDI owners, arpeggiator MIDI ownership/refcounts and sequencer/arpeggiator active-gate state are cleared. It snapshots externally sounding MIDI pitches and sends corresponding Note Off messages from main-loop context.
- The barrier permits new Note Ons only after both operations have completed. This prevents a new owner from being registered in the interval between ownership cleanup and the audio queue flush.
- Explicit app panic and panel PLAY panic now use the same centralized reset path instead of maintaining separate partial ownership cleanup.

**Observed host regression result — push run #978, PASS, exact head `344e862cc45d5798a88a34ed373c9b74e6df5836`:**

- `M55-PANIC-OWN-01` passes with the main-loop reset occurring after audio panic.
- `M55-PANIC-OWN-01` also passes with the main-loop reset occurring before audio panic.
- Both orderings verify stale internal and external MIDI ownership is cleared, external MIDI Note Off is emitted, new Note Ons are blocked until the other side completes, and a fresh Note On is accepted after the barrier.
- Canonical engine C regression tests and the existing firmware acceptance script also pass in run #978.

**Limitations:** these are deterministic single-thread host ordering tests. They do not prove true ISR/main-loop interleaving, interrupt latency, target timing, or physical audio/MIDI behavior. Those remain hardware-validation items.

### B3. Queue saturation

- Flood parameter CCs while sustaining a multi-note chord.
- Verify CC coalescing remains bounded and Note Off retains the reserved queue capacity.
- Verify noncritical CV/Note On traffic cannot consume the critical reserve.
- Record dropped-event counters and the exact queue occupancy at each transition.

**Current evidence:** the canonical engine C regression suite passes the 16-entry Note Off reserve and queue-overflow tests on host. This verifies the engine queue policy, not the full app-level queue-exhaustion-to-panic integration, target timing or worst-case behavior on the FM-1.

### B4. Disconnect during sustain

- Sustain notes, then disconnect USB-C, terminate the BLE-host link, or remove a TRS source.
- BLE host: verify `plat_ble_linked()` remains down for the 100 ms debounce interval before source IDs 16–31 are released; a shorter flap must cancel the pending release.
- BLE device: apply the same debounce to `plat_ble_device() != BLE_DEV_READY`, releasing source IDs 32–47 only after a sustained loss.
- USB: verify a new `plat_midi_out_link()` generation releases source IDs 0–15. The host suite now injects a synthetic epoch into the app's extracted epoch handler and verifies both USB-only release and preservation of a simultaneous BLE owner. This proves the M55 app-level release logic, not the fm1-base platform counter: the pinned simulator only increments `usb_links` through its `usbh plug/unplug` path when USB-host mode is compiled in. That mode is not enabled for this firmware and must not be enabled merely to obtain a test PASS. A platform-counter integration test and physical USB reconnect remain pending. The API still does not report immediate physical USB detach; do not claim release at unplug.
- TRS: no source-detach signal is currently established; a missing Note Off may therefore retain ownership until another explicit release or panic.
- Reconnect and verify no stale note ownership remains.

If the platform does not expose a source-detach event, classify immediate detach cleanup as a platform/firmware gap, not a test failure to work around by manually pressing keys. BLE-host debounce and sustained-loss cleanup have host-simulator coverage in PR #106. BLE-device transition, USB epoch assertion, and physical USB/BLE/TRS behavior remain untested.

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


## Canonical bank decision and test provenance

The controlling decision is recorded in [M55_PRESET_BANK_DECISION_PR105_PR106.md](M55_PRESET_BANK_DECISION_PR105_PR106.md): **Option A**. The bank contains 16 persistent patches (12 factory + four user patches); INIT is a separate RAM-only working buffer. If displayed between the factory and user groups, the UI has 17 selectable positions: 1–12 factory, 13 INIT, 14–17 user 1–4. User 4 is valid and must be saved/reloaded; position 17 must select User 4. No seventeenth persistent patch exists.

PR #105 owns storage and preset-bank behavior. PR #106's test template records the same bank contract. FullState, RESYNC, generation-ID rejection and partial 14-bit MASTER-pair invalidation remain unimplemented; their test fields stay null until implementation and host tests exist. Do not treat template schema or planned checks as evidence.

The stock-V16 baseline and M55 implementation tests are separate runs:
- Stock V16 records observed MIDI channels and behavior only. Do not impose the M55 channel-15/channel-16 contract on V16.
- M55-only tests (CC40–54, channel isolation, source ownership, queue priority, bank persistence and future RESYNC) require an identified M55 firmware/source/build reference.
- Never combine V16 and M55 evidence into one PASS.

## Tri-state gate semantics

- `null` = untested / unproven. It forces HOLD and belongs in an unproven list, not in `blocking_items`.
- For a **positive requirement**, `false` = tested and failed; it forces HOLD and adds the exact JSON path to `blocking_items`.
- For a **defect-observation / veto field** (for example `duplicate_triggers`, `stuck_notes`, `feedback_or_echo`), `true` means the defect was observed and blocks; `false` means the test ran and the defect was absent. A null observation still forces HOLD as unproven.
- `panic_required` is a veto only when an unexpected panic was needed or recovery failed. A deliberate queue-saturation test that exercises the documented panic fallback and recovers correctly is not itself a failure; document it in notes.
- No result flag may be true in a section marked `UNTESTED`. A section marked `PASS` must have all required fields populated and source/build evidence.
- `CONDITIONAL_PASS` requires all required positive checks to be true, all required defect observations to be false, and complete provenance. It does not authorize merge or flash.

Deterministic review order:
1. Any required positive check false, or any veto field true → HOLD; add exact paths to `blocking_items`.
2. Otherwise, any required check or required defect observation null, or missing provenance → HOLD; list as unproven, not failed.
3. Otherwise → CONDITIONAL_PASS. Merge and flash remain separately authorized actions.


## PR #106 CC-input implementation-to-test traceability

The checked-in `PR106_INTEGRATED_BENCH_TEMPLATE.json` remains an unpopulated template and is deliberately not overwritten with candidate host evidence. The following M55 host results are now visible in `firmware/app/tests/basic.txt` and passed in Actions run #958 on audit branch head `4b0d5976facf4d886eabaa81b1d57703317bd529`:

| JSON field | Current evidence | Gate treatment |
|---|---|---|
| `cc_input.channel16_cc40_to_54_mapping_host_pass` | Host acceptance exercises CC40–54 at upper endpoints and checks resulting patch fields. | Host-tested; separate bench-log provenance still needs recording. |
| `cc_input.non_channel16_cc_ignored_host_pass` | Channel-1 CC40 and unknown channel/CC input leave the patch unchanged. | Host-tested; separate bench-log provenance still needs recording. |
| `cc_input.unknown_cc_ignored_host_pass` | Unknown CC number is ignored without patch mutation. | Host-tested; separate bench-log provenance still needs recording. |
| `cc_input.channel15_panel_echo_rejected_host_pass` | Incoming channel-15 note is ignored as a synth note. | Host-tested; separate bench-log provenance still needs recording. |
| `cc_input.incoming_cc_not_midi_thru_host_pass` | The input CC is explicitly checked not to return to its USB input transport. | Host-tested; separate bench-log provenance still needs recording. |
| `cc_input.cc_changes_coalesced_through_bounded_patch_queue_host_pass` | Tests prove patch handoff to the engine, but do not assert coalescing count or bounded queue occupancy under a CC flood. | Still unproven. |
| `cc_input.init_buffer_updated_only_when_init_selected_host_pass` | No dedicated INIT-versus-user/factory isolation test is present in this host script. | Still unproven. |
| `cc_input.no_flash_write_from_cc_input_host_pass` | No explicit flash-write counter assertion is present in this host script. | Still unproven. |
| `cc_input.note_off_reserve_engine_regression_pass` | Canonical engine C regression passes the event-queue overflow/reserve test. | Engine host-tested; app-level saturation and target timing remain unproven. |

The same host run also covers USB/BLE/local same-pitch ownership, source-scoped CC123, and panel PLAY panic. The app-level panic test holds one pitch from local, USB and BLE simultaneously and verifies gate closure plus local-key USB Note Off output.

The template's integrated gate still reports 34 nulls because it has not been converted into a completed evidence record with the required provenance. Do not silently treat this narrative traceability update as changing the gate JSON. The stock V16 baseline remains a separate set of physical observations and is not proven by M55 host tests.

A host PASS must cite the exact PR head / commit and CI run. A physical bench PASS must cite the M55 firmware build identity and capture/log evidence. The stock V16 baseline is not a substitute for these M55-only tests.


## Local JSON gate validator

The repository includes `scripts/validate_pr106_log.py` (Python standard library only). From the repository root:

```sh
python3 scripts/validate_pr106_log.py
python3 scripts/validate_pr106_log.py --mode v16-baseline
python3 scripts/validate_pr106_log.py path/to/bench-log.json --mode integrated
```

- Default `integrated` mode evaluates the stock-V16 baseline and the M55 PR/build checks.
- `v16-baseline` evaluates only stock-V16 baseline observations and the baseline audio check. It excludes M55 CC, source-ownership, queue, bank and RESYNC requirements, and does not treat M55 provenance as missing.
- Positive requirements use `true = conformant`, `false = tested failure`, `null = unproven`.
- Defect-observation fields use `true = defect observed / veto`, `false = tested clean`, `null = unproven`.
- The validator checks the verdict, exact blocking paths, exact in-scope unproven paths, firmware provenance, and that a subsection marked `UNTESTED` has no true result flags. It also hard-fails when a proven blocking failure/veto is simultaneously listed as unproven, even if the subsection is not marked `UNTESTED`. Setup facts such as `ble_off` are not test-result flags.
- Exit code 0 means the JSON gate is internally consistent, not that hardware passed or that merge/flash is authorized. Exit code 1 means a gate inconsistency or failed criterion; exit code 2 means the input could not be read as valid JSON / required gate structure.


## Additional host evidence — CC patch handoff and INIT isolation (26 Dec 2026)

Audit branch `audit/m55-user-patch-harness`, host validation run #52014150514, exact tested head: `02eb02b8ad509c686585ad23ccce3a7d9a8c388d`.

The new `firmware/app/tests/cc_handoff_harness.c` includes the production `app.c` and directly exercises `midi_input()`, `midi_apply_control_cc()` and `flush_patch_update()`.

- `M55-CC-HANDOFF-01`: PASS. An INIT CC edit updates the INIT RAM working mirror.
- `M55-CC-HANDOFF-01`: PASS. A non-INIT patch CC edit does not mutate the INIT working mirror.
- `M55-CC-HANDOFF-01`: PASS. A channel-16 parameter CC is injected through the real app MIDI ingress path; the mock `plat_store_save()` counter remains zero.
- `M55-CC-HANDOFF-01`: PASS. A 128-message CC40 burst before one main-loop flush leaves no intermediate patch snapshots queued and publishes exactly one final patch snapshot.
- The harness is a deterministic host test. It does not prove ISR timing, physical MIDI behavior, or absence of writes by the target flash controller; the zero-call assertion applies to the app path and mocked platform storage API in this harness.

The complete host workflow #52014150514 passed, including the canonical engine C regression suite, queue-exhaustion panic ownership harness, CC handoff harness, eight-voice host benchmark and existing firmware acceptance script.

The integrated validator still reports 34 M55/integrated and 10 stock-V16 baseline fields as untested/null, with zero recorded failures/vetoes. Both gates remain HOLD. This new host evidence does not populate the separate physical bench template and does not change the hardware-validation requirements.
