# Song-inspired factory sequencer corrections — 2027-01-02

## Scope

Correct only the `seq` objects in three canonical factory patch JSON files. No oscillator, filter, envelope, amplifier, effect, cable, macro, arp or Moog-960 settings are intentionally changed. These are short original arrangement cues inspired by the named recordings, not note-for-note transcriptions of copyrighted compositions.

The unidentified Doors patch is explicitly out of scope until the owner confirms its title and patch identity.

## Changes

| Factory patch | Reference | Tempo | Grid | Pattern design |
|---|---|---:|---|---|
| 32 DISCO CIRCUIT | Donna Summer / Giorgio Moroder, “I Feel Love” | 126 BPM | 1/16 | Repeating eight-note low-register pulse contour with alternating rests and four accented downbeats. |
| 33 CHARIOTS FIRE | Vangelis, “Chariots of Fire” | 120 BPM | 1/8 | Sixteen-step rising/falling keyboard contour in an E-major-oriented register; two phrase accents. |
| 21 RAINGLASS GTR | Jimi Hendrix, “The Wind Cries Mary” | 91 BPM | 1/8 | Sparse, syncopated guitar-register response figure with rests and a modest swing setting. |

All three patches retain the existing 16-pattern bank. Pattern 0 is the active corrected sequence; the other pattern slots are preserved as they were.

## Musical fidelity boundary

The prior pattern 0 in all three records was a generic two-step C4 gate alternation and did not express the named reference. The replacements use song-specific tempo/feel and distinct register/rhythmic contours. They are intentionally labelled as *inspired arrangement cues*, not exact transcriptions. A claim of exact song fidelity would require an owner-supplied licensed score/MIDI reference or a more detailed owner-approved transcription brief.

## Files changed

- `shared/patches/factory/32-disco-circuit.json`
- `shared/patches/factory/33-chariots-fire.json`
- `shared/patches/factory/21-rainglass-gtr.json`
- `tests/song-pattern-contract.test.js`
- `tests/run_all.sh`

## Regression coverage

The new test checks each corrected patch's identity, tempo, rate, active pattern index, 16-step length, note contour, gate contour, and 16-pattern bank size. It also checks each step's MIDI/gate/accent ranges. It is added to `tests/run_all.sh`.

The test has been added but has not yet been executed in this environment. GitHub Actions must provide the validation result before this work is described as test-passing.

## Review boundary

- No merge performed.
- No firmware flash, deployment or release performed.
- No patch sound parameters changed intentionally.
- The Doors patch remains pending identification.
