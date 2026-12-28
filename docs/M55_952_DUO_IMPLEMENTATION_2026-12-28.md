# Model 952 DUO — implementation contract and resource model

**Date:** 2026-12-28  
**Status:** implementation work branch; proposed digital behaviour, not a claim of exact historical 952 emulation.  
**Base:** Moog M55 candidate PR #169, branch head `440a947d42e776f10116b230745e0513a9c5450a`.  
**Scope:** Moog Modeler 55 only. Eight-note polyphony remains HOLD.

## 1. Why this is a separate implementation

The existing `M55_952_MONO_RETRIG` path is a single-pitch controller. It selects one active note and routes pitch handoff to `voices[0]`. It is not duophony.

The original 952 service documentation establishes two pitch outputs and two trigger outputs; TRIG 1 is active with at least one held key and TRIG 2 with at least two. The available evidence does not fully establish exact low/high output polarity, one-key duplication, third-key policy, release reassignment or retrigger semantics. A firsthand owner report supports a high/low priority interpretation, while the later 953 guide explicitly documents low/high mapping; the 953 is corroboration only, not proof of identical 952 behaviour.

The first digital DUO implementation will therefore be labelled **952-inspired DUO (LOW/HIGH)**. It will provide two independent sounding pitches, with an explicit and replaceable allocation policy. It must not be described as exact historical 952 compatibility until confirmed by an original controller trace or hardware test.

## 2. Bounded first implementation contract

- Add an explicit per-patch DUO mode; retain OFF as the factory default.
- In DUO, track accepted held-note ownership using the app's existing authoritative `note_owners[128][12]`; do not add a competing source-ownership table.
- Maintain at most two active pitch channels:
  - Channel A: lowest held distinct MIDI note.
  - Channel B: highest held distinct MIDI note, only when at least two distinct pitches are held.
- With one distinct held pitch, only channel A is gated in this first implementation. Channel B remains idle. This is deliberately conservative because duplicate one-note output is documented for the later 953, not yet proven for the 952.
- With two or more distinct pitches, both channels are gated. For exactly two notes, A/B are the low/high notes. For three or more, the extremes remain active.
- On release, recompute the two extremes from the remaining distinct held pitches. A channel whose pitch changes receives a pitch-only handoff; it must not retrigger its envelope merely because the priority note was released.
- A newly occupied second channel receives a Note On and its own envelope trigger. A new extreme replacing an existing channel is a pitch-only handoff in v1; retrigger policy is a separately testable option, not implicit.
- Releasing one channel must never release the other channel. Duplicate source ownership of the same pitch must not cause duplicate Note On or premature Note Off.
- Panic, source disconnect and CC123 must clear all owned notes and both DUO channels deterministically.
- No dynamic allocation in the render path. All state remains fixed-size.
- Mono OFF and MONO_RETRIG behaviour, existing factory patches, and schema migration defaults remain unchanged.
- The eight-voice allocator is not enabled as a user-facing mode and is not the DUO implementation.

## 3. DSP integration strategy

The engine already reserves `M55_MAX_VOICES == 8` `m55_voice_t` slots. DUO uses only slots 0 and 1; it does not allocate two additional voice structures. A dedicated DUO mode must constrain Note On allocation, Note Off lookup and the render loop to exactly two slots. It must not temporarily enable the general eight-voice mode.

The current engine's event contract is note-based. Two distinct Note On events allocate two independent voice states; Note Off is matched by active note. The mono-only `M55_EVT_NOTE_PITCH` must not be reused to change one channel in DUO, because it currently targets voice 0 only. DUO channel handoff needs a channel-addressed pitch update or a carefully specified per-voice identity event. That event must preserve gate, envelope, oscillator/filter state and channel ownership while changing only the target channel's pitch.

The app adapter must emit a coherent ordered event batch for both channels after each accepted owner transition. Queue failure must invoke the existing panic barrier rather than leave app ownership and DSP state divergent.

## 4. Resource calculation

The current `m55_engine_t` already contains eight `m55_voice_t` records. DUO therefore adds **zero additional voice-record storage** if it reuses slots 0 and 1. It does add a bounded note-selection state and a small amount of mode/event metadata.

The current voice record fields imply a 148-byte host/PI32v2 layout under the 4-byte ABI alignment used by the target:
- oscillator phase and previous samples: 24 B;
- envelope scalars and pitch: 12 B;
- flags/enums/note plus alignment: 16 B;
- velocity, trigger countdown and age: 12 B;
- 904A filter state: 28 B;
- two 911 states: 48 B;
- two EG level scalars: 8 B.
Total: **148 B per voice**; two active records represent 296 B of already-reserved state. This is a layout calculation, not yet a compiler-measured target `sizeof`. The implementation test must assert the actual compiled `sizeof(m55_voice_t)` and `sizeof(m55_engine_t)` and report both.

The additional DUO controller must be fixed-size and bounded to 128 distinct MIDI pitches plus owner counts, or use the existing owner table to derive the low/high pair. Prefer deriving the pair from `note_owners` to avoid a second ownership ledger.

CPU: no defensible numeric estimate is available from source inspection alone. DUO is expected to render two voices instead of one in the current mono baseline, so the incremental per-sample cost is approximately one additional voice's oscillator, modulation, filter and envelope path. This must be measured with the existing host benchmark and, separately, on PI32v2 using a worst-case dual-voice patch. No WCET claim may be inferred from host timing.

## 5. Required tests

1. OFF mode: unchanged mono behaviour; factory patches remain OFF.
2. First note: channel A only; channel B remains idle.
3. Second distinct note: both channels active; pitches are low/high.
4. Third note inside the current extremes: neither channel changes.
5. New low/high extreme: only the relevant channel pitch changes; the other channel state is bitwise/statewise unaffected.
6. Release low, high, and middle notes in all orders; recompute low/high correctly.
7. One channel release must not close the other channel's gate or alter its envelope stage.
8. Duplicate same-pitch owners: one engine voice; releasing one owner keeps the pitch held.
9. Same note from multiple sources/channels: no premature release.
10. Panic, source disconnect, CC123 and queue exhaustion: both channels return to a known silent state.
11. 911 dual-envelope mode: independent EG-A/EG-B states per DUO channel.
12. Legacy ADSR mode: independent envelope state per DUO channel.
13. C/JavaScript parity for the two-channel note transition trace, if the webplayer receives the same mode.
14. Sanitizers and target package build on the exact branch HEAD.
15. Host benchmark comparison mono vs DUO; target timing remains a separate hardware gate.

## 6. Evidence boundary

- **Primary-confirmed:** two 952 pitch outputs; two trigger outputs; TRIG 1 threshold at one held key; TRIG 2 threshold at two held keys; separate pitch calibration/glide paths.
- **Supported inference:** low/high note priority for the original 952.
- **953-only corroboration:** low/high channel mapping and single-note output duplication.
- **UNVERIFIED:** exact 952 low/high polarity, one-note duplication, third-key selection, release/reassignment and retrigger semantics.
- **CI-PROVEN only after exact-head workflows pass:** host transition tests, sanitizers, target build and package audit.
- **HARDWARE-PENDING:** original 952 trace, physical FM-1 audio/latency/CPU and rescue/restore tests.

## 7. Implementation order

1. Add a channel-addressed DSP pitch update and a dedicated two-slot DUO voice limit.
2. Add a bounded low/high selection adapter using the existing app ownership authority.
3. Add per-patch DUO selection while preserving OFF defaults and old-schema migration.
4. Add 952 DUO UI status and controls without changing the existing physical layout contract.
5. Add native C transition, DSP isolation, queue/panic and sanitizer tests.
6. Add JS parity and standalone bundle coverage if the webplayer is updated in this branch.
7. Run host, persistence and target workflows on the exact branch head; report FM1Kit separately.
8. Measure target WCET and validate hardware only when a safe independent restore path exists.

No merge, firmware flash, release or license change is part of this branch.
