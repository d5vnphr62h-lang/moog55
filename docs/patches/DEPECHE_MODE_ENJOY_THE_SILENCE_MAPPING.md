# Depeche Mode — Enjoy the Silence (inspired M55 candidate)

**Stable ID:** `enjoy-the-silence`  
**Display name:** `ENJOY SILENCE` (15-character FM-1 LCD-safe label)  
**Tempo:** 113 BPM  
**Status:** shared candidate only; not active in WebPlayer or firmware.

## Sound mapping

| Brief | M55 field | Value |
|---|---|---:|
| VCO1 saw | `params.wave[0]` | SAW (2) |
| VCO2 triangle | `params.wave[1]` | TRI (1) |
| VCO2 detune | `params.fine[1]` | +4.5 cents |
| Filter cutoff | `params.cutoff` | 1650 Hz |
| Resonance | `params.res` | 0.22 |
| Amp ADSR | `attack/decay/sustain/release` | 6/420/0.40/550 ms |
| Drive | `fx.drive` | 0.20 |
| Reverb mix | `fx.rev.mix` | 0.52 |

Reverb decay is provisionally 3.2 seconds because the brief did not specify it. Delay is off. Both choices are explicitly provisional.

## Sequencer

Pattern 0 contains the exact 16 notes, gates and accents supplied by the owner at 113 BPM and 1/16. Patterns 1–15 are inactive rests to satisfy the existing 16-pattern record shape; they are not authored variations.

## Macro capability audit

Requested normalized positions and labels:
- Cutoff 0.58 → existing `vcf.cutoff`.
- Detune 0.22 → existing `vco2.fine`.
- Chorus 0.35 → **not supported**: the current M55 parameter registry and FX engine have no chorus control or chorus DSP. This must remain unavailable; delay is not chorus and must not be presented as such.
- HallSpace 0.68 → existing reverb controls, but a faithful HallSpace macro needs a multi-parameter mapping (at least reverb mix and decay). The current macro proposal is single-parameter and therefore insufficient for this macro.

The candidate's legacy four-ID macro list is a compatibility placeholder only; it must not be interpreted as executable label/value mapping. In particular, `fx.dly.mix` must not be represented as Chorus. The normalized values are preserved in the owner brief and this document until the versioned macro contract supports explicit multi-parameter mappings and unavailable-capability reporting.

## Compatibility and status

- Waveforms, fine detune, filter, ADSR, drive and reverb map to existing M55 parameters.
- No new DSP feature is requested or silently added.
- Chorus is unsupported by the current engine; do not claim parity for that control.
- Candidate has 16 pattern slots; pattern 0 is owner-authored and remaining patterns are inactive rests.
- No factory slot or persistent user slot is assigned.
- No WebPlayer or firmware integration, runtime validation, CI result, merge or flash is claimed.
- Audio preview supplied separately is an approximate offline synthesis, not a render from the production M55 engine.
