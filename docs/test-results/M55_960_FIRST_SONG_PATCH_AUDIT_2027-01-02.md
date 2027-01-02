# M55 960-first song-patch audit — 2027-01-02

## Decision to apply

For every song-oriented patch, evaluate the Moog 960 as the preferred sequencer first. Use the ordinary FM-1 16-step pattern sequencer only when the arrangement's note, gate, accent, timing, or routing requirements cannot be represented faithfully by the current 960 implementation.

This is a routing/arrangement preference, not permission to rewrite source notes or promote candidate patches into the factory bank.

## Runtime facts verified on the Tier P branch

Source inspected:
- `web/model.js`
- `shared/contracts/moog-960.schema.json`
- `shared/contracts/patch.schema.json`
- `shared/contracts/sequencer-pattern.schema.json`
- `engine-c/test_m55_960_cv_routes.c`

The WebPlayer model defines:
- Three rows × eight stages.
- 962-style chaining up to 24 stages.
- Per-row voltage ranges of 2 V, 4 V, or 8 V.
- Stage modes NORMAL, SKIP, STOP.
- Row 2 and row 3 exposed as S960.CV2 and S960.CV3, mapped to the engine's EXT1 and EXT2 CV sources.
- CV destinations include oscillator 1V/oct inputs and other supported destinations, subject to the actual cable compatibility and renderer implementation.
- A shared 960 gate; row 3 can optionally act as timing (`r3t`).

The native test `engine-c/test_m55_960_cv_routes.c` provides positive renderer evidence for:
- EXT1 → VCO2 1V/oct.
- EXT2 → VCO3 1V/oct.
- Simultaneous EXT1/EXT2 routes producing two oscillator pitches.

These tests prove those exact routes only. They do not prove every possible 960 route, arbitrary independent gates, or complete song-arrangement fidelity.

## Selection rules

Prefer 960 when:
1. The source arrangement needs two synchronized CV-controlled oscillator lines.
2. A stepped CV/modulation contour is musically central.
3. An 8-, 16-, or 24-stage structure fits the 960's chain and stage behaviour.
4. Shared gate timing is acceptable, or stage SKIP/STOP semantics can reproduce the required rests and stops.
5. The required CV destinations are supported and renderer-tested.

Prefer the ordinary pattern sequencer when:
1. Every note needs an independently specified gate or articulation that the shared 960 gate cannot reproduce.
2. Per-step accent/velocity differences are essential and cannot be represented by the available CV destinations.
3. A source phrase requires a 12-step or other irregular grid that cannot be represented faithfully by the current 960 clock/stage model.
4. The arrangement needs independent timing between lines, beyond the current shared gate/clock model.
5. The required route or behaviour lacks renderer evidence.

Do not infer that a 960 is unsuitable merely because a pattern has 16 steps. Check 8/16/24-stage mapping, chaining, rests, timing, CV range/root, and actual destination routes first. Conversely, do not call a patch 960-compatible just because an `s960` object exists in its JSON.

## Candidate data warning

A sample Tier P candidate (`boney-m-rasputin-bass`) was inspected directly:
- `seq.kind` is `FM1`.
- `S960` is not listed in its active module list.
- Its three 8-stage CV rows are all zero.
- Its ordinary sequencer contains populated note/gate/accent data.

This demonstrates that the presence of the required `s960` record in the shared patch contract is not evidence that the patch has been programmed for 960. The full candidate set still requires a systematic per-record inventory; no claim is made here that every candidate has identical 960 data.

## First review queue — existing song-linked factory patches

The following six song-linked patches have preserved owner-supplied pattern data and should be assessed against the 960-first rule before further arrangement work:

| Patch | Initial review focus | Decision |
|---|---|---|
| Lucky Man | Whether two oscillator CV lanes can represent the intended linked parts while preserving source timing | Pending detailed mapping |
| Tomita Choir | Slow/long CV contours and synchronized oscillator movement | Pending detailed mapping |
| Frankenstein | Whether the riff/oscillator roles benefit from dual CV lanes; preserve note articulation | Pending detailed mapping |
| Pop Corn | Dense note/gate/accent contour; test whether shared gate loses articulation | Ordinary sequencer provisional |
| Karn Evil 9 | Existing 960-oriented project history; inspect actual row/stage and CV destination mapping | Highest-priority 960 candidate |
| Tangerine Schulze | Existing 960-oriented project history; inspect actual row/stage and CV destination mapping | Highest-priority 960 candidate |

These are triage priorities, not final conversion decisions. Existing patterns must remain unchanged until an equivalent 960 mapping has been verified.

## PR and CI boundary

At the time of this audit:
- PR #191 remains an open Draft; its WebPlayer model work includes the 960 controls and CV2/CV3 source mapping.
- PR #230 remains an open Draft; Tier P framework work is not merged.
- PR #232 remains an open Draft and is based on the Tier P branch. Its current head is `c2fbfe697a69a4905efcc8c2d59f1ff380c4605c`. No workflow run was returned for that exact head in the inspected Actions lookup. The green Tier P run on the base commit is not evidence for the PR #232 changes.

## Required next audit work

1. Inventory all song candidates and factory song patches: active sequencer type, populated 960 rows, stage modes, chain length, clock, root, row-3 timing, active pattern lengths, note/gate/accent variation.
2. For each song, map source parts to 960 CV rows and oscillator destinations; record source evidence and octave/root assumptions.
3. Test whether shared gate and stage SKIP/STOP preserve the source rhythm.
4. Mark each patch `960_FIRST`, `PATTERN_REQUIRED`, or `NEEDS_SOURCE_EVIDENCE`, with a short reason.
5. Add regression tests that compare preserved owner-supplied note data and validate any proposed 960 mapping.
6. Only then implement 960-first selection or arrangement changes. Run validation on the exact PR head.

## Safety boundary

This is an audit record only. No patch data, factory bank, firmware, runtime behaviour, or PR state was changed. No PR was merged and no firmware was flashed.
