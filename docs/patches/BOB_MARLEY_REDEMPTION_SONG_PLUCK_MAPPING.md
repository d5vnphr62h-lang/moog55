# Bob Marley — Redemption Song (inspired M55 candidate)

**Stable ID:** `redemption-pluck`  
**Display name:** `REDEMPTION PLUCK`  
**Tempo:** 116 BPM  
**Status:** shared candidate only; not active in WebPlayer or firmware.

## Sound mapping

| Owner brief | M55 field | Value |
|---|---|---:|
| VCO1 saw | `params.wave[0]` | SAW (2) |
| VCO2 triangle | `params.wave[1]` | TRI (1) |
| VCO2 detune | `params.fine[1]` | +2.5 cents |
| Filter cutoff | `params.cutoff` | 1550 Hz |
| Resonance | `params.res` | 0.16 |
| Amp ADSR | `attack/decay/sustain/release` | 2/260/0.12/310 ms |
| Drive | `fx.drive` | 0.18 |
| Reverb mix | `fx.rev.mix` | 0.34 |

The short attack, low sustain and decay envelope provide the plucked articulation using existing M55 controls. This is a synth patch inspired by the reference, not an acoustic-guitar model or transcription.

Reverb decay is provisionally 1.8 seconds because the brief specifies mix but not decay. This value requires listening approval. Delay is off.

## Sequencer

Pattern 0 preserves all 16 supplied notes, gates and accents at 116 BPM and 1/16. Notes are MIDI 43, 45, 47, 43, 48, 52, 50 and 47, each followed by a rest. Patterns 1–15 are inactive rests to satisfy the existing 16-pattern record shape; they are not authored variations.

## Macro capability audit

| Macro | Position | Existing parameter candidate | Status |
|---|---:|---|---|
| PluckTone | 0.52 | `vcf.cutoff` | Candidate mapping only; range/anchor not defined by schema v1 |
| Detune | 0.16 | `vco2.fine` | Candidate mapping only; range/anchor not defined by schema v1 |
| WoodBody | 0.18 | No direct parameter | Tonal descriptor only; no acoustic-body resonator exists in current M55 |
| Room | 0.45 | `fx.rev.mix` and potentially `fx.rev.decay` | Requires explicit mapping/range; schema v1 cannot encode named normalized macro mappings |

The legacy four-ID macro list in the candidate is structural compatibility only. It does not encode the supplied labels or normalized positions and must not be interpreted as an executable mapping. No unsupported wood-body DSP is introduced.

## Compatibility and status

- Waveforms, fine detune, filter, ADSR, drive and reverb map to existing M55 fields.
- No new DSP feature is requested or implied.
- The candidate contains 16 pattern slots; only pattern 0 is owner-authored.
- No factory slot or persistent user slot is assigned.
- No WebPlayer or firmware integration, runtime validation, CI result, merge or flash is claimed.
