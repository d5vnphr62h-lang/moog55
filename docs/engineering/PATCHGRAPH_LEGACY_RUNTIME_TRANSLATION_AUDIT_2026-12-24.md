# PatchGraph legacy runtime translation audit

**Date:** 2026-12-24  
**Status:** Source audit complete; bounded C/JS sidecar metadata and destination accumulation implemented and host-tested; source-tap execution and renderer integration not implemented  
**Repository:** `d5vnphr62h-lang/moog55`  
**Branch:** `feature/patchgraph-runtime-implementation-2026-12-24`  
**Baseline:** PR #129 integration source carried by this branch

## 1. Purpose and boundary

This document records what an eventual legacy modulation/control adapter must preserve when translating the existing patch cable records into a separately represented PatchGraph legacy-route namespace.

This is not a request to promote legacy cables into main-audio graph edges. The 111 legal legacy tuples remain legacy modulation/control routes. No renderer, AudioWorklet, firmware, factory preset, licence, numeric module ID or numeric port ID is implemented or changed by this audit.

The audit is based on the C implementation in `engine-c/m55_dsp.c`, the C types in `engine-c/m55_dsp.h`, the JS implementation in `web/m55-worklet.js`, and the 984/902 modules called by the existing render path.

## 2. Source compatibility matrix

The compatibility function is a classifier. It does not itself translate, scale or execute a route.

| Signal type | Source set | Destination set | Legal count |
|---|---|---|---:|
| AUDIO | VCO1.OUT, VCO2.OUT, VCO3.OUT, NOISE.OUT, VCF.OUT | VCO1.LIN.FM, VCO2.LIN.FM, VCF.CUTOFF, VCA.GAIN | 20 |
| CV → LFO.RATE | LFO.OUT, EG1.OUT, VCF.OUT, TRIG1, EXT1, EXT2, VCO1.OUT, VCO2.OUT, VCO3.OUT | LFO.RATE | 9 |
| CV → other destinations | LFO.OUT, EG1.OUT, VCO1.OUT, VCO2.OUT, VCO3.OUT, VCF.OUT, EXT1, EXT2 | VCO1/2/3.1V/OCT, VCO1/2/3.PWM, VCF.CUTOFF, VCA.GAIN | 64 |
| GATE | LFO.OUT, EG1.OUT, TRIG1 | VCF.CUTOFF, VCA.GAIN, LFO.RATE | 9 |
| TRIGGER | LFO.OUT, EG1.OUT, TRIG1 | VCF.CUTOFF, VCA.GAIN, LFO.RATE | 9 |
| **Total** | | | **111** |

The 329 rejected combinations inside the valid enum Cartesian product and the three invalid-enum boundary cases remain covered by the shared 443-case fixture.

## 3. Runtime source taps and sampling scope

The existing runtime does not use a single universal source tap. Sampling depends on the destination path.

| Legacy source | Runtime value | Effective scope / timing |
|---|---|---|
| VCO1/2/3.OUT | Previous oscillator sample for the current voice | PER_VOICE; one-sample delayed tap, read before the current oscillator update |
| LFO.OUT → per-voice destination | Current LFO sample for the current output frame | GLOBAL; broadcast into each active voice's modulation calculation |
| LFO.OUT → LFO.RATE | Previous-frame LFO sample stored in `lfo_prev_sample` / `this.lfoPrev` before the current LFO phase update | GLOBAL; one-frame feedback tap |
| EG1.OUT → per-voice destination | Current voice envelope value returned by `envelope_step()` | PER_VOICE; current frame, after envelope update |
| EG1.OUT → LFO.RATE | Voice 0 `env_level` read before the per-voice envelope update | GLOBAL legacy tap; pre-update voice-0 value |
| NOISE.OUT | One `noise_sample()` / `this.noise()` value generated before the voice loop | GLOBAL; same frame sample reused by every active voice |
| VCF.OUT → per-voice destination | Previous VCF output stored on the current voice | PER_VOICE; one-sample delayed tap |
| VCF.OUT → LFO.RATE | Voice 0 previous VCF output | GLOBAL legacy tap |
| TRIG1 → per-voice destination | Current voice trigger countdown state, converted to 0 or 1 before decrement | PER_VOICE; short trigger pulse |
| TRIG1 → LFO.RATE | Voice 0 trigger countdown state before the voice loop | GLOBAL legacy tap |
| EXT1 / EXT2 | Engine-wide external value | GLOBAL; same value available to all voices |

The distinction between per-voice taps and LFO.RATE taps is material: EG1 → LFO.RATE is sampled from voice 0 before the current frame's envelope update; VCO/VCF/TRIG voice-derived sources use voice 0 for LFO.RATE; and LFO.OUT → LFO.RATE uses the previous-frame LFO sample. These are not sums or averages across voices.

The one-frame delayed VCO and VCF taps are part of the existing behavior. An adapter must not silently replace them with same-frame graph outputs.

## 4. Destination accumulation and scaling

The runtime accumulates cable contributions additively. The source value is multiplied by the sanitized cable amount before destination-specific scaling.

| Destination | Accumulator / scaling | Final use |
|---|---|---|
| VCO1/2/3.1V/OCT | `cv[i] += source * amount` | Added as octave CV in the exponent of the note-to-frequency conversion; total CV is clamped to ±8 octaves by the frequency helper |
| VCO1/2.LIN.FM | `fm[i] += value * fmIndex[i] * 240 Hz` | Added to oscillator frequency, then frequency-clamped |
| VCO1/2/3.PWM | `pwm[i] += value * 0.45` | Added to base pulse width, then pulse-width-clamped to 0.05–0.95 |
| VCF.CUTOFF | `cutoffMod += value * 4 octaves` | Sum clamped to ±8 octaves; cutoff is multiplied by `2^cutoffMod`, then clamped to 20–18,000 Hz |
| VCA.GAIN | `gainMod += value` | Added to `baseGain * envelope * velocity`; gain clamped to 0–1.5 and squared when exponential mode is enabled |
| LFO.RATE | `lfoMod += source * amount * 4 Hz` | Added to base LFO rate and clamped to 0.05–40 Hz |

Constants and source evidence:
- `M55_LIN_FM_MAX_HZ = 240.0f` in `engine-c/m55_dsp.h`.
- `M55_VCF_MOD_OCTAVES = 4.0f` in `engine-c/m55_dsp.h`.
- VCA gain law is implemented in `engine-c/modules/m55_902.c` and mirrored by JS `vca902()`.
- PWM's 0.45 multiplier and destination accumulators are in the C and JS render loops.

## 5. Signal-type caveat: GATE and TRIGGER are not discrete destinations

The compatibility function accepts GATE and TRIGGER only for LFO.OUT, EG1.OUT or TRIG1 sources routed to VCF.CUTOFF, VCA.GAIN or LFO.RATE.

After compatibility filtering, the render loop does not branch on signal type. AUDIO, CV, GATE and TRIGGER contributions all follow the same numeric `source * amount` path and the same destination accumulator/scaling. For TRIG1, the source itself is represented as a 0/1 pulse; for EG1 and LFO, the source remains a continuous float even when the cable's declared type is GATE or TRIGGER.

Therefore:
- Do not infer edge-triggered envelope retrigger, gate ownership, note-gate semantics or discrete event routing from the legacy GATE/TRIGGER enum.
- Preserve the declared signal type as legacy metadata for compatibility and round-trip fidelity.
- Preserve the actual numeric legacy behavior unless a later, separately approved semantic migration explicitly changes it.

## 6. Sanitization, ordering and cable identity

C and JS both:
1. Limit the input cable array to the first `M55_MAX_CABLES` / `MAX_CABLES` records (twelve).
2. Discard null/disabled records and records rejected by the compatibility function.
3. Clamp amount to the finite range [-1, 1], using zero for non-finite values.
4. Keep accepted records in their original relative order.

However, both implementations compact accepted records into a new cable array. Neither `m55_cable_t` nor the sanitized JS cable object stores the original array index. The current render loops therefore see the compacted index, not the source patch's original cable index.

This means original cable identity is **not preserved by the current runtime representation**. The fixture's `original_cable_index` invariant is a forward requirement for any future adapter/diagnostic representation, not evidence that the current C/JS runtime already preserves it.

Required adapter behavior:
- Capture the original source-array index before filtering/compaction.
- Retain the original source, destination, declared signal type, enabled state and sanitized amount.
- Preserve the stable order of accepted routes.
- Do not use the compacted runtime index as a substitute for original cable identity.
- Do not change the existing twelve-record input bound or legacy sanitizer behavior as part of this adapter-only work.

## 7. Bounded sidecar record contract

The first adapter implementation should build a bounded sidecar table outside the audio callback. It must not rewrite the legacy patch's cable array or add graph renderer work to the callback.

Logical record fields (not a public PatchGraph ID schema):

| Field | Contract |
|---|---|
| `original_cable_index` | Original index in the input patch array, 0–11 |
| `src`, `dst`, `signal_type` | Original legacy enum values, retained exactly |
| `enabled` | Original enabled flag |
| `amount_sanitized` | Finite amount clamped to [-1, 1], non-finite fallback zero, matching existing sanitization |
| `compatibility` | Explicit legacy-compatible / disabled / incompatible disposition |
| `source_tap` | Symbolic source tap from the source/sampling table above |
| `evaluation_scope` | GLOBAL for LFO.RATE legacy evaluation; PER_VOICE for the per-voice modulation loop |
| `destination_transform` | Symbolic transform: CV_OCTAVES, LIN_FM_HZ, PWM_DELTA, VCF_CUTOFF_OCTAVES, VCA_GAIN_ADD or LFO_RATE_HZ |
| `stable_order` | Accepted routes retain the order of their original cable indices |

The table capacity is bounded by the existing twelve-cable input limit. Keep rejected/disabled entries as metadata if identity and diagnostics require them, but they must not be evaluated. Only records classified as legal, enabled legacy routes are active. No dynamic allocation, graph compilation or endpoint-ID lookup belongs in the audio callback.

This record is an adapter/diagnostic representation. It is not a new PatchGraph module/port registry and does not change the legacy render path.

## 8. Translation boundary and implementation contract

The adapter should be a sidecar translation layer with two distinct outcomes:

1. **Legacy route record:** a legal legacy tuple retains its original legacy source/destination/type/amount identity, source tap contract, sampling scope, destination scaling and original cable index. It remains in the legacy modulation/control namespace.
2. **Rejected record:** disabled, invalid or incompatible records remain rejected under the existing sanitizer/compatibility rules; they must not be reinterpreted as main-audio graph edges.

No legal legacy tuple in the 111-case matrix is promoted to the first-slice main-audio graph. In particular:
- VCO/NOISE/VCF AUDIO cables to FM, cutoff or gain remain audio-rate modulation routes, not MIX/VCF/VCA bus connections.
- NOISE.OUT → VCF.CUTOFF or VCA.GAIN as legacy AUDIO modulation is distinct from the new main-audio NOISE.OUT → MIX.IN4 broadcast.
- The legacy route's source sampling delay and scaling must not be replaced by the new graph endpoint's audio-bus semantics.

## 9. C/JS parity risks to test before implementation

The current 443-case test proves compatibility classification parity, not runtime translation parity. A future adapter test should independently cover:

- Stable preservation of original cable indices when disabled or incompatible records precede legal records.
- Stable accumulation order when multiple routes target one destination.
- Per-voice versus global source selection.
- Voice-0-only legacy tap for LFO.RATE.
- Pre-update EG sampling for LFO.RATE versus post-`envelope_step()` EG sampling for per-voice destinations.
- Previous-frame VCO and VCF taps.
- Shared per-frame NOISE sample across all active voices.
- Amount sanitization for NaN, infinities and out-of-range values.
- Each destination's scaling and final clamp.
- GATE/TRIGGER declared types following the same numeric accumulator path as other accepted types.
- First-twelve cable bound and enabled/compatible filtering.

The runtime adapter should not be declared complete from classification parity alone. A first source-derived expected-value fixture is now present at [legacy_runtime_semantics_v1.json](../../tests/fixtures/legacy_runtime_semantics_v1.json). It covers LFO.RATE voice-0 pre-update EG sampling and previous-frame LFO feedback, per-voice envelope sampling, previous-oscillator FM, LFO-to-PWM scaling, numeric GATE/TRIGGER behavior, shared per-frame NOISE, external CV scaling and future original-index preservation. It is a design fixture and is not yet consumed by executable tests. Runtime parity needs independent expected-value fixtures derived from the PR #129 source behavior, rather than only comparing newly written C and JS implementations to each other.

## 10. Disposition

**Source audit: COMPLETE. Bounded metadata and destination-accumulation sidecar: IMPLEMENTED AND HOST-TESTED. Source-tap execution and renderer integration: NOT IMPLEMENTED.**

The bounded sidecar metadata mapper is now implemented in `engine-c/m55_legacy_adapter.h/.c` and `web/m55-legacy-adapter.js`. It retains the original index, legacy enum values, enabled flag and Float32-sanitized amount, classifies disabled/incompatible/active entries, and resolves source-tap, source/evaluation scope and destination-transform metadata. Its capacity matches the actual `M55_MAX_CABLES = 12` / JS `MAX_CABLES = 12` contract.

The sidecar also implements destination contribution accumulation without reading engine taps or rendering audio. The caller supplies the already-resolved source sample; the helper applies the existing per-route scaling and adds to CV-octave, linear-FM-Hz, PWM-delta, VCF-cutoff-octave, VCA-gain and LFO-rate accumulators. Final destination clamps and engine integration remain outside this helper. The C and JS helpers explicitly match Float32 rounding for the accumulator path.

Current-head host validation run [#51530635441](https://github.com/d5vnphr62h-lang/moog55/actions/runs/51530635441) passed on commit `d122b7c4afefacdaf278d8a5c7aa622b790a529f`. Step 16 reports:
- 443/443 exhaustive C/JS route classification and metadata checks;
- 8/8 source-tap and destination-transform metadata cases;
- 8/8 source-derived numeric reference cases;
- 8/8 C/JS destination accumulator scaling cases; additive multi-route accumulation and stable input order;
- original-index/stable-order preservation and the 12-cable bound.

This remains host-side helper validation, not physical target validation or production renderer acceptance. The sidecar is not wired into the render callback and does not change current audio behavior.

R-05 remains blocked by registry owner approval and later validator/renderer gates. No graph renderer, validator integration, AudioWorklet changes, firmware work or numeric ID freeze is authorized by this increment.


## 11. Current-head CI confirmation (2026-12-24)

The complete host workflow passed again on the exact current PR #139 head `efb5a3a8a96dc940a6fd2ad3075b0a0c9215cb40`, GitHub Actions run [#51530821707](https://github.com/d5vnphr62h-lang/moog55/actions/runs/51530821707). The job completed successfully, including the full repository host suite and the Step 16 legacy sidecar checks:
- 443/443 exhaustive C/JS route classification and metadata checks;
- 8/8 source-tap and destination-transform metadata cases;
- 8/8 source-derived numeric reference cases;
- 8/8 C/JS destination accumulator scaling cases;
- additive multi-route accumulation and stable input order;
- original-index preservation and 12-cable bound parity.

The Pages workflow [#51530821741](https://github.com/d5vnphr62h-lang/moog55/actions/runs/51530821741) completed with a successful build/artifact job and a skipped deploy job. No deployment occurred.

This confirms the bounded sidecar only. Source taps are metadata and are not retrieved/executed by the sidecar; final destination clamps and renderer integration remain out of scope. R-05 remains blocked pending owner approval of the semantic registry and the separately gated validator/source-tap integration work.


## 15. Source-tap mapping cross-check (2026-12-24)

The exact current C renderer in `engine-c/m55_dsp.c:m55_engine_render_f32()` was re-read against `source_tap_for()` in the sidecar. The following mapping is source-backed:

| Sidecar tap | Current renderer read point | Timing / scope |
|---|---|---|
| PER_VOICE_PREVIOUS_OSCILLATOR_SAMPLE | `v->prev_osc_sample[0..2]` | Per voice, previous oscillator sample before the current oscillator update |
| GLOBAL_CURRENT_FRAME_LFO | `lfo` | Global, after current frame LFO calculation |
| PER_VOICE_CURRENT_ENVELOPE | `env` | Per voice, result of `envelope_step()` for this frame |
| GLOBAL_VOICE0_PRE_UPDATE_ENVELOPE | `e->voices[0].env_level` captured as `eg0` | Voice 0, before this frame's envelope step |
| GLOBAL_SHARED_CURRENT_FRAME_NOISE | `noise` | One generated sample per output frame, shared across voices |
| PER_VOICE_PREVIOUS_VCF_SAMPLE | `v->vcf_out_prev` | Per voice, previous filter output before current filter update |
| GLOBAL_VOICE0_PREVIOUS_VCF_SAMPLE | `e->voices[0].vcf_out_prev` | Voice 0 previous filter output, used by global LFO-rate modulation |
| PER_VOICE_TRIGGER_0_OR_1 | `trigger` | Per voice, snapshot of `trig_samples_rem != 0` before decrement |
| GLOBAL_VOICE0_TRIGGER_BEFORE_DECREMENT | `e->voices[0].trig_samples_rem ? 1 : 0` | Voice 0 trigger state before the per-voice decrement |
| GLOBAL_EXTERNAL_INPUT | `e->ext[0]` / `e->ext[1]` | Global external CV state for EXT1/EXT2 |
| GLOBAL_PREVIOUS_FRAME_LFO | `e->lfo_prev_sample` | Previous frame's LFO sample, read before current LFO update |
| GLOBAL_VOICE0_PREVIOUS_OSCILLATOR_SAMPLE | `e->voices[0].prev_osc_sample[0..2]` | Voice 0 previous oscillator sample, used by global LFO-rate modulation |

**Audit result:** the sidecar's symbolic tap and scope metadata matches the current renderer's read locations and frame timing for the reviewed source/destination families. This is a static source cross-check, not an executable source-tap retrieval test. The sidecar still receives a caller-supplied scalar source sample; it does not fetch any of these live values.

The existing fixture `tests/fixtures/legacy_runtime_semantics_v1.json` is consumed by `tests/legacy_runtime_adapter_parity.test.js`. Its status and purpose fields had become stale and have now been corrected to describe the implemented, host-tested sidecar identity and scaling cases. This correction does not change the renderer or runtime behavior.

**Remaining technical gap:** add a separately scoped end-to-end tap resolver/trace test only after explicit authorization to connect the sidecar to renderer state. Until then, no source-tap execution or production integration is claimed.


## 16. Multi-route accumulator coverage and destination-boundary audit (2026-12-24)

The executable multi-route fixture now exercises additive accumulation independently for all six implemented destination transforms: CV octaves, linear FM Hz, PWM delta, VCF cutoff octaves, VCA gain addition, and LFO-rate Hz. Each case uses two legal routes to the same destination, checks C/JS accumulator parity, verifies both routes are applied, and preserves original cable indices/order. The LFO-rate case also verifies the renderer's per-route source clamp to [-1.25, 1.25] before scaling.

This is still a scalar-source accumulator test, not a call into the live renderer. Destination post-accumulation processing remains outside the sidecar:

| Destination | Accumulator output | Renderer-side processing after accumulation |
|---|---|---|
| VCO 1V/OCT | Sum of source × amount | `m55_note_to_freq_1v_oct()` clamps summed CV to [-8, 8] octaves, then frequency to [0.01, 20000] Hz; the oscillator loop subsequently clamps frequency to [0.01, 0.45 × sample_rate] after FM is added |
| VCO LIN FM | Sum of source × amount × FM index × 240 Hz | Added to the pitch-derived frequency, then final frequency clamp [0.01, 0.45 × sample_rate] |
| VCO PWM | Sum of source × amount × 0.45 | Added to base pulse width, then pulse width clamp [0.05, 0.95] |
| VCF cutoff | Sum of source × amount × 4 octaves | Summed modulation clamp [-8, 8] octaves; exponential conversion; cutoff clamp [20, 18000] Hz |
| VCA gain | Sum of source × amount | `m55_902_gain()` adds to base × envelope × velocity, clamps [0, 1.5], then optionally squares for exponential response; LFO amplitude scaling is applied afterwards |
| LFO rate | Sum of per-route clamp(source, [-1.25, 1.25]) × amount × 4 Hz | Added to base LFO rate, then final rate clamp [0.05, 40] Hz |

The adapter intentionally does not implement these destination clamps or nonlinear post-processing. The 8 single-route expected-value cases include mathematical reference calculations, but do not execute the full renderer. Therefore the destination-boundary table is a source-derived contract audit, not a runtime parity claim.

**Result:** multi-route accumulation coverage now spans all six destination transforms. The remaining gap is explicitly bounded: source tap retrieval and post-accumulation renderer behavior have not been integrated or tested through the production render function.
