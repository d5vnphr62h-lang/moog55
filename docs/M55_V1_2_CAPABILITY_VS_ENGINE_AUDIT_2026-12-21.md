# M55 v1.2 Registry: Does `capability` Match the Actual Engine? (2026-12-21)

Author: Claude. Read (🔵 static inspection; nothing tested on hardware): `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c` (`m55_cable_compatible`, `sanitize_patch`, render loop), `engine-c/modules/m55_{902,911,984}.h` on `origin/main`, and `docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md`. Registry: #118 `web/m55-v1-2/m55_v1_2_schema.mjs`. Open PRs #80, #81 and #103 were **not** reread for this audit; they may change 911 and hard sync. This report assesses `main`.

## 1. Core Finding: Two Different Models

- **Engine (main):** fixed chain `3 x VCO + noise -> 984 -> 904A ladder -> 902 -> output`, plus up to `M55_MAX_CABLES = 12` cables between a fixed list of sources (VCO1–3, LFO, EG1, noise, VCF output, TRIG1, EXT1, EXT2) and destinations (VCO1/2/3 1V/oct, VCO1/2 linear FM, VCF cutoff, VCA gain, LFO rate). Not a free graph.
- **Registry/validator (#118):** free graph, up to 24 modules and 64 routes.
- Consequence: a patch accepted by the validator is **not thereby** playable by the engine. As far as inspected, there is no translation from registry patch to `m55_patch_t`. Therefore `capability: "implemented"` currently means "DSP code exists", not "reachable through a patch".

## 2. Per Registry Item (🔵)

| Registry | Label | Engine on main | Assessment |
|---|---|---|---|
| 951_KBD | implemented | Note on/off and bend as events; `M55_SRC_TRIG1` as source | Mostly; gate/trigger sources are not one-to-one (❓) |
| 921B `out_saw/pulse/triangle` | implemented | One waveform per VCO at a time (`vco_wave[i]`: sine/triangle/saw/rect); no three simultaneous outputs | Mismatch; `out_sine` missing from registry |
| 921B `in_pitch_cv` | implemented | `M55_DST_VCO{1,2,3}_1V_OCT` | Correct |
| 921B `in_fm_lin_ac` | implemented | Only `M55_DST_VCO{1,2}_LIN_FM`; VCO3 has no linear-FM destination; depth `vco_fm_index` 0..1 × 240 Hz | Partial |
| 921B `in_fm_exp` | implemented | No separate destination; 1V/oct is already exponential | ❓ Two registry ports, one engine destination |
| 921B `in_fm_lin_dc`, `in_sync`, `in_pwm_cv` | planned | Not present; PWM is static (`vco_pw` 0.05..0.95); hard sync is in open #103 | Correct for main |
| 903A | implemented | White/pink noise, fourth 984 input | Correct |
| 984_MIXER | implemented | Fixed sum of VCO1–3 + noise (`m55_984_process_sample`), levels `mix[]`/`noise_mix` before it; not patchable | Partial: DSP exists, but four inputs cannot be freely patched |
| 911_EG | implemented | **Not integrated:** render uses older `envelope_step()`; `m55_911` has unit tests only (confirmed by code and module-chain audit) | Overstated; label should be "isolated primitive" |
| 904A_VCF | implemented | Ladder LPF integrated; cutoff CV 4 octaves/unit; resonance 0..0.96 | Correct |
| 902_VCA | implemented | Integrated (`m55_902_gain`) | Correct |
| OUT_BUS | implemented | `master_gain` 0..1 | Correct |
| 960_SEQ, 921A, 904B, 914, 911A, 961, 962, 992, 993 | planned | Absent | Correct |
| **LFO** | missing | Engine has a **global LFO** (`M55_SRC_LFO_OUT`, 4 waveforms, 0.05..40 Hz, also a destination `LFO_RATE`) | Registry omits an engine capability; historical status ❓, treat as a software extension |
| EG1_OUT, EXT1/EXT2 sources | missing | Present in engine | Registry omits them |

## 3. Relevant to the 921B Decision (Facts, Not a Conclusion)

- The engine types the **cable** (`sig_type` AUDIO/CV/GATE/TRIGGER); the registry types the **port**.
- `m55_cable_compatible`: an AUDIO cable from VCO1–3, noise or VCF output is permitted to `LIN_FM`, `VCF_CUTOFF` and `VCA_GAIN` (audio-rate modulation). A CV cable from VCO1–3 or VCF output is permitted to 1V/oct, cutoff and gain (VCO as modulation source).
- The engine therefore already permits something the validator currently rejects (audio to CV). Whether the engine is historically correct is ❓; this is an engine design choice, not a source fact. The 921B outputs must be checked against manuals or technical sheets, as the owner requested.

## 4. Engine Parameter Ranges (Input for V2: Parameter Schema)

`sanitize_patch` **clamps** values; it does not reject them. Ranges: master 0..1; LFO rate 0.05..40 Hz; LFO waveform 0..3; `lfo_pitch`/`lfo_amp` 0..1; glide 0..2 s; `noise_mix` 0..2; `mix[i]` 0..1; envelope attack 0.0005..10 s, decay 0.001..10 s, sustain 0..1, release 0.001..10 s; cutoff 20..18000 Hz; resonance 0..0.96; `vca_base_gain` 0..1; VCO base frequency 1..10000 Hz; fine -100..100 cents; `vco_pw` 0.05..0.95; `vco_fm_index` 0..1; octave shift -4..4; cable amount -1..1. 911 module: duration 0..10 s (delay/attack/decay/release).

The registry validator accepts `attack: -5` and `decay: 1e9`; the engine would clamp them. Registry fixtures use 911 names (attack/decay/sustain/release); the 911 module also has `delay`.

## 5. Recommendations (to the Owner; Nothing Changed)

1. Define `capability` explicitly, e.g. `integrated` (reachable through `m55_patch_t`), `isolated` (code + test, not in render path), `planned`. 911 would then be `isolated`; 984 "integrated, not freely patchable".
2. Add an `engineTarget` field per registry port (e.g. `M55_DST_VCO1_LIN_FM`, `none`). Then "is this registry patch playable by the engine?" becomes testable, and a future compile step (registry → `m55_patch_t`) can address the rejects in the table.
3. Add LFO/EG1/EXT as explicit **software extensions** (as the owner decided for the hybrid simulator model), separate from historical modules.
4. Add a per-module parameter schema from section 4, with a decision to reject or clamp (the engine clamps).

## 6. Not Done

No hardware, no CI, no engine run. #80/#81/#103 not reread. No historical sources for 921B outputs or 984 consulted.

## 7. Executed After Owner Approval (2026-12-21)

Recommendations 1 and 2 were implemented in `web/m55-v1-2/m55_v1_2_schema.mjs` (only there; engine, firmware, factory presets and `main` unchanged):
- `capability` now has values `integrated` / `isolated` / `planned` (`M55_CAPABILITIES`). `911_EG` is `isolated`. Strict mode requires `integrated`; error messages are unchanged.
- Every port has `engineTarget`: `{src}` or `{dst}` (with `instances` for `{n}`), `{fixed}` for behavior implicit in the fixed chain, or `null`. 984 inputs and 921B outputs carry a `note` describing the limitation.
- Test `a2/a2_5_engine_target.test.mjs` (8/8, exit 0) reads `engine-c/m55_dsp.h` and checks every `src`/`dst` name exists in `m55_src_t`/`m55_dst_t`, direction matches, and `integrated` has a target while `isolated`/`planned` have `null`. A deliberately falsified name makes the test fail.

Not yet done (recommendations 3 and 4): add LFO/EG1/EXT as software extensions and define a parameter schema. `engineTarget` does not check whether a cable combination is accepted by `m55_cable_compatible`, and there is no compile step to `m55_patch_t`. The `911_EG` label depends on #80/#81 (not reread).
