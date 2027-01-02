# Prince — Kiss (inspired M55 candidate)

**Stable ID:** `prince-kiss-stabs` · **Tempo:** 112 BPM · **Status:** candidate only.

## Sound mapping

| Parameter | M55 field | Value |
|---|---|---:|
| VCO1 square | `params.wave[0]` | PUL (3), closest available waveform |
| VCO2 saw | `params.wave[1]` | SAW (2) |
| VCO2 detune | `params.fine[1]` | +3.5 cents |
| Cutoff / resonance | `params.cutoff` / `params.res` | 1950 Hz / 0.34 |
| ADSR | `attack/decay/sustain/release` | 1/130/0.08/110 ms |
| Drive / reverb mix | `fx.drive` / `fx.rev.mix` | 0.22 / 0.18 |

PUL is the closest existing M55 waveform mapping for square. Reverb decay is provisionally 0.9 s; it was not supplied. The current model has no dedicated slap-room/early-reflection processor.

## Sequencer

Pattern 0 preserves all 16 supplied notes, gates and accents at 112 BPM, 1/16. Patterns 1–15 are inactive rests.

## Macros

Requested labels/positions: SnapCutoff 0.64, Resonance 0.34, Drive 0.22, SlapRoom 0.28. Candidate associations are cutoff, resonance, drive and existing reverb. Schema v1 cannot encode normalized values, explicit range/anchor or a dedicated slap-room algorithm. The legacy four-ID macro list is structural compatibility only, not executable mapping.

No runtime activation, factory slot assignment, CI validation, merge or firmware flash is claimed.
