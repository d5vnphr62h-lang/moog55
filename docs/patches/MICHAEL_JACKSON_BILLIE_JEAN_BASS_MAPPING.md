# Michael Jackson — Billie Jean Bass (M55 candidate)

**Stable ID:** `billie-jean-bass`  
**Display name:** `BILLIE JEAN BASS`  
**Candidate index:** 11 (interchange metadata only; not a persistent bank-slot assignment)  
**Tempo:** 117 BPM  
**Status:** Candidate; pending full Tier P CI, Tier I render and firmware capability review.

## Source fidelity

This patch is converted from the parameter and sequencer data supplied by the project owner. The 16 supplied steps are preserved exactly. This is not an independently verified note-for-note transcription of the original recording.

Only one 16-step pattern was supplied. It is stored as Pattern 1. Patterns 2–16 are silent placeholders and are not represented as finished song variations.

## Synth mapping

| Supplied parameter | M55 representation |
|---|---|
| OSC1 square | PUL (existing M55 pulse waveform) |
| OSC2 triangle | TRI |
| OSC2 detune +2.0 cents | `fine[1] = 2.0` |
| Filter cutoff 1180 Hz | `cutoff = 1180` |
| Filter resonance 0.26 | `res = 0.26` |
| Attack 2 ms | `attack = 0.002` s |
| Decay 175 ms | `decay = 0.175` s |
| Sustain 0.22 | `sustain = 0.22` |
| Release 120 ms | `release = 0.12` s |
| Drive 0.34 | `fx.drive = 0.34` |
| Reverb mix 0.12 | `fx.rev.mix = 0.12` |

Reverb decay was not provided. The candidate uses 1.2 seconds provisionally; this is an explicit assumption, not a source-derived value. Delay is off.

## Macro contract limitation

The supplied macro labels/positions are:

- SubCutoff — 0.54
- Resonance — 0.26
- Drive — 0.34
- TightRoom — 0.16

Schema v1 stores exactly four parameter IDs in `macros`; it does not encode named macro controls or normalized values. The candidate retains the known legacy parameter IDs `vcf.cutoff`, `vcf.res`, `fx.drive`, `fx.rev.mix`. The labels and positions are recorded in the source provenance only and must not be presented as active, executable macro mappings.

## Sequencer mapping

Pattern 1 uses the supplied 16 steps, at eighth-note resolution, with note, gate and accent values retained. The silent steps retain their supplied note numbers but have gate and accent set to zero.

Patterns 2–16 are silent placeholders. No additional musical phrases have been inferred.

## Validation boundary

- Candidate-only record; no factory-bank promotion.
- M55 WebPlayer model validation is expected to run through PR #230 Tier P.
- Firmware compatibility remains pending a reviewed FM-1 capability check.
- No audio render, listening acceptance or physical FM-1 test is claimed by this document.
