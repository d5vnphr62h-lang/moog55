# engine-c — M55 C-engine v2 (stap 1–2)
Doel: dezelfde klank als `web/m55-worklet.js`, in C11, als basis voor de FM-1-firmware.

Verschil met `dsp-c/` (de ongewijzigde referentie v0.3.1):
- fixes uit `review/m55_dsp_fixes.patch`: C++17-header, filterverzadiging (D1), voice-steal (D2);
- **D5** gekalibreerd filter (`e->calibrated`, standaard aan): nominale cutoff = echte -6 dB/pool-hoek, zelfoscillatie bij res ~0,96;
- **D6** 4-punts band-limiting (zaag/blok) + BLAMP (driehoek);
- **extra's uit JS**: `glide_s`, `mix[3]`, `noise_mix`, `lfo_wave/lfo_pitch/lfo_amp`, bronnen `EXT1/EXT2`, events `M55_EVT_BEND` en `M55_EVT_EXT`.

**ABI-wijziging:** `m55_patch_t` is groter en `m55_note_to_freq_1v_oct` neemt een `float` noot. Patches die je zelf opbouwt moeten `mix[0..2]` zetten (1.0 = oud gedrag); `m55_engine_init` doet dat voor de standaardpatch. `calibrated=false` geeft het v0.3.1-filter/oscillatorgedrag terug (parity-test met JS `cal=false`).

Nog niet: libm-vervangers (tanhf/expf/powf/tanf/sinf), transport (ARP/SEQ/960) in C, 44,1 kHz/128-blok-integratie met de FM-1 SDK, meting op de SoC. Zie `../ROADMAP.md` B4–B7.

Tests: `sh ../tests/run_all.sh` (stap 11–12). Sanitizers: `./run_sanitizers.sh`.

## System 55 module integration (current branch)

- `modules/m55_984.c`: four-input summing primitive used by the render path for VCO1–3 plus 903A noise. Per-source level is applied before summing; the existing `/3` calibration is retained to avoid changing legacy patch gain.
- `modules/m55_902.c`: 902 gain-law primitive used by the render path. It preserves the previous linear/exponential response, velocity multiplication, modulation order, and 1.5 pre-response ceiling.
- The AudioWorklet uses matching scalar helpers in `web/m55-worklet.js`; JS tests and C module tests cover both laws.

This is the first extraction of module primitives, not yet a full 911 contour implementation or a complete patchable module graph. The existing ADSR-derived envelope remains `911*` until the dedicated 911 contour and independent EG-A/EG-B routing are integrated and parity-tested.


## 911 five-stage contour primitive (new)

- `modules/m55_911.c/.h` implements linear delay, attack, decay, sustain and release with caller-owned state. It is a 911-inspired first slice, not yet a historically accurate RC-curve model.
- Gate rising starts a contour; gate falling releases it; a rising trigger retriggers while the gate is held.
- Each 911 instance has independent state. The API is allocation-free and processes one sample per call; callers can keep separate EG-A and EG-B instances per voice.
- The matching scalar implementation is exported by the AudioWorklet for JS tests. This commit adds the module and parity-oriented behavior tests; it does not yet switch the production render path or alter legacy patch behavior. EG-A/EG-B routing is the next integration step.


## 904A ladder filter module (extracted)

- `modules/m55_904a.c/.h` now owns the existing four-pole, two-times-oversampled ladder filter state and sample step.
- The engine keeps one independent 904A state per voice and calls the module from the production render path.
- The calibrated and legacy coefficient paths are preserved verbatim: calibrated mode retains the D5 -6 dB/pole mapping and high-resonance behavior; legacy mode retains the prior `tanf` coefficient and resonance scaling.
- This is an extraction of the existing filter algorithm, not a claim of component-level circuit accuracy or a complete patchable module graph.
- `modules/test_m55_904a.c` exercises finite/bounded output, reset, resonance stress and supported sample rates.


## 921A/921B oscillator core extraction

- `modules/m55_921.c/.h` owns the existing three VCO waveform core used by the renderer.
- The module preserves the engine's existing sine, triangle, saw and pulse algorithms, including PolyBLEP, four-sample BLEP/BLAMP high-quality correction and pulse-width handling.
- Phase accumulation remains voice-owned in the engine; the 921 module is a deterministic sample kernel with no hidden/global state.
- The engine routes all three oscillator voices through this module. This is a code extraction and architectural boundary, not a claim of full discrete-component 921A/921B circuit emulation.
- The standalone tests cover waveform range, finite handling, phase wrapping, pulse-width response, and both legacy/high-quality correction modes.


## CV pulse-width modulation (921 VCO inputs)

The native engine accepts CV patch cables to `M55_DST_VCO1_PWM`, `M55_DST_VCO2_PWM` and `M55_DST_VCO3_PWM`. The normalized cable signal is scaled by 0.45 and summed with the oscillator's base pulse width, then clamped to 5–95% before the 921 waveform kernel. This is a per-voice modulation path and uses the same cable source semantics as the existing 1V/oct and linear-FM inputs. The numeric IDs of the existing destinations are preserved; PWM destinations are appended to the enum. The JS AudioWorklet implements the same scaling and clamp, and the firmware receives the canonical C implementation through `firmware/sync_engine.py`.


## 921B hard sync (VCO master → slave)

- The engine supports trigger cables from VCO1 to VCO2, and from VCO1 or VCO2 to VCO3. The direction is intentionally ordered to avoid cyclic oscillator dependencies.
- A sync event is generated from the master's phase wrap, not from a waveform zero-crossing. The slave phase is reset immediately before its sample is generated.
- The C renderer and JS AudioWorklet use the same per-sample ordering. A 12,000-sample C/JS trace regression is part of `tests/run_all.sh`; the hard-sync scenario passed with a maximum absolute difference of 3.37e-3 against the suite's 5e-3 tolerance. Destination IDs are appended after existing IDs; prior patch destination IDs remain unchanged.
- This is a deterministic hard-sync behavior model, not a claim of component-level 921A/921B circuit emulation. Target timing and physical FM-1 listening remain outstanding.


## PatchGraph v1.1 validator/planner (not a DSP renderer)

- `m55_graph.c/.h` implements the owner-approved v1.1 graph validation and deterministic topology planner.
- The planner is control-thread only, uses caller-owned workspace and performs no heap allocation.
- C11 tests generate their fixture header from `tests/fixtures/patchgraph_v1_1.json`; JavaScript tests consume that same JSON file.
- The planner preserves source cable indices, ignores disabled cables for topology while retaining their storage slots, retains zero-amount edges, enforces fan-in/scope/capacity and uses numeric uint16 module ordering.
- Host CI on exact SHA `c7a5e2f47afe2b407e2a1f96902d7fed640e5340` passed 21 C11 graph cases and 27 JavaScript graph-contract tests.
- This planner is not connected to `m55_engine_render_f32()` or the AudioWorklet renderer. The production audio route remains fixed until the typed endpoint registry (R-05) and compiled-plan ownership are reviewed and the actual C/JS render graph is implemented.
