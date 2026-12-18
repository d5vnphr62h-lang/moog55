# 911 EG-A / EG-B integration plan

**Status:** candidate implementation added on `work/audit-runner-validation-2026-12-18`; not merged to `main`, not release-ready.  
**Baseline:** `main` remains the schema-1 baseline. Candidate work is isolated in Draft PR #56.

## 1. What exists now

- `engine-c/modules/m55_911.c/.h` remains the shared Delay/Attack/Decay/Sustain/Release primitive.
- The candidate `engine-c/m55_dsp.c` render path now holds two independent states per voice and calls `m55_911_process()` for EG-A and EG-B when `M55_ENV_MODEL_DUAL_911` is selected.
- The candidate AudioWorklet path mirrors that split with independent JS states, EG2 source routing and separate EG-A/EG-B meter channels.
- Candidate `web/model.js` accepts schema 2 only when `envModel: "911"` is explicit and both `egA` and `egB` parameter blocks are present.
- Candidate UI graph and edit pages expose EG-A and EG-B; EG-A can feed VCF CV and EG-B drives VCA amplitude.
- Schema 1 remains the default legacy ADSR path. The 13 files in `patches/*.json` are unchanged; `tests/fixtures/dual911.schema2.json` is test-only and is not part of the product patch set.
- This is an engine-c / webplayer candidate implementation only. It is not integrated into a firmware image and has no physical FM-1 validation.

## 2. Historical behavior and terminology

The 1965 R. A. Moog Model 911 specification describes one held trigger switch:
- closing the switch starts the rise (T1);
- at the peak, the contour falls toward the sustain voltage (T2 / Esus);
- the output remains at Esus while the switch remains closed;
- opening the switch starts the final decay (T3).

Reference: [R. A. Moog, Model 911 Envelope Control Voltage Generator specifications (10/65)](https://modularsynthesis.com/moog/911/911%20Envelope%20Generator%20specifications.pdf).

The historical specification names T1, T2, T3 and Esus; it does **not** list a separate delay control. Therefore:
- retain the current delay stage only as an optional digital extension, defaulting to zero;
- describe the current implementation as 911-inspired, not a historically exact 911;
- treat the optional trigger-edge retrigger while gate is held as a digital extension to the single held-switch behavior.

The original specification does not provide a complete numeric transfer curve. Later 911 documentation describes T1 as approximately linear and T2/T3 as logarithmic/exponential. Any curve implementation must be labeled as a best-evidence approximation, not measured original-circuit behavior.

## 3. Compatibility strategy

Do not change the behavior of the existing 13 patches.

Recommended patch contract:
- keep schema-1 patches valid and unchanged;
- introduce schema 2 for patches that explicitly select the dual-911 model;
- schema-2 envelope block contains independent `egA` and `egB` settings: `delay` (optional extension, default 0), `attack`, `decay`, `sustain`, `release`;
- schema-2 must explicitly declare `envModel: "911"`;
- schema-1 is interpreted as the existing legacy ADSR model; never silently reinterpret its attack/decay/release values as a 911 contour;
- loading schema 1 must not rewrite the saved patch. Only an explicit save/export may produce schema 2.

This keeps the 13 existing patches behaviorally stable while allowing new 911-based patches.

## 4. Voice and routing design

For each active voice:
- add two independent caller-owned 911 states, `eg_a` and `eg_b`;
- drive both with the voice's held gate; pass the existing short trigger pulse as the optional retrigger edge;
- EG-A output is the filter contour and is exposed as `EG-A.OUT` / `M55_SRC_EG1_OUT`;
- EG-B output controls the VCA amplitude and is exposed as `EG-B.OUT` / a new `M55_SRC_EG2_OUT`;
- route EG-A to `VCF_CUTOFF` and EG-B to `VCA_GAIN` by default in a new 911 patch;
- preserve arbitrary legal patch cables and do not hardwire the two routes when a patch explicitly removes or changes them;
- keep the legacy ADSR path intact and selected for schema-1 patches.

A voice steal or same-voice retrigger must start a new contour without a discontinuous reset to zero unless the patch explicitly requests a hard reset. Note-off during the optional delay should leave a zero-level envelope idle rather than spending time in a silent release.

## 5. C / JavaScript parity requirements

- Use the same state transitions, parameter clamps, segment-boundary rules and retrigger semantics in C and JS.
- Add a long-duration comparison (at least 10 seconds at 48 kHz) to catch accumulated timing drift and one-sample boundary differences.
- Test attack from zero and from a partial level, gate-off in delay/attack/decay/sustain, retrigger while held, repeated note-on, voice steal and two independent contours with different settings.
- Verify all 13 schema-1 patches retain the existing ADSR behavior and the existing 13 patch names/order remain unchanged.
- Add at least one schema-2 test patch with distinct EG-A and EG-B timings.
- Test C sanitizers, C++17 header compatibility, AudioWorklet unit tests and the complete host runner.

## 6. Realtime and FM-1 constraints

- No heap allocation, locks, I/O or unbounded loops in the audio callback.
- Do not calculate expensive curve coefficients per sample. Precompute coefficients when a patch is accepted, or use a bounded lookup/interpolation strategy with identical C/JS behavior.
- Keep the 240×240 FM-1 display, landscape layout, existing encoders/buttons and 27-key F3–G5 keyboard.
- The visual patchbay must show the same EG-A/EG-B connections that the DSP actually executes.
- Do not add a firmware target build or flash step to this work. Hardware validation remains a separately authorized stage.

## 7. Implementation order

1. Add schema-2 parsing/validation and a schema-1 compatibility test without changing render behavior.
2. Add EG-A/EG-B state to C and JS voice structures behind the explicit schema-2 `envModel: "911"` switch.
3. Route EG-A to filter modulation and EG-B to VCA gain; add EG-B cable source and UI endpoints.
4. Add C/JS parity and legacy-patch regression tests; run the full GitHub Actions host validation.
5. Add a dedicated dual-911 patch and verify the patchbay diagram matches the signal path.
6. Only after host validation, perform a separate listening review. Do not claim physical FM-1 behavior until a real device test.
