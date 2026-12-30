# M55 17-preset bundle — native migration gap audit

**Date:** 2026-12-30  
**Branch:** `feat/m55-home-moog55-overview-2026-12-29`  
**Status:** source audit only; no preset migration or storage changes performed.

## Scope

This audit compares the isolated 17-preset JSON fixture against the current native C engine and firmware patch-state structures. The purpose is to define a safe migration boundary before writing a converter or attempting firmware persistence.

The 17 entries remain test fixtures only. They are not factory patches, user slots, or firmware storage object numbers.

## Sources inspected

- `tests/fixtures/m55-17-presets.json` — blob `982462fc9162df1d313cc9ad35a0970b6861ea27`
- `web/model.js` — blob `44a70dc601539d43e9283a7cdd75b4dba22f31e1`
- `engine-c/m55_dsp.h` — blob `7e854423cdbac577533b933b54a6ba6e62583a3c`
- `engine-c/m55_dsp.c` — blob `e0a3d802651fd1d4aa77053b2c2a22fd2fa10dfe`
- `firmware/app/patch_state.h` — blob `ccc09ea8496ee307424632f5b7fa1b0510e19fc8`
- `firmware/app/user_patches.c` — blob `2244196c61356e8888d5e3a885d2216f292c6eb3`
- `firmware/app/factory_patches.h` — blob `27b9c0a89a9523b31510da24310fae32f2d73c84`
- `firmware/app/factory_aux.h` — blob `226cc21db3f1efc89bfc575e108a6edac2a860b5`
- `docs/M55_PRESET_BANK_DECISION_PR105_PR106.md` — blob `289de39949e3eea330bebe6665a25e9f82cf99c7`

## Field compatibility

| JSON field | Native representation | Audit result |
|---|---|---|
| `params.poly`, `octave`, `master` | `m55_patch_t.poly_mode`, `octave_shift`, `master_gain` | Direct semantic mapping; range and enum checks required. |
| `wave`, `baseHz`, `fine`, `pw`, `fmIndex`, `mix` | `vco_wave[]`, `vco_base_hz[]`, `vco_fine_cents[]`, `vco_pw[]`, `vco_fm_index[]`, `mix[]` | Direct semantic mapping; waveform enum values must be translated explicitly, not copied blindly. |
| `noiseMix`, `noise` | `noise_mix`, `noise_mode` | `noiseMix` has a direct level field. `noise` must be checked against the JS enum semantics before conversion. |
| `lfoHz`, `lfoWave`, `lfoPitch`, `lfoAmp` | `lfo_rate_hz`, `lfo_wave`, `lfo_pitch`, `lfo_amp` | Direct semantic mapping with enum/range validation. |
| ADSR, cutoff, resonance, VCA curve/gain, glide | Legacy ADSR and VCF/VCA/glide fields in `m55_patch_t` | Direct fields exist. Dual-911 fields also exist, but the JSON bundle's selected envelope model must be mapped deliberately. |
| `cables[]` | `m55_cable_t cables[12]` | Endpoint and signal enums must use the exact `SRC_MAP`, `DST_MAP`, and `TYPE_MAP` translation. The C engine's `m55_cable_compatible()` is the authoritative legality check. |
| `fx` | `m55_patch_aux_t.fx` and `m55_fx_params_t` | Aux state contains drive, delay and reverb fields. Runtime handoff and audible parity need dedicated tests; field presence alone is not proof. |
| `seq` | `m55_patch_aux_t.seq` | Native state has 16 patterns × 16 steps. JSON rate strings and percentage fields need explicit conversion to native enums/integer percentages. |
| `arp` | `m55_patch_aux_t.arp` | Native state has mode, octaves, rate, gate, swing, BPM and latch. Verify exact JSON-to-enum mapping and runtime activation. |
| `s960` | `m55_patch_aux_t.s960` | Native state has 3×8 rows, ranges, stage, chain, clock, gate, root and row-3 time. Bundle values are structurally present but all-zero/default in the audited source; no populated S960 sequence is supplied. |
| `macros[]` | No equivalent four-entry macro-target/binding table in the inspected native patch structs | Unsupported in native patch state as currently inspected. Do not silently drop macro definitions or claim their behaviour is migrated. |
| `origin`, `play`, `modules`, bundle `id` | No corresponding DSP/persistence fields | Metadata may remain in an external library manifest; it is not native synthesis state. |

## Storage contract conflict — hard stop

The controlling decision document says persistent storage is exactly 16 patches: factory 1–12 plus user 1–4, with INIT as a separate RAM-only working buffer. It also fixes the four user object bases and says INIT must never be serialized as a seventeenth persistent patch.

The inspected firmware headers on this feature branch currently declare:
- `M55_FACTORY_PATCH_COUNT 14u`
- `M55_INIT_PATCH_INDEX 14u`
- `M55_TOTAL_BUILTIN_PATCHES 15u`
- `M55_FACTORY_AUX_COUNT 15u /* 14 factory patches + separate INIT */`

This is a material mismatch with the canonical bank decision. It must be reconciled in a separate, owner-reviewed bank-contract task before any preset integration, index mapping, factory regeneration, or storage write. This audit does not change those declarations or infer that one contract supersedes the other.

## Required native migration gates

1. Build a pure, offline JSON-to-native converter for tests only. It must not call firmware storage APIs.
2. Reject unknown enum names, unknown endpoints, out-of-range values, non-finite numbers, duplicate cable tuples, and unsupported required features with explicit error codes.
3. Preserve a loss report for non-DSP metadata and unsupported macro bindings. Never silently discard them.
4. Add deterministic C tests for all 17 converted DSP patches and aux states, including round-trip checks for every representable field.
5. Compare native C render output with the JS AudioWorklet renderer using fixed note/event sequences and documented tolerances. Include per-preset RMS/peak and spectral or sample-difference evidence.
6. Run dedicated native stability and loudness tests for FILTER PING (resonance 0.92; current fixture excitation is VCO1 mix 0.28).
7. Prove sequencer, arpeggiator and S960 runtime activation independently from successful struct conversion.
8. Resolve the 16-persistent-patch / current 14-factory-plus-INIT discrepancy before any library/storage integration.
9. Keep all 17 presets outside factory patches and persistent user slots until the owner explicitly approves a separate bank/library design.

## Decision

**No native migration or firmware storage write is authorized by this audit.** The next safe implementation slice is an isolated converter plus C/JS parity tests, explicitly detached from the factory bank and user storage. The bank-contract discrepancy is a blocker for any later persistent integration.


## First isolated native converter slice — 2026-12-30

A parser-independent C DSP conversion boundary has now been added:

- `engine-c/m55_preset_import.h`
- `engine-c/m55_preset_import.c`
- `engine-c/test_m55_preset_import.c`

The API accepts a typed, normalized DSP input record and a caller-supplied base patch. It performs strict enum, range, finite-number, cable-compatibility, cable-capacity and duplicate-tuple checks. It builds into a local candidate and writes the caller's output only after all checks pass, so failure leaves the output byte-for-byte unchanged. The caller-supplied base preserves existing 952 defaults rather than the converter inventing them.

The C regression is now part of `engine-c/build_and_test.sh`, which is run by the M55 host validation workflow.

**Important boundary:** this is the native typed DSP conversion layer, not yet a complete JSON parser/adapter and not a complete 17-preset migration. It does not yet convert the JSON FX/sequence/arp/S960 auxiliary state or produce a structured unsupported-field report. It is not linked into firmware and has no storage calls. Host CI for the new regression is pending at the time of this document update.
