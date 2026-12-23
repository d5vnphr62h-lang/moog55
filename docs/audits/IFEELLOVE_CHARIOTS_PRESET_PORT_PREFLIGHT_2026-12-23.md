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


## Candidate JSON files created on this branch

Two non-factory candidate definitions have now been added:

- `patches/candidates/i-feel-love.json`
- `patches/candidates/chariots-of-fire.json`

Both parse as JSON and pass a structural check for the expected three-oscillator, 16-pattern, and 960 metadata shapes. Their requested oscillator, pitch, ADSR, filter, noise and reverb-wet values are present.

Important boundaries:
- The files are deliberately under `patches/candidates/`, not in the numbered factory bank.
- The current generator only reads the twelve numbered root-level factory files, so these candidates are not automatically compiled into `factory_patches.c` and are not yet selectable in either player.
- I Feel Love has an eight-step 1/16, 126 BPM pattern template, but all note gates are rests. No bassline notes were invented.
- Chariots of Fire is marked for live keyboard play; its pattern transport is not enabled.
- Both candidates retain the schema baseline reverb decay of 2.0 s solely because the current schema requires a decay value. This is not a conversion of the requested feedback values and remains a known approximation gap.

## Webplayer implementation check

Inspection of `web/model.js` confirms that the current webplayer exposes one ADSR set (`attack`, `decay`, `sustain`, `release`) and one EG source (`EG.OUT`). It does not expose a second independent filter ADSR. The AudioWorklet uses the same single-envelope patch model. Therefore the independent EG2 limitation applies to both current webplayer and native firmware, not just firmware.

The web model also confirms:
- pulse width is represented by `params.pw[i]`;
- pink noise is selected by `params.noise=1`, with level controlled separately by `params.noiseMix`;
- resonance is exposed as `params.res` (UI range 0–0.96);
- reverb exposes `fx.rev.mix` and `fx.rev.decay`, not a feedback control.

## Verification performed

- Candidate JSON parse: PASS for both files.
- Candidate structural checks: PASS for both files.
- Existing `patches/01-lucky-man.json` blob SHA remains `3dd1e1ada47c1fb8f388411f96636279381df538` (unchanged).
- No firmware build, generator run, browser playback test, C/JS audio-parity test, or physical-device test has been performed in this environment. The candidates are data drafts only.


## Implementation update — web catalog inclusion

Date: 2026-12-23

- Assigned catalog indices 14 (I FEEL LOVE) and 15 (CHARIOTS FIRE); existing indices 1–13 were left unchanged.
- Updated `tools/build_patches.js` to include sorted JSON files from both `patches/` and `patches/candidates/`.
- Updated `tests/patches.test.js` to load both directories and require 15 unique, schema-valid presets.
- Regenerated `web/patches.js` with 15 presets and extended `docs/PATCH_LIBRARY.md` with both candidate entries.
- The two candidate JSON files remain under `patches/candidates/`; they are not included in the 12-slot native factory generator, which intentionally reads only the numbered root-level factory bank.
- No factory preset, firmware source, generated firmware C table, user-slot persistence code, main branch, or hardware state was changed.
- Static JSON/catalog assembly checks passed. The Node audio regression suite, browser playback, native firmware host tests, target build, and physical-device tests have not yet been run on this branch.

## Remaining firmware port gate

The native firmware currently has 12 factory presets plus four persistent user slots and a separate INIT working buffer. Candidate presets 14 and 15 are now available in the web catalog only. Native firmware inclusion requires a deliberate user-slot seeding/default policy and a dedicated parity/acceptance pass; do not silently repurpose persistent user slots or alter the protected factory bank. The requested HPF, independent EG2, and reverb feedback controls remain unsupported in the current native patch model and must remain explicitly documented as approximations.


## Native firmware seed implementation

- Empty persistent USER slot 1 now receives the I FEEL LOVE native fallback; empty USER slot 2 receives CHARIOTS FIRE. A valid existing schema-1/schema-2 saved user record is loaded first and is never replaced by the seed.
- The seed is RAM-only until the user explicitly invokes SAVE. The existing A/B persistence object and schema remain unchanged. USER 3/4 retain their existing INIT-template behavior.
- The FM-1 display shows the candidate name only while the slot is using its unsaved seed; saved user slots retain their generic USER labels. No automatic flash write or migration is performed.
- Native seed mapping covers the currently supported three VCOs, oscillator frequencies/detune/pulse width, pink noise level for Chariots, single amp ADSR, LPF cutoff/resonance, and reverb wet mix. Target mono policy remains in force.
- HPF, independent EG2, and reverb feedback are not falsely represented as implemented. I Feel Love's sequencer metadata remains a rest-only template because the exact source bassline was not specified. Chariots is live-keyboard oriented; its fallback pattern gates are cleared.
- Added host acceptance assertions for both fallback presets and retained user-slot save/load checks. Host validation is running on this feature branch; final pass/fail is pending.
- No factory patch, persistent user object, license, main branch, or hardware state was modified.


## Validation checkpoint

- Native FM-1 host acceptance: PASS on the feature branch. This includes selecting both unsaved candidate defaults, checking oscillator/filter/envelope/noise/reverb parameters, confirming both sequencer templates are rest-only, and retaining the existing user-slot SAVE/LOAD regression.
- Web patch catalog regression: PASS. Generator reports 15 patches; all 15 validate, render audible finite output, and pass cable/depth behavior checks.
- Native FM-1 target package: PASS. Development package identity `FM-1_1200`; package size 616,895 bytes; SHA-256 `2d1bd8da4ca41eb48d879c003c22c14816ee36b73975b2182c12e5864fa9cf24`. Build artifact ID: `17712816550`.
- Linker size report: image 173,308 bytes; RAM code 3,752 / 32,768 bytes; RAM .data+.bss 40,076 / 98,304 bytes; pool 225,804 / 344,064 bytes.
- Generated `web/patches.js`, `docs/PATCH_LIBRARY.md`, and `dist/m55-pocket.html` are now regenerated from the 15-preset source and committed on this feature branch.
- The complete `tests/run_all.sh` repository-wide suite has not yet passed on the final generated-output commit; the prior CI attempt stopped at the expected stale standalone bundle check, before running that suite. Re-run full CI after the generated standalone commit.
- This is a development package only. No firmware was flashed, and no physical FM-1 validation has been performed.
