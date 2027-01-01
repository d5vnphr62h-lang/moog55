# M55 sequencer expansion — 64-step patterns and staged multi-track research

**Date:** 2026-12-28  
**Baseline:** main at 1d26a9df839d86fc3f7d576098d504b62ca99c76  
**Status:** DESIGN PROPOSAL — not approved for implementation.  
**Priority:** after deterministic C transport parity and target resource measurement.

## 1. Why this remains research-worthy

The current web transport provides a 16-pattern × 16-step Pattern Sequencer, a separate Moog 960-inspired three-row/eight-stage mode, and an arpeggiator. The native C transport has not yet established complete parity for these facilities. The 960 must remain distinct from the FM-1 Pattern Sequencer; neither should be silently treated as a substitute for the other.

The earlier backlog proposes a versioned 1–64-step format, multi-track growth from 2 to 4 and potentially 8 tracks, live recording, overdub, quantization, pattern chaining and song arrangement. These remain useful long-term ideas, but they must not be promoted to the immediate firmware scope.

## 2. Prerequisite gate: C transport parity

Before changing the patch schema:

- Port and validate the existing Pattern Seq, 960 and ARP semantics in C.
- Preserve fixed-clock timing, gate duration, swing, rests, accents, STOP/SKIP/CHAIN and note ownership.
- Define deterministic clock and transport state transitions, including stop/restart, panic, source disconnect and guaranteed Note Off.
- Keep MIDI Clock input/output separate from local clock until the firmware adapter and timing contract are validated.
- Run deterministic C/JS golden vectors on the same fixtures.

Gate: no 64-step or multi-track implementation begins until the existing single-track C transport passes its own host/parity acceptance suite and a target resource profile is available.

## 3. Versioned pattern-format proposal

Explore a versioned pattern record supporting 1–64 steps while retaining schema compatibility with existing 16-step patches.

Candidate requirements:

- Keep the existing 16-pattern bank unless a separate storage decision is approved.
- Preserve existing 16-step patterns byte-for-byte where practical; otherwise provide a deterministic, lossless migration.
- Define the semantics of step note, gate, velocity/accent, rest and tie before adding new fields.
- Specify whether pattern length is per-pattern or bank-wide.
- Specify default values for absent fields and strict rejection rules for malformed or out-of-range values.
- Keep save/load and factory patch behavior deterministic.
- Measure flash and RAM footprint before committing to 16 × 64 step storage on the FM-1.

Probability and ratchet are later optional fields, not part of the initial schema change. They require deterministic seeded behavior and a measured scheduler/event-queue budget.

## 4. Staged multi-track research

Do not start with eight tracks. Evaluate incremental capacity:

1. Two tracks: independent pattern position, mute/solo, output routing and note ownership.
2. Four tracks: prove scheduler and memory scaling; verify no track can release another track's notes.
3. Up to eight tracks: research-only ceiling, conditional on measured target CPU/RAM, event queue capacity, patch storage and 240×240 control usability.

Stock FM-1 firmware references to eight tracks or 20 shared voices are not evidence that the M55 C engine has those resources. Do not multiply the current engine voice count or add polyphony by analogy.

Each track must have explicit ownership and route identity. STOP, mute, pattern change and track disable must release only notes owned by that track. A track must not be allowed to leave a stuck gate when another track holds the same pitch.

## 5. Recording and arrangement ideas

Keep the following as separate later investigations:

- Live step record from the 27-key keyboard and selected external MIDI input.
- Note-duration capture and quantization.
- Overdub with an explicit replace/merge policy.
- Pattern chaining and song/arrangement mode.
- Track mute/solo and deterministic pattern launch.
- Arpeggiator-to-sequence capture and chord memory.
- Scale quantization.
- Probability and ratchet after scheduler/queue budget proof.

The 27 FM-1 keys remain musical input only. All editing and transport navigation must use the existing physical controls and the 240×240 display contract.

## 6. Resource and storage gates

Before any firmware implementation, measure or calculate with stated assumptions:

- Per-pattern and per-track storage bytes, including versioning and migration overhead.
- Peak RAM for pattern banks, active track state and pending event buffers.
- Worst-case scheduler cost per audio/control tick.
- Event queue occupancy under simultaneous track bursts and external MIDI.
- Note On/Off ownership table capacity and recovery behavior.
- PI32v2 target callback timing and main-loop scheduling margin.
- LCD interaction cost and whether the physical controls can expose the new features without repurposing keys.

No resource estimate may be presented as a target measurement. No voice/polyphony increase is implied by adding tracks.

## 7. Acceptance matrix for a future implementation

| Area | Required tests |
|---|---|
| Legacy migration | Load every existing 16-step fixture; preserve notes, gates, accents, length and playback |
| Pattern bounds | 1, 16, 17, 63 and 64 steps; reject 0 and 65 |
| Determinism | Fixed-clock golden vectors for each supported rate, swing and gate |
| Transport safety | STOP, restart, panic, disconnect and guaranteed Note Off |
| Multi-track ownership | Same pitch held by multiple tracks/sources; releasing one leaves others active |
| Mute/solo | Muted/soloed track transitions cannot strand notes or release another owner |
| Queue pressure | Simultaneous step bursts and external MIDI preserve critical releases |
| Storage | Independent save/load, corrupt record rejection and power-loss-safe migration |
| Target resources | Measured PI32v2 worst-case CPU, RAM/pool and queue high-water |
| FM-1 UI | All operations accessible with real controls; 27 keys remain playable notes |

## 8. Dependencies and non-goals

Related existing work includes PR #20 (960/961/962 review), PR #77 (native 960/editor), current transport tests, and the broader target verification method in PR #161. This document does not replace those PRs.

Non-goals:

- No immediate eight-track implementation.
- No assumption of stock FM-1 polyphony or track capacity.
- No change to the current monophonic M55 v1 voice baseline.
- No schema migration, patch rewrite, firmware change or workflow modification.
- No physical FM-1 flash or hardware claim.

Decision requested later: first approve the C transport parity and target profiling gates. Only after those pass should the owner decide whether to start a schema/track implementation.
