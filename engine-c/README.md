# engine-c — M55 C engine v2 (steps 1–2)
Purpose: reproduce the sound of `web/m55-worklet.js` in C11 as the basis for FM-1 firmware.

Differences from `dsp-c/` (the unchanged v0.3.1 reference):
- fixes from `review/m55_dsp_fixes.patch`: C++17 header, filter saturation (D1), voice stealing (D2);
- **D5** calibrated filter (`e->calibrated`, enabled by default): nominal cutoff = actual -6 dB/pole corner; self-oscillation at res ~0.96;
- **D6** four-point band-limiting (saw/square) + BLAMP (triangle);
- **JS additions**: `glide_s`, `mix[3]`, `noise_mix`, `lfo_wave/lfo_pitch/lfo_amp`, sources `EXT1/EXT2`, events `M55_EVT_BEND` and `M55_EVT_EXT`.

**ABI change:** `m55_patch_t` is larger and `m55_note_to_freq_1v_oct` takes a `float` note. Patches constructed manually must set `mix[0..2]` (1.0 = previous behaviour); `m55_engine_init` does this for the default patch. `calibrated=false` restores v0.3.1 filter/oscillator behaviour (parity test with JS `cal=false`).

Not yet implemented: libm replacements (`tanhf/expf/powf/tanf/sinf`), transport (ARP/SEQ/960) in C, 44.1 kHz/128-frame integration with the FM-1 SDK, and measurement on the SoC. See `../ROADMAP.md` B4–B7.

Tests: `sh ../tests/run_all.sh` (steps 11–12). Sanitizers: `./run_sanitizers.sh`.

## System 55 module integration (current branch)

- `modules/m55_984.c`: four-input summing primitive used by the render path for VCO1–3 plus 903A noise. Per-source level is applied before summing; the existing `/3` calibration is retained to avoid changing legacy patch gain.
- `modules/m55_902.c`: 902 gain-law primitive used by the render path. It preserves the previous linear/exponential response, velocity multiplication, modulation order, and 1.5 pre-response ceiling.
- The AudioWorklet uses matching scalar helpers in `web/m55-worklet.js`; JS tests and C module tests cover both laws.

This is the first extraction of module primitives, not yet a full 911 contour implementation or a complete patchable module graph. The existing ADSR-derived envelope remains `911*` until the dedicated 911 contour and independent EG-A/EG-B routing are integrated and parity-tested.

## 911 five-stage contour primitive (new)

- `modules/m55_911.c/.h` implements linear delay, attack, decay, sustain and release with caller-owned state. It is a 911-inspired first slice, not yet a historically accurate RC-curve model.
- Gate rising starts a contour; gate falling releases it; a rising trigger retriggers while the gate is held.
- Each 911 instance has independent state. The API is allocation-free and processes one sample per call; callers can keep separate EG-A and EG-B instances per voice.
- The matching scalar implementation is exported by the AudioWorklet for JS tests. This commit adds the module and parity-oriented behaviour tests; it does not yet switch the production render path or alter legacy patch behaviour. EG-A/EG-B routing is the next integration step.
