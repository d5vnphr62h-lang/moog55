# FM-1 / M55 event routing contract

**Status:** architecture proposal for the next implementation stage.  
**Related work:** PR #44's MIDI output/reconnect hardening is being re-based onto current `main` for PR #45. This document does not claim that a central event router, USB/BLE dual routing, AUv3 adapter, or physical-device validation is already implemented.

## 1. Target pipeline

```text
INPUT ADAPTERS
  USB MIDI IN | BLE MIDI IN | local 27-key keyboard | encoders/buttons | sequencer | arpeggiator
        |
        v
NORMALISATION
  source | semantic domain | timestamp | MIDI channel | event type | owner token | origin/route
        |
        v
CENTRAL ROUTER
  validation | ownership | priorities | echo policy | route selection | RESYNC policy
        |
        +--------------------+----------------------+----------------------+
        |                    |                      |
        v                    v                      v
DSP EVENT QUEUE         HOST-FEEDBACK QUEUE      MIDI OUTPUT ROUTES
sample/frame timed      coalesced, non-RT        USB MIDI OUT / BLE MIDI OUT
        |                    |                      |
        v                    v                      v
921 -> 904A -> 911       LEDs / 240x240 display   Notes / CC / transport
       -> 902 -> 984      parameter readouts       explicit route policy
```

The DSP modules form a patchable signal graph; the line above is a functional overview, not a claim that every patch must wire them in one fixed serial order.

## 2. Event contract

MIDI 1.0 does not transport a general-purpose `source`, `owner`, or `origin` field. Those fields must be attached by the application when an event enters the system and retained internally while it is routed.

Minimum logical fields:

| Field | Purpose |
|---|---|
| `source` | USB MIDI, BLE MIDI, local key, local encoder/button, sequencer, arpeggiator, or host resync |
| `domain` | Note/gate, parameter/control, clock/transport, feedback, or resync |
| `timestamp` | Monotonic arrival time and, for DSP events, target audio frame/sample |
| `channel` | MIDI channel where applicable; not a substitute for semantic domain |
| `type + payload` | Note On/Off, CC, pitch bend, clock, transport, parameter update, LED/display feedback, etc. |
| `owner` | Stable token identifying the source instance that opened a note/gate |
| `route` | Explicit input/output endpoint and forwarding policy; never inferred from a display label alone |

A future C representation should use fixed-size values and bounded queues. Do not allocate memory, wait on a mutex, call USB/BLE APIs, or perform display work from the audio callback.

## 3. Ownership and Note On/Off rules

A note is not owned merely by its pitch. Track ownership at least by:

`(owner token, source, channel, note, destination route)`

Rules:

1. Record ownership only after a Note On has actually been accepted by its destination.
2. A Note Off may release only the matching owner's note on the route captured at Note On.
3. A sequencer Note Off must not silence a same-pitch note held by the local keyboard or external MIDI.
4. Output/channel changes must clean up the old route before changing configuration. Future Note Off events must not be redirected to the new route.
5. Input and selected-output disconnect, STOP and PANIC must invalidate or release the affected owners/routes deterministically; a disconnected output must not retain stale route ownership until a later reconnect. Cleanup must not send a broad CC123 to unrelated MIDI devices or channels.
6. Repeated same-pitch notes require a defined overlap policy. The web transport currently schedules gates by pitch; the external MIDI adapter therefore keeps a FIFO of successful route captures per pitch. A future unified router should replace this adapter-local bookkeeping with explicit owner tokens.

The current PR #45 code work hardens the webplayer's existing sequencer and virtual-key paths. It is not yet a full cross-source ownership implementation inside the DSP engine.

## 4. Echo prevention and output filtering

Source labels alone do not stop MIDI feedback. The router must enforce a policy for every event and destination.

- An event received from USB is not automatically sent back to that same USB endpoint.
- An event received from BLE is not automatically sent back to that same BLE endpoint.
- USB-to-BLE or BLE-to-USB forwarding is disabled unless an explicit bridge route is configured.
- Local keyboard, sequencer and arpeggiator events may be sent to a selected FM-1 output only when MIDI OUT is enabled and the output is positively classified/selected according to the current profile.
- Host feedback (LEDs, display, parameter echoes) is a separate semantic domain; it must not be interpreted as a musical Note On or fed back into the DSP note path.
- Clock and transport messages have their own route and duplicate-suppression rules. Do not treat them as ordinary notes or generic CC.
- USB MIDI and USB Audio are separate streams. Audio presence is not proof of MIDI routing.

The initial browser implementation intentionally selects one input and one output. No automatic USB/BLE merging or silent failover is permitted. Simultaneous USB and BLE output is a later explicit routing feature, not an implicit fan-out.

## 5. Real-time DSP versus host I/O

The audio path must remain deterministic:

- Convert external/local events to a normalised, validated internal form before they reach the audio thread.
- Transfer DSP-bound events through a bounded queue with explicit overflow handling and sample/frame timestamps.
- Keep USB, BLE, browser callbacks, MIDI port enumeration, logging, LED updates and display rendering outside the audio callback.
- If the DSP queue is full, use a documented policy: preserve critical Note Off/STOP/PANIC events, report dropped non-critical control updates, and never silently leave a gate open.
- Host feedback uses a separate queue. Parameter displays can coalesce to the latest value; note releases and transport stop messages must not be coalesced away.

### DSP module integration

| Module | Role in the M55 signal graph | Integration requirement |
|---|---|---|
| 921 | VCO / oscillator source | Consume pitch and modulation events at deterministic frame boundaries |
| 904A | Low-pass filter | Receive audio plus validated cutoff/resonance CV/control values |
| 911 | Envelope generator | Gate/trigger ownership and retrigger semantics must be explicit |
| 902 | VCA | Apply envelope/control changes without host-I/O dependencies |
| 984 | Mixer | Mix signal paths; control changes arrive through the same bounded DSP event mechanism |

The existence, completeness and C-test coverage of each module must be verified independently. In particular, 921 and 904A must not be described as fully integrated until their source, tests and patch-graph connections are confirmed on the current mainline.

## 6. RESYNC authority and state convergence

RESYNC is not a generic instruction to overwrite every value.

- Define the authority for each state domain: local panel, M55 patch/engine, host/DAW automation, sequencer, or firmware session.
- A resync message must identify whether it is a full snapshot or a delta, its source, and a generation/version.
- A snapshot may initialise a newly connected endpoint. It must not silently overwrite a newer local edit.
- Parameter updates should have an explicit merge rule (for example, host-authoritative automation only for parameters currently under host control).
- LED/display feedback is derived from the accepted state after routing; it must not itself become a new control event.
- On reconnect, first clear stale notes/gates and establish endpoint identity; then send a bounded state snapshot according to the authority policy.

This prevents value drift and feedback loops between local encoders, DAW automation and host-driven resync.

## 7. Timing and transport separation

Keep these event families distinct:

- **Notes/gates:** ownership, velocity, retrigger and release.
- **Parameters/encoders:** absolute values versus relative deltas; preserve the selected encoding mode per profile/learned control.
- **Clock/transport:** MIDI Clock, Start, Continue, Stop and sequencer run state.
- **Host feedback:** LED state, display tiles, selected page, parameter readouts and bank/session information.
- **RESYNC:** snapshot/delta reconciliation with explicit authority.

BLE-MIDI may have more variable latency and throughput than USB. It must not be allowed to block the DSP path or delay local panel feedback. A future implementation should measure latency and jitter on actual hardware rather than assuming a fixed BLE timing budget.

## 8. Platform adapters

- **Browser:** Web MIDI adapter for supported desktop/Android runtimes. Feature-detect `requestMIDIAccess`; do not infer availability from browser branding.
- **Native iOS / AUv3:** separate adapter using the host/OS MIDI facilities (CoreMIDI and the AUv3 host's MIDI APIs). An AUv3 plug-in must not assume arbitrary raw USB/BLE access outside the host-provided interfaces.
- **Firmware:** separate hardware adapter and target build. Browser success does not prove firmware correctness.
- **Shared core:** normalisation, ownership rules, routing policy and DSP event semantics should be shared conceptually and, where build constraints permit, implemented in a platform-neutral C core. USB, BLE, browser, AUv3 and physical controls remain separate adapters.

## 9. Required regression scenarios

| Scenario | Expected result |
|---|---|
| Same FM-1 visible over USB and BLE | Only the explicitly selected input is consumed; no duplicate notes |
| USB input event arrives | No automatic echo to USB output |
| BLE input event arrives | No automatic echo to BLE output |
| Local and sequencer play same pitch | Releasing one owner does not cut the other |
| Sequencer repeats a pitch | Each successful external Note On is paired with its captured route/channel |
| Change output while notes are held | Old route receives cleanup; new route does not receive stale Note Off |
| Change Note Channel during a gate | Old channel is cleaned; later releases cannot target the new channel by accident |
| Disconnect/reconnect selected output | No silent failover; stale notes are cleared before state is restored |
| STOP / PANIC | Critical note/gate releases take priority and are bounded |
| LED mirror on/off/profile change | Only stock V16 LED semantics are used; LED notes never enter the musical-note path |
| RESYNC races with local encoder | Explicit authority/version rule decides; no oscillating parameter values |
| BLE latency spike | DSP callback remains bounded; host feedback may lag/coalesce without blocking audio |

Host tests with mocked ports verify routing logic only. USB-C, BLE-MIDI, physical key LEDs, DAW round trips and timing must still be tested on the owner's hardware.

## 10. Scope boundary for PR #45

PR #45 is intended to:
- port the reviewed PR #44 MIDI output/reconnect hardening onto the current mainline without importing stale snapshots;
- preserve FM-1-only MIDI OUT and FM-1-only CC123 cleanup;
- capture output ID/channel for every successful virtual-key or sequencer Note On and use that captured route for Note Off;
- make stock V16 key-LED cleanup profile-safe;
- add regression coverage and regenerate the standalone bundle from source;
- add this routing contract as the basis for the next implementation slice.

PR #45 does **not** yet implement the central cross-platform event router, simultaneous USB+BLE routing, RemoteFM1 SysEx/tiles, AUv3, firmware flashing, or physical hardware support. Those require separate scoped work and validation.


## 11. Native firmware MIDI control input slice (2026-12-19)

The native M55 firmware now has a deliberately small first input contract; this is not yet the full central router described above.

- Musical Note On/Off remains accepted on channels 1–14. Channel 15 is reserved for the M55 panel-output subset and is ignored on input, preventing an echoed panel message from becoming a synth note.
- Channel 16 is the dedicated absolute-CC control channel. Supported CCs are 40–54 only; all other CCs are ignored. This avoids CC16–22 (panel encoders) and CC7/39 (MASTER). The map is documented in `docs/FM1_MIDI_TWOWAY_BLE.md`.
- CC123 releases only notes owned by the exact input transport+channel token. A pitch still held by another source remains gated. While the arpeggiator is active, source ownership is removed from its held-note set; the arpeggiator's configured latch behavior remains authoritative.
- Incoming CC values update the main-loop edit mirror. Multiple changes within one input frame are coalesced into one patch snapshot and passed to the existing bounded SPSC patch queue (`M55_PATCH_QUEUE_CAP`); the audio callback consumes that snapshot at a render boundary. No allocation, flash write, USB/BLE call, or UI work is performed by the audio callback for these updates.
- The firmware does not MIDI-thru incoming notes or CCs. Channel separation and no-thru behavior are the current echo guard; per-endpoint origin tokens and multi-host conflict arbitration remain future central-router work.
- The event ring is a 128-slot SPSC ring with 127 usable entries (one slot distinguishes full from empty). The non-critical path rejects Note On/CV/bend traffic when only the final 16 usable entries remain; critical Note Off can consume those 16. If the ring is completely full and another Note Off cannot be enqueued, the app requests global panic so a gated voice is not silently stranded. CC123 uses the same critical release path.
- The panic is a two-sided barrier: the main loop clears internal source ownership and external MIDI-output ownership and sends required external Note Offs; the audio side discards stale queued events before closing voice gates. New ownership is blocked until both halves complete.
- The PI32v2 event ring and patch queue are explicitly single-core SPSC. Do not add a second producer or enable CPU2 without replacing the synchronization design and validating the new producer/consumer topology.

This first map intentionally controls only existing M55 patch fields. It does not copy stock V16 CC70–93 FX mappings and does not claim GarageBand transport/mixer/track control.


## 12. 952-inspired monophonic priority/retrigger — patch-local M55 control

The owner-approved 952-inspired feature is a monophonic note-selection mode, not a FM Tune pitch-recovery mechanism and not a duophonic audio path.

- The setting is stored per patch: OFF / MONO RETRIG, LOW / HIGH / LAST priority, and NONE / ANY NEW KEY / NEW EXTREME retrigger.
- All factory patches remain individually OFF and their controls are locked OFF. INIT and user patch slots can opt in; user patch schema 4 persists the setting. Older user schemas migrate in RAM with OFF defaults and are only rewritten by explicit SAVE.
- The existing app `note_owners[128][12]` remains the authoritative source-owner table. The 952 helper consumes only accepted owner transitions and tracks per-pitch refcounts/priority; it does not duplicate source identity or transport ownership.
- A patch-local setting change is deferred until the current owner set is empty. This avoids changing priority semantics halfway through held notes.
- A retrigger edge is a Note On to the selected mono pitch. A priority handoff without retrigger is `M55_EVT_NOTE_PITCH`, preserving gate and envelope state. Final release remains a critical Note Off.
- If a pitch-only handoff cannot be queued, the app requests the existing global panic rather than leaving the engine voice inconsistent with the owner table.

This remains monophonic. No FM Tune detector, YIN, PCM window, pitch-guard or vocal recovery logic is applicable. Full duophonic audio remains outside this feature.
