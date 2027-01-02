# M55 modern song arrangement contract — proposal

Date: 2027-01-02
Status: proposal only; does not change schema v1 or runtime
Scope: song-section sequencing for M55 WebPlayer / FM-1 software; separate from original Moog 960/962 semantics and separate from the DAW project

## Problem

The current `urn:m55:sequencer-pattern:v1` contract defines one 16-step monophonic note/gate/accent pattern. `patch.schema.json` requires exactly 16 pattern slots and rejects extra properties under `seq`. The current transport plays only the selected pattern. There is no song-order, section, repeat-count, meter-per-section or tempo-per-section object.

Consequently, a patch can store 16 patterns but cannot describe or automatically play a full song arrangement without changing the contract and transport. Adding ad hoc `song` or `chain` properties to a schema-v1 patch would violate the current contract.

## Keep these three sequencer concepts separate

1. **FM-1 Pattern Sequencer** — existing 16 slots, each up to 16 note steps. Manual pattern selection remains unchanged.
2. **Modern Song Arrangement** — a software extension that references those pattern slots in section order, with repeat counts, meter and per-section timing. It is not a feature of the original analog System 55.
3. **Moog 960/962** — historical 3 x 8 CV-stage controller plus sequential switch. It remains a separate mode with three CV rows and 8/16/24-stage pitch-chain semantics. It is not a 16-pattern song arranger or multitrack MIDI sequencer.

## Proposed versioning

Do not change `schema: 1` in place. Introduce a versioned patch contract (proposed `schema: 2` / `urn:m55:patch:v2`) with an optional `song` object. The v2 adapter must preserve the exact v1 `seq.patterns[16]` data and remain able to load schema-v1 patches as manual-pattern-only patches.

An alternative is a separate song-document file referencing an unchanged v1 patch by stable ID. This is safer for firmware banks and is the preferred first implementation if the FM-1 patch schema cannot be upgraded without impacting flash layout. The WebPlayer can load the song document as a companion asset. The native firmware bank remains untouched until its own storage/acceptance design is approved.

## Proposed song document

Illustrative shape only; not a committed schema:

```json
{
  "schema": "urn:m55:song-arrangement:v1",
  "id": "devo-whip-it-arrangement",
  "patchId": "whip-it-lib",
  "title": "Whip It",
  "source": {
    "artist": "Devo",
    "recording": "Whip It",
    "year": 1980
  },
  "sections": [
    {
      "id": "intro",
      "pattern": 1,
      "repeat": 4,
      "meter": [4, 4],
      "rate": "1/8",
      "bpm": 158,
      "part": "M55 synth/bass adaptation"
    },
    {
      "id": "interlude",
      "pattern": 6,
      "repeat": 6,
      "meter": [6, 4],
      "rate": "1/8",
      "bpm": 158,
      "part": "6/4 riff adaptation"
    }
  ]
}
```

This is a conceptual example, not validated data. Pattern numbers are human-facing 1–16; stored references should be zero-based or explicitly defined to avoid off-by-one errors. The exact repeat counts must come from verified bar-level arrangement data, not from rounded timestamps.

## Required semantics

- A section references one existing pattern slot. It does not duplicate or mutate the pattern.
- A section has an explicit repeat count, meter numerator/denominator, step rate and optional tempo override.
- A pattern's `len` defines active steps. Meter and rate must be compatible with the intended bar length; e.g. 12 eighth-note steps for one 6/4 bar.
- Rest steps remain rests; note/gate/accent semantics do not change.
- Pattern mode continues to play one selected pattern manually, exactly as today.
- Song mode advances section-by-section and repeat-by-repeat, with predictable start/stop, pause/resume and restart behaviour.
- Editing a referenced pattern updates the song because the song references the slot, not a copied snapshot. A separate snapshot/version field may be added later if immutable arrangements are required.
- The UI must show current song, section, pattern, bar/loop count and transport state.
- User can save a song document independently of the patch preset. No implicit writing to the FM-1's persistent preset bank.
- Song arrangement data must be deterministic and testable in JS and C before firmware parity is claimed.

## Boundaries and future multi-part capability

The first song contract is deliberately single-lane: it sequences the existing monophonic pattern slots. It does not claim simultaneous independent melody, bass and chord tracks.

A later multitrack extension may define multiple part lanes, each referencing its own pattern set and patch/voice configuration. That belongs to the separate DAW architecture investigation and must not be smuggled into this first song-arrangement contract.

The 960/962 remains a separate modulation/sequencing source. Its CV2/CV3 outputs can modulate tested oscillator pitch routes, but each CV row has eight stages and the 962 chain extends the pitch row, not those external CV rows. No assumption of three independent note tracks is allowed.

## Required test gates

- v1 patches still validate and load unchanged.
- v2/companion song schema rejects invalid pattern references, zero/negative repeats, unsupported meters/rates, invalid BPM and malformed section order.
- Deterministic transport tests for section advance, repeat counts, 4/4 to 6/4 transitions, tempo changes, rests, stop/restart, pause/resume and late-tick recovery.
- Pattern edit propagation: editing a referenced pattern changes subsequent playback without corrupting section order.
- No song document is silently treated as a factory patch or FM-1 persistent bank slot.
- JS/C parity for all timing calculations.
- Physical FM-1 storage/UI test before any firmware implementation is accepted.

## Decision recommendation

Start with a companion `song-arrangement:v1` document referencing an existing patch stable ID. This avoids breaking the strict v1 patch contract and avoids increasing the fixed FM-1 patch-bank payload. Implement WebPlayer playback first behind a separate Song mode. Keep Pattern mode and 960/962 mode intact. Revisit embedding `song` inside a future patch-schema v2 only after storage and firmware acceptance requirements are known.

No schema, runtime or firmware changes are authorized by this proposal.
