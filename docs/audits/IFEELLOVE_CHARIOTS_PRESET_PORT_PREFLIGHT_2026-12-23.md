# Preset port compatibility — I Feel Love and Chariots of Fire

Status: implementation preflight / not yet playable
Branch: `feature/i-feel-love-chariots-preset-port`
Base: `firmware/first-flashable-mvp-plan-2026-12-18`
Scope: Moog55 only. No FM1UNE or Roland S-760 files are part of this work.

## Decision

The native firmware implementation is relevant, but `firmware/app/app.c` is not the preset source. The existing source chain is:

`patches/01..12 JSON` → `firmware/generate_factory_patches.py` → generated `firmware/app/factory_patches.c` and `factory_aux.c` → `app.c` preset selection → canonical `engine-c/m55_dsp.c`.

Do not hand-edit generated C tables. Do not edit the existing twelve factory JSON files as part of this candidate.

## Target parameter mapping

| Requested control | Canonical JSON field | Native DSP / aux field | Port status |
|---|---|---|---|
| Oscillator waveform | `params.wave[i]` | `vco_wave[i]` | Direct; SAW=2, RECT/PULSE=3 |
| Oscillator pitch / octave | `params.baseHz[i]` | `vco_base_hz[i]` | Direct frequency mapping; one octave down from 440 Hz = 220 Hz |
| Fine detune | `params.fine[i]` | `vco_fine_cents[i]` | Direct; semitones × 100 = cents |
| Pulse width | `params.pw[i]` | `vco_pw[i]` | Direct |
| Noise colour | `params.noise` | `noise_mode` | Direct; pink is non-zero |
| Noise level | `params.noiseMix` | `noise_mix` | Direct |
| Low-pass cutoff | `params.cutoff` | `vcf_cutoff_hz` | Direct |
| Resonance | `params.res` | `vcf_resonance` | Direct numeric value, but perceptual calibration not established |
| Amp ADSR | `attack/decay/sustain/release` | `env_attack_s/env_decay_s/env_sustain/env_release_s` | Direct |
| VCA gain | `params.vcaGain` | `vca_base_gain` | Direct |
| Reverb wet | `fx.rev.mix` | `fx.reverb_mix` in aux | Direct |
| Reverb feedback | No equivalent | Native aux has `reverb_decay` | **Not equivalent; do not copy feedback into decay** |
| High-pass filter | No field/module | No HPF in current native DSP patch structure | Unsupported |
| Independent filter ADSR | No independent second EG in `m55_patch_t` | Only one native ADSR in `m55_patch_t` | Unsupported as a separate envelope |
| 960 clock / stage data | `s960` | `m55_s960_config_t` | Metadata exists; native firmware explicitly refuses to start 960 mode |
| Pattern sequencer | `seq` | `m55_seq_config_t` | Supported; distinct from a real Moog 960 |

## Candidate A — I Feel Love

Requested sound parameters that map directly:

- VCO1: saw; 220 Hz base reference (one octave below the 440 Hz reference).
- VCO2: rectangular/pulse; PW 0.35; +6 cents.
- VCO3: saw; −5 cents.
- Noise: off; `noiseMix=0`.
- LPF: 280 Hz; resonance 0.42.
- Amp ADSR: 0.004 / 0.14 / 0.0 / 0.08 seconds.
- Reverb wet: 0.12.

Unimplemented / unresolved:
- HPF 60 Hz cannot be represented in the current native patch structure.
- Independent filter EG2 (0.002 / 0.16 / 0.05 / 0.09) cannot be represented. Do not collapse it into the amp ADSR.
- Reverb feedback 0.45 has no direct native parameter equivalent. A decay value must not be invented.
- The eight-step note sequence was not supplied. The transport can be configured at 126 BPM and 1/16, length 8, but the actual eight note/gate values still need a defined musical pattern. 126 BPM at 1/16 yields 8.4 step events per second.

Sequencer distinction:
- Firmware pattern mode can play an eight-step 1/16 pattern at 126 BPM.
- Firmware `M55_SEQ_960` is explicitly blocked with `960 NOT PORTED`; do not mark this candidate as a working 960 sequence.

## Candidate B — Chariots of Fire

Requested sound parameters that map directly:

- VCO1: saw; 440 Hz reference.
- VCO2: saw; +11 cents.
- VCO3: rectangular/pulse; PW 0.50; 220 Hz reference; −7 cents.
- Noise: pink; `noiseMix=0.02`.
- LPF: 420 Hz; resonance 0.25.
- Amp ADSR: 0.14 / 0.45 / 0.85 / 0.75 seconds.
- Reverb wet: 0.42.

Unimplemented / unresolved:
- HPF 45 Hz cannot be represented in the current native patch structure.
- Independent filter EG2 (0.18 / 0.55 / 0.60 / 0.65) cannot be represented. Do not collapse it into the amp ADSR.
- Reverb feedback 0.84 has no direct native parameter equivalent. Native aux stores reverb decay, not feedback.
- The intended live-play behaviour is compatible with leaving the pattern transport inactive; no melody sequence is required.

## Sequencer conversion note

The web transport computes 1/16 step duration from BPM as `60 / BPM × 0.25`. At 126 BPM this is approximately 0.11905 seconds, or 8.4 Hz. The native firmware transport uses its own tick scheduler and must be checked with a host test before claiming timing parity. The preset JSON must retain `seq.rate="1/16"`, `seq.bpm=126`, and an eight-step pattern for the pattern-sequencer approximation.

## Bank and generator constraints

- `firmware/generate_factory_patches.py` currently requires exactly twelve numbered factory JSON files and emits the native factory table from the first twelve sorted files.
- Its auxiliary generation expects thirteen numbered JSON files (twelve factory plus `13-init.json`).
- Firmware exposes twelve factory slots, a separate INIT working buffer, and four user slots.
- Simply adding `14-*.json` and `15-*.json` does not add factory slots; the generator deliberately slices to twelve and checks exact counts.
- Do not replace existing factory presets without a separately approved migration.
- Preferred first validation: create two candidate JSON definitions outside the numbered factory bank and build a candidate loader/fixture path, or use user slots only after confirming the user-slot save/load contract and the JSON-to-user conversion path.

## Required work before declaring either preset implemented

1. Confirm the webplayer's actual runtime parameter semantics for resonance, pulse width, noise gain and reverb.
2. Define the eight I Feel Love pattern notes, gate values and accents, or explicitly leave the pattern as a documented editable template.
3. Decide how the missing HPF and independent filter envelope are handled: explicit omission in a first approximation, or a separately scoped DSP feature. Do not silently fake them.
4. Establish a defensible mapping from requested reverb feedback to the native reverb decay model, using tests/listening; otherwise preserve only wet mix and disclose the limitation.
5. Add candidate fixtures and generator validation without modifying the twelve protected factory JSON files.
6. Run generator, host build, unit/contract tests and C/JS parity checks. Keep hardware flashing out of scope.

## Safety / governance

- No existing factory preset changed.
- No generated C file changed.
- No DSP renderer changed.
- No firmware flashed.
- No PR merged and no main-branch change.
- This document is a compatibility preflight, not a claim that the presets are already installed or playable.
