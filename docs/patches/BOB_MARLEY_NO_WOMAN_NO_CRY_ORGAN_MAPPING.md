# Bob Marley & The Wailers — No Woman, No Cry (inspired M55 candidate)

**Stable ID:** `no-woman-no-cry-organ`  
**Display name:** `NO WOMAN NO CRY` (15-character FM-1 LCD-safe label)  
**Tempo:** 78 BPM  
**Status:** shared candidate only; not active in WebPlayer or firmware.

## Sound mapping

| Owner brief | M55 field | Value |
|---|---|---:|
| VCO1 triangle | `params.wave[0]` | TRI (1) |
| VCO2 sine | `params.wave[1]` | SIN (0) |
| VCO2 detune | `params.fine[1]` | +5.5 cents |
| Filter cutoff | `params.cutoff` | 1400 Hz |
| Resonance | `params.res` | 0.14 |
| Amp ADSR | `attack/decay/sustain/release` | 12/320/0.78/420 ms |
| Drive | `fx.drive` | 0.25 |
| Reverb mix | `fx.rev.mix` | 0.48 |

Reverb decay is provisionally set to 2.4 seconds because the brief specifies mix but not decay. This is a reconstructed value, not owner-supplied, and requires listening approval. Delay is off.

## Sequencer

Pattern 0 preserves all 16 supplied notes, gates and accents at 78 BPM and 1/16. The four active notes are MIDI 60, 59, 57 and 53, each followed by three rests. Patterns 1–15 are inactive rests to satisfy the existing 16-pattern record shape; they are not authored variations.

## Macro capability audit

Requested normalized positions and labels:

| Macro | Position | Existing parameter candidate | Status |
|---|---:|---|---|
| Warmth | 0.48 | `vcf.cutoff` | Candidate mapping only; range/anchor not defined by schema v1 |
| Detune | 0.14 | `vco2.fine` | Candidate mapping only; range/anchor not defined by schema v1 |
| Drive | 0.25 | `fx.drive` | Candidate mapping only; range/anchor not defined by schema v1 |
| HallSpace | 0.62 | `fx.rev.mix` plus `fx.rev.decay` | Requires multi-parameter macro support; schema v1 cannot express it |

The legacy four-ID macro list in the candidate is structural compatibility only. It does not encode the supplied labels or normalized positions and must not be interpreted as an executable mapping. In particular, the existing macro contract needs explicit ranges/anchors and bounded multi-target mappings before these controls can be claimed as functional.

## Compatibility and status

- Waveforms, fine detune, filter, ADSR, drive and reverb map to existing M55 fields.
- No chorus or other new DSP is requested or implied.
- The candidate contains 16 pattern slots; only pattern 0 is owner-authored.
- No factory slot or persistent user slot is assigned.
- No WebPlayer or firmware integration, runtime validation, CI result, merge or flash is claimed.
