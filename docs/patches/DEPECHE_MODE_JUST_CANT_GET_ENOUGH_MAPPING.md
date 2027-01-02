# Depeche Mode — Just Can't Get Enough (inspired M55 candidate)

**Stable ID:** `cant-get-enough` · **Tempo:** 128 BPM · **Status:** candidate only.

## Sound mapping

| Parameter | M55 field | Value |
|---|---|---:|
| VCO1 square | `params.wave[0]` | PUL (3), closest available waveform |
| VCO2 saw | `params.wave[1]` | SAW (2) |
| VCO2 detune | `params.fine[1]` | +4 cents |
| Cutoff / resonance | `params.cutoff` / `params.res` | 2350 Hz / 0.28 |
| ADSR | `attack/decay/sustain/release` | 2/145/0.14/120 ms |
| Drive / reverb mix | `fx.drive` / `fx.rev.mix` | 0.20 / 0.18 |

The current M55 waveform registry has no separate square mode; PUL is used as the closest available mapping. Reverb decay is provisionally 0.75 s because the supplied brief gives mix but no decay. ShortRoom uses existing reverb only; no dedicated room algorithm is present.

## Sequencer

Pattern 0 preserves all 16 supplied notes, gates and accents at 128 BPM, 1/16. The repeated notes with active gates at steps 1–5 and 7–13, plus the two explicit rests at steps 6 and 14, are retained exactly. Patterns 1–15 are inactive rests.

## Macros

Requested labels/positions: BrightCutoff 0.70, Resonance 0.28, Drive 0.20, ShortRoom 0.22. Candidate associations are cutoff, resonance, drive and reverb mix. Schema v1 cannot encode normalized values, explicit range/anchor semantics or executable named mappings. The legacy four-ID macro list is structural compatibility only.

No runtime activation, factory slot assignment, CI validation, merge or firmware flash is claimed.
