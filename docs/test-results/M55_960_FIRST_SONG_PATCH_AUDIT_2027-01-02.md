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


## Follow-up: generated patch-library evidence

The generated `docs/PATCH_LIBRARY.md` was inspected on this audit branch. It is generated from `patches/*.json`; therefore its descriptions are useful for classification and provenance, but do not by themselves prove the contents of the sequencer arrays or active sequencer mode.

The first four entries clarify the earlier review queue:

| Generated library entry | Provenance / musical role visible in the library | 960-first implication |
|---|---|---|
| LUCKY MAN | HISTORICAL; mono lead, legato/glide; the cited 1976 source describes a synth-agnostic patch, not a sequenced song transcription | Do not automatically treat as a song-sequencer patch. Inspect actual pattern use before assigning 960. |
| TOMITA CHOIR | HISTORICAL; poly pad/chord patch, one octave down; source describes a sound patch, not a sequenced song transcription | 960 is optional only if a deliberate CV-motion arrangement is added; no basis yet to replace its keyboard/chord role. |
| FRANKEN SWOOSH | HISTORICAL; one-shot envelope/filter sweep, not the previously assumed “Frankenstein” song patch | Correct the earlier queue label: this is not evidence for a Frankenstein song arrangement. Keep outside song-patch classification unless a separate source patch is found. |
| POP CORN | RECONSTRUCTION; source notes explicitly say the 16-step pattern is original, not the recorded melody; short envelope and filter blip per note are part of the described play behaviour | High priority for an articulation-preservation test. 960 is not rejected yet, but shared gate must be shown to preserve each note/filter accent before any conversion. |

This also corrects the earlier preliminary queue: the generated library excerpt does not substantiate “Frankenstein”, “Karn Evil 9”, or “Tangerine Schulze” as names of the current factory entries. They may exist in other candidate or branch data, but that must be established from their actual JSON files before they are treated as factory patches. The prior six-item queue is therefore a source-discovery queue, not a verified list of six current factory song patches.

No sequencer classification is upgraded to `960_FIRST` on the basis of the generated library text alone. The next required evidence is the underlying JSON's `seq.kind`, populated `s960` rows/stage data, and actual pattern/gate/accent arrays.


## Follow-up: exact factory JSON inspection

The generated-library entries were traced to their underlying JSON records on this audit branch. This is stronger evidence than the generated descriptions alone.

### KARN EVIL 9 SEQ — existing 960 mode

File: `patches/11-karn-evil-9.json`

Verified record fields:
- `modules` includes `S960`; `seq.kind = "960"`.
- `s960.chain = 1` (8 stages), `clock = 4.6 Hz`, `gate = 0.5`, `root = 48`, all eight stage modes NORMAL.
- Row 1 contains the eight-step pitch contour; row 2 contains a separate CV contour; row 3 is constant at 2 V and `r3t = false`.
- Cable `S960.CV2 -> VCF.CV` at amount 0.6 is present, in addition to the EG-to-filter cable.
- `seq.patterns[0]` has length 8 and contains an 8-note pattern with all gates on and two accent flags. This legacy pattern array is still present while 960 is selected.

Assessment: `960_FIRST — ALREADY SELECTED`. The basic architecture matches the documented design: row 1 supplies the sequencer pitch lane and row 2 modulates the filter. However, the accent flags in the legacy FM-1 pattern array are not evidence that the 960 renderer reproduces accents. Confirm whether the 960 runtime consumes any accent information; if not, either document that the pattern's accents are intentionally non-operative in 960 mode or provide an equivalent 960 CV accent contour. Do not silently switch to FM1, because the patch explicitly uses the 960 as its defining architecture.

### TD SCHULZE SEQ — existing 960 mode, incomplete route evidence

File: `patches/12-tangerine-schulze.json`

Verified record fields:
- `modules` includes `S960`; `seq.kind = "960"`.
- `s960.chain = 2` (16 stages), `clock = 3 Hz`, `gate = 0.7`, `root = 45`, all eight stage modes NORMAL.
- Rows 1 and 2 contain distinct 8-stage CV contours; row 3 is constant at 2 V and `r3t = false`.
- The first ordinary pattern has length 16 and contains 16 active note steps; this is legacy pattern data and must not be assumed to drive the 960 while `seq.kind = "960"`.
- Current patch cables route LFO and EG to VCF, but there is no `S960.CV2` or `S960.CV3` cable in the record.

Assessment: `960_FIRST — EXISTING 960 MODE; ROUTING REVIEW REQUIRED`. The 16-stage chain is plausible, but the stated design says row 2 is a second pitch line. The record does not show a CV2/CV3 cable to an oscillator input. Unless the renderer has a separate implicit second-pitch route (not established by the inspected model mapping), row 2 is currently populated but not demonstrated to reach its intended destination. Resolve this discrepancy before calling the patch complete. Preserve the 960 mode; do not convert it to FM1 as a shortcut.

### POP CORN — FM-1 mode, 960 conversion not yet justified

File: `patches/04-pop-corn.json`

Verified record fields:
- `seq.kind = "FM1"`; no S960 module in the active module list; all three 960 rows are zero.
- Pattern 0 is 16 steps at 132 BPM and 1/16 rate. Every step has gate 1; accent flags vary (three accented steps in the first 16-step pattern).
- The sound description requires staccato pulse notes and a filter blip per note; the patch has an EG-to-VCF cable.

Assessment: `PATTERN_REQUIRED — PROVISIONAL`. This is not a hard incompatibility finding: a 960 CV row might encode a per-stage filter accent contour, but only if the renderer and gate timing reproduce the per-note envelope behaviour. The current record has no such 960 contour or cable. Keep the FM-1 pattern as the reference implementation until an A/B mapping proves note pitch, repeated-note articulation, gate timing, and filter accents are preserved.

### Source-label correction

The generated library entry is `FRANKEN SWOOSH`, not a verified Frankenstein song patch. Its exact source file was not established in this inspection; it remains outside the confirmed song-sequencer inventory. `LUCKY MAN` and `TOMITA CHOIR` are sound-patch reconstructions with placeholder/non-musical sequencer data and should not be counted as song arrangements merely because their records contain a `seq` object.

## Updated verified classifications

| Patch | Verified classification | Next action |
|---|---|---|
| KARN EVIL 9 SEQ | `960_FIRST — ALREADY SELECTED` | Verify whether legacy accent flags have any meaning in 960 mode; document or add an equivalent CV accent contour. |
| TD SCHULZE SEQ | `960_FIRST — EXISTING MODE; ROUTING REVIEW REQUIRED` | Resolve the populated row-2 pitch contour with no explicit CV2/CV3 oscillator cable. |
| POP CORN | `PATTERN_REQUIRED — PROVISIONAL` | Preserve FM1 reference; test a 960 filter-accent mapping before any conversion. |
| LUCKY MAN | Not a confirmed song arrangement | Leave outside song-patch sequencer inventory. |
| TOMITA CHOIR | Not a confirmed song arrangement | Leave outside song-patch sequencer inventory. |
| FRANKEN SWOOSH | One-shot sound reconstruction, not confirmed Frankenstein song patch | Leave outside song-patch sequencer inventory. |

No patch JSON was modified. These findings are audit-only and do not alter the factory bank or runtime.
