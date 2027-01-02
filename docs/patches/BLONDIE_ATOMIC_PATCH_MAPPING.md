# Blondie — Atomic patch mapping

**Fabric setting:** `fabric_atomic_blondie`  
**Tempo:** 135 BPM  
**Status:** Candidate records; not factory-bank entries and not yet enabled in either runtime.

## Candidate records

| User-facing label | Stable ID | Candidate-local index | Intended slot |
|---|---|---:|---|
| ATOMIC PULSE | `atomic-main-pulse` | 1 | `patch_atomic_01` |
| ATOMIC BASS | `atomic-pulse-bass` | 2 | `patch_01` (proposed user slot alias) |

The numeric `index` in these candidate files is local to the candidate collection. It is not a factory index and must not be used to overwrite factory slots 1 or 2. Both records are under `shared/patches/candidates/`, not `shared/patches/factory/`.

## Source-to-model mapping

### ATOMIC PULSE

- VCO1 saw → wave index 2.
- VCO2 square → RECT wave index 3.
- VCO2 detune +6 cents → `fine[1] = 6`.
- Filter 1850 Hz / resonance .28.
- Amp ADSR 4/190/35/120 ms → .004/.190/.35/.120 seconds.
- Drive .45 → `fx.drive`.
- Slap delay 148 ms → `fx.dly.time = .148` seconds.
- Reverb mix .22 → `fx.rev.mix = .22`.
- User's four macro defaults are represented as parameter-ID order in `macros`; the actual default positions remain design intent because the current contract stores IDs only.

**Unspecified effect parameters:** delay mix and feedback were not supplied. Candidate values .20/.20 are provisional and require listening approval. Reverb decay is set to 2 seconds as a neutral placeholder; it was not specified.

### ATOMIC BASS

- VCO1 saw / VCO2 square → wave indices 2 / 3.
- Drive .65 → `fx.drive`.
- Macro Decay .15 is provisionally reflected in amp decay .150 seconds.
- A light EG-to-filter route is represented as `EG.OUT → VCF.CV`, amount .35, as a provisional interpretation of “light filter-envelope punch”.
- The brief does not specify absolute cutoff, ADSR times, pulse width, delay or reverb. Candidate values are provisional: cutoff 1400 Hz, ADSR .004/.150/.25/.100 seconds, VCO2 pulse width .45, no delay and no reverb. These are not owner-confirmed sound-design values.

**Macro limitation:** the four macro labels/defaults and toggle endpoints are retained in each record's `origin.reconstructed` notes, but are not executable controls. The current schema's `macros` field contains parameter IDs only. Do not claim that the toggles work in WebPlayer or firmware until a versioned macro contract and runtime implementation exist.

## Sequencer verification

Both supplied patterns are preserved exactly as pattern 0:
- 16 steps;
- 135 BPM;
- 1/16 resolution;
- notes, gates and accents copied from the supplied brief.

Patterns 1–15 are structurally valid inactive placeholders (16 rests each), because the current M55 contract requires exactly 16 pattern slots per patch. They are not additional user-authored patterns.

## Macro contract refinement

A bounded v2 macro contract proposal is now documented in [M55_MACRO_CONTRACT_V2_PROPOSAL.md](../design/M55_MACRO_CONTRACT_V2_PROPOSAL.md).

The four controls are:
- **ATOMIC PULSE:** Cutoff, Resonance, Drive and Space. The supplied 0.55 / 0.28 / 0.45 / 0.38 values are normalized UI positions, not raw DSP values.
- **ATOMIC BASS:** Cutoff (Tight/Open), Resonance (Dry/Bite), Drive (Clean/Grit) and Decay (Staccato/Push). Each named position is a normalized position mapped onto the existing M55 parameter range.

A macro position is therefore a control setting, not a new sound-engine parameter. A toggle is a two-position selector that writes one of two values to the same existing parameter. No new synthesis function is implied.

**Important unresolved mapping point:** the Atomic Pulse base cutoff is 1850 Hz, while a generic 0..1 logarithmic mapping across the full M55 cutoff range would not necessarily place the knob at 0.55. The v2 adapter must preserve the authored base sound and define an explicit mapping/anchor strategy before macro controls become executable. The same applies to the bass macro positions. Until then, these values remain control-design metadata; they must not silently overwrite the base patch parameters.

## Enablement status

- Shared candidate JSON: added.
- Structural spot checks: JSON parses; each candidate has 16 patterns × 16 steps; both pattern-0 note/gate/accent arrays match the supplied data.
- WebPlayer integration: not yet performed; current WebPlayer generator does not consume this candidate directory.
- Firmware integration: not yet performed; current firmware factory generator reads the numbered legacy `patches/*.json` set and has separate bank-capacity constraints.
- Factory bank: unchanged.
- User slots: no persistent slot allocation has been made.
- Audio acceptance: pending.

## Required follow-up before activation

1. Implement the versioned macro contract from the proposal, including named labels, normalized positions, parameter mapping and toggle endpoint pairs.
2. Confirm the provisional bass sound parameters and Atomic main-patch delay mix/feedback by listening.
3. Run the shared semantic validator once available.
4. Add both candidates to WebPlayer and firmware through their target generators only after capability and bank checks pass.
5. Keep factory-bank capacity and user-slot allocation separate; do not silently assign either candidate to a factory slot.
