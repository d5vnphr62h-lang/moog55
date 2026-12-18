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

This is the first extraction of module primitives, not yet a complete patchable module graph. The production C renderer and browser AudioWorklet now have opt-in dual 911-inspired EG-A/EG-B modes with independent per-voice state; schema-1/default patches remain on the legacy ADSR path. Schema-2 patch validation and focused C/JS regression tests pass. The FM-1 envelope UI and user patch-graph editing remain pending.


## 911 five-stage contour primitive (new)

- `modules/m55_911.c/.h` implements linear delay, attack, decay, sustain and release with caller-owned state. It is a 911-inspired first slice, not yet a historically accurate RC-curve model.
- Gate rising starts a contour; gate falling releases it; a rising trigger retriggers while the gate is held.
- Each 911 instance has independent state. The API is allocation-free and processes one sample per call; callers can keep separate EG-A and EG-B instances per voice.
- The matching scalar implementation is exported by the AudioWorklet for JS tests. The C production renderer and browser AudioWorklet call the primitive twice per voice in dual mode: EG-A is the filter contour and EG-B is the amplitude contour. The legacy ADSR remains selected by default, so existing patch behavior is unchanged. Schema 2 validates both contour parameter sets. The 904A filter kernel has now been extracted behind `m55_904a_init()` / `m55_904a_process()` without changing its coefficient equations or state shape. The FM-1 editor and user patch-graph integration remain follow-up work.
