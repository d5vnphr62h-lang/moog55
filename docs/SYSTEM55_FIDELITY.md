# M55 Pocket v0.7 — How Close Is the Engine to a Real Moog System 55?

Date: 2026-12-16. All figures come from `node tests/fidelity.js` (🟢 = measured by us; raw data in `docs/fidelity_measurements.json`). **Nothing has been auditioned or compared side-by-side with a real Moog.** "Equal" here means equal to the behavior expected by the module specification author, not to the sound of the original. Module facts about the original come from the earlier audit (🔵, not independently verified by me).

## 1. Measurements

| Component | Measured (🟢) | Expected from the real module | Assessment |
|---|---|---|---|
| VCO 1 V/oct | 110 / 220 / 440 / 880 / 1760 Hz, deviation 0 cents | 1 V/oct exponential | ✅ ideal; real VCOs drift, which is not modeled |
| VCO waveforms | saw: harmonics 1/n (0.497 / 0.328 / 0.243); triangle 3rd = 0.109 (=1/9); square odd harmonics 1/n | same | ✅ shape is correct |
| VCO aliasing (non-harmonic energy versus total, prime frequencies) | v0.6 (2-point polyBLEP, naïve triangle) at 1999 Hz: saw −45, square −47, triangle −49 dB; **v0.7 (D6)**: saw −57, square −56, triangle −86 dB; at 4999 Hz: −48 / −45 / −68 dB | analog: no aliasing | 🟡 improved, not zero; sine 0 |
| Filter (before) | nominal 1000 Hz → −12 dB corner actually at ≈ 500 Hz (exactly one octave too low); resonance peak at ≈ 400 Hz; no self-oscillation | 904A: −24 dB/oct, corner at set frequency, self-oscillation at maximum emphasis | ❌ incorrect in C reference (forward Euler with `tan` coefficient → corner about one octave too low) |
| Filter (now, D5 in JS) | −3.9 dB at fc/2, **−12.2 dB at fc** (4 poles: −12.0), slope 2000→4000 Hz −21 dB, 4000→8000 −24 dB; res 0.96 self-oscillates at 1000 Hz (rms 0.035) after a noise burst, res 0 does not | same | ✅ |
| Resonance, passband | passband drops with res (−10 … −14 dB at res 0.5–0.96) | real ladder also drops; 904A does not compensate | ✅ ladder behavior |
| 1 V/oct filter control | cutoff modulation = `2^(amount×VCF_MOD_OCTAVES)` | 904A: 1 V/oct on CV input | ⚠️ exponential, but scale per volt is a chosen constant, not a real voltage |
| Envelope attack | settings 0.01/0.1/0.5/2 s → 90% after 0.009/0.09/0.45/1.8 s | 911: exponential/contour | ⚠️ linear attack, ADSR instead of 911 contour (`911*`) |
| Envelope release | −60 dB after 0.050 / 0.499 / 1.998 s for 0.05/0.5/2 | same | ✅ times match the settings |
| LFO | 0.05–40 Hz, sine/triangle/saw/square | 921 as LFO | ✅ functional, `921LF` |
| Voices | 8, software pool | 55: one module per voice | ⚠️ not modular-analog behavior per voice |
| Sequencer | 960 mode: 3×8 stages, 2/4/8 V, NORMAL/SKIP/STOP, chain up to 24, row 3 timing (tests green) | 960/962 | 🟡 core covered, no external clock, no 961 |

## 2. What Is Still Missing for a Credible System 55

1. **Further band-limit saw/square** (currently 4-point BLEP; −56 dB at 2 kHz) and add a drift model.
2. **921 oscillator bank:** sync, linear and exponential FM, PWM input, 7 oscillators, drift model.
3. **911 envelope** with the real contour (initial/attack/decay/sustain/final decay); multiple 911s and 902s.
4. **904B/904C, 914, 911A**; actual voltage scaling for the mixer's 1 V/oct filter CV.
5. **Expand 960:** external clock, manual shift, 961.
6. **Bring C version (firmware side) up to JS level:** D1–D5, glide, mix, noiseMix, EXT, LFO shape. These are currently JS-only deviations (see `HANDOVER.md`).

## 3. What Changed in This Pass

- **D5 (JS):** calibrated filter + self-oscillation (`this.cal`, `kMax=4.5`). C reference remains unchanged; parity test runs with `cal=false` and remains within 2.2e-4. See note on recalibrated patch cutoffs below.
- **D6 (JS):** 4-point band-limiting (cubic B-spline) for saw/square and BLAMP for triangle, also after `cal`. Measurement: `tests/fidelity.js`, report above.
- **Patch cutoffs recalibrated** with `tools/recalibrate_v07.js` (originals in `review/patches_v0.6/`): HISTORICAL patches with "frequency/Q maximum" (Lucky Man, Tomita Choir) remain unchanged, now genuinely open or self-oscillating as the source says; all others received the actual filter corner from v0.6 (so cutoff ≈ half) and the same feedback, preserving their tone. Not auditioned.
- Filter curve on the display is now the linear 4-pole model, no longer "indicative".
- **iOS start screen:** `click` + keyboard instead of `pointerdown`; AudioContext, `resume()` and silent unlock audio happen synchronously in the gesture; visible status "Tap received"; on error, user can tap again. In response to another AI's test report (see `feedback/inbox/`). 🔵 Not tested on a real iPhone.
