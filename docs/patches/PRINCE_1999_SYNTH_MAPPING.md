# Prince — 1999 (inspired M55 candidate)

**Stable ID:** `prince-1999-synth` · **Tempo:** 119 BPM · **Status:** candidate only.

## Sound mapping

| Parameter | M55 field | Value |
|---|---|---:|
| VCO1 saw | `params.wave[0]` | SAW (2) |
| VCO2 square | `params.wave[1]` | PUL (3), closest available waveform |
| VCO2 detune | `params.fine[1]` | +7 cents |
| Cutoff / resonance | `params.cutoff` / `params.res` | 2400 Hz / 0.30 |
| ADSR | `attack/decay/sustain/release` | 3/210/0.25/180 ms |
| Drive / reverb mix | `fx.drive` / `fx.rev.mix` | 0.32 / 0.24 |

Reverb decay is provisionally 2.1 s; it was not supplied. The engine's PUL waveform is used as the closest existing mapping for square; this is not a claim that the engine exposes a separate square mode.

## Sequencer

Pattern 0 preserves all 16 supplied notes, gates and accents at 119 BPM, 1/16. Patterns 1–15 are inactive rests.

## Macros

Requested labels/positions: Brightness 0.72, Resonance 0.30, Detune 0.42, Space 0.36. Candidate parameter associations are cutoff, resonance, VCO2 fine and reverb respectively. Schema v1 cannot encode the normalized position, explicit range/anchor or executable mapping. The legacy four-ID macro list is structural compatibility only.

No runtime activation, factory slot assignment, CI validation, merge or firmware flash is claimed.
