# Firmware Port Audit — Web/C PWM Patch-Cable Parity

Date: 2026-12-22  
Scope: host C engine versus Web AudioWorklet cable destinations. This is a source-level software audit, not a historical or physical-hardware verification.

## Finding

The web engine exposed three pulse-width modulation destinations:
- `VCO1.PW`
- `VCO2.PW`
- `VCO3.PW`

The web DSP accepted CV cables to those destinations and accumulated the modulation as `source * amount * 0.45`, then added it to the oscillator's base pulse width and clamped the result to `0.05..0.95`.

The C engine's `m55_dst_t` enum originally stopped after `M55_DST_LFO_RATE`. Its CV compatibility function and render destination switch did not include PWM destinations. Consequently, a patch cable that the webplayer could accept and render could not be represented or executed by the standalone C engine. This was a concrete web-to-firmware parity gap.

## Changes in this branch

- Appended `M55_DST_VCO1_PWM`, `M55_DST_VCO2_PWM`, and `M55_DST_VCO3_PWM` to the C destination enum, preserving the existing numeric IDs before the appended values.
- Allowed compatible CV sources to reach those three PWM destinations.
- Added per-voice PWM modulation accumulators in the C render loop.
- Applied the same 0.45 modulation scale and 0.05..0.95 pulse-width clamp used by the JavaScript engine.
- Added regression assertions for compatibility and an audio-output test proving an LFO-to-PWM cable changes the rendered signal.
- Added C/JavaScript parity scenario 7 for LFO-to-VCO1 pulse-width modulation and included it in the parity runner.

## Acceptance and limits

The branch is not accepted until the strict C11 regression build and all C/JavaScript parity scenarios pass in GitHub Actions. This source-level parity does not prove the FM-1 target toolchain, CPU budget, audio behavior on the physical FM-1, or any stock firmware mapping. No firmware flash, stock firmware modification, or production integration is included.

## CI result

The exact branch checkout passed GitHub Actions host validation in run [#50948326545](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50948326545):
- strict C11 engine regression build passed;
- C sanitizers passed;
- C++17 public-header check passed;
- C/JavaScript parity scenarios 3–7 passed;
- the new LFO-to-VCO1 PWM scenario 7 reported max absolute difference `4.68e-3` and RMS difference `2.38e-4`, within the parity suite's `5e-3` absolute threshold.

This is host-side C/JS validation only. It does not establish a successful FM-1 target build or physical hardware operation.
