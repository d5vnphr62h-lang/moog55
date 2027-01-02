# Prince — When Doves Cry (inspired M55 candidate)

**Stable ID:** `when-doves-cry` · **Tempo:** 126 BPM · **Status:** candidate only.

## Sound mapping

| Parameter | M55 field | Value |
|---|---|---:|
| VCO1 saw | `params.wave[0]` | SAW (2) |
| VCO2 square | `params.wave[1]` | PUL (3), closest available waveform |
| VCO2 detune | `params.fine[1]` | +6 cents |
| Cutoff / resonance | `params.cutoff` / `params.res` | 2650 Hz / 0.32 |
| ADSR | `attack/decay/sustain/release` | 2/190/0.20/140 ms |
| Drive / reverb mix | `fx.drive` / `fx.rev.mix` | 0.28 / 0.16 |

The current M55 waveform registry has no separate square mode; PUL is used as the closest available mapping. Reverb decay is provisionally 1.0 s because the supplied brief gives mix but no decay. DryRoom uses existing reverb only; no dedicated dry-room algorithm is present.

## Sequencer

Pattern 0 preserves all 16 supplied notes, gates and accents at 126 BPM, 1/16. In particular, consecutive active gates at steps 5–6 and 13–15 are retained exactly; they have not been converted to rests or merged. Patterns 1–15 are inactive rests.

## Macros

Requested labels/positions: BiteCutoff 0.76, Resonance 0.32, Drive 0.28, DryRoom 0.24. Candidate associations are cutoff, resonance, drive and reverb mix. Schema v1 cannot encode normalized values, explicit range/anchor semantics or executable named mappings. The legacy four-ID macro list is structural compatibility only.

No runtime activation, factory slot assignment, CI validation, merge or firmware flash is claimed.
