# M55 / FMone — `inv_oct` Mathematical Contract

Date: 22 December 2026  
Status: Draft mathematical/software contract; not a historical calibration record  
Fixture: `dsp/pitch/inv_oct_vectors.json`

## 1. Purpose and scope

`inv_oct` converts a positive finite frequency in hertz into the corresponding control voltage under an explicitly supplied volts-per-octave scale and reference pair.

It is a pure mathematical operation. It does not model a particular module's physical limits, input impedance, calibration trim, voltage rail, or 921A-to-921B transfer function.

## 2. Equations

Forward voltage-to-frequency conversion:

\[
f(V)=f_{\mathrm{ref}}\cdot 2^{\frac{V-V_{\mathrm{ref}}}{S}}
\]

Inverse frequency-to-voltage conversion:

\[
\operatorname{inv\_oct}(f)=V_{\mathrm{ref}}+
S\cdot\log_2\left(\frac{f}{f_{\mathrm{ref}}}\right)
\]

Where:

- \(f\): frequency in Hz.
- \(V\): control voltage in V.
- \(f_{\mathrm{ref}}\): reference frequency in Hz; finite and strictly positive.
- \(V_{\mathrm{ref}}\): reference voltage in V; finite.
- \(S\): volts per octave; finite and strictly positive.

The mathematical contract uses IEEE-754 double-precision inputs and output. Implementations using another precision must define and test a corresponding tolerance; they must not silently weaken this contract.

## 3. Separation of responsibilities

### Pure mathematical function

- No hidden clipping, saturation, quantization, or physical-range enforcement.
- No implicit default reference values inside the mathematical function.
- No module-specific calibration assumptions.
- No conversion to a hardware DAC code.

### Module adapter

A module adapter owns any physical constraints, including optional `frequency_min_hz` and `frequency_max_hz` limits. It must apply an explicit policy: reject out-of-range values with a diagnostic, or clamp them under a separately documented adapter policy. The mathematical function itself must return the mathematical result or a defined error.

### Historical provenance

The default pair \(f_{\mathrm{ref}}=440\,\mathrm{Hz}\), \(V_{\mathrm{ref}}=0\,\mathrm{V}\), with \(S=1.0\,\mathrm{V/oct}\), is a software-test reference only. It is not asserted to be a Moog System 55 factory calibration.

A passing `inv_oct` test proves only the mathematical conversion. It does not verify the external CV calibration of a 921A, the internal 921A-to-921B scale, or any historical hardware convention.

## 4. Error contract

Validate parameters before evaluating the logarithm.

| Condition | Required result |
|---|---|
| \(f\leq 0\) | `domain_error` |
| \(f\) is NaN or either infinity | `invalid_numeric` |
| \(S\leq 0\), NaN or either infinity | `invalid_scale` |
| \(f_{\mathrm{ref}}\leq 0\) | `invalid_reference` |
| \(f_{\mathrm{ref}}\) is NaN or either infinity | `invalid_reference` |
| \(V_{\mathrm{ref}}\) is NaN or either infinity | `invalid_reference` |

Do not rely on incidental `log2`, division, or floating-point exception behavior to define these error categories.

If all inputs are valid but the computed result is not finite or is outside the representable output range, return `invalid_numeric`. Do not clamp it.

## 5. Exact mathematical properties

For valid finite parameters:

- \(f=f_{\mathrm{ref}}\) gives exactly \(V=V_{\mathrm{ref}}\).
- \(f=2f_{\mathrm{ref}}\) gives exactly \(V=V_{\mathrm{ref}}+S\).
- \(f=0.5f_{\mathrm{ref}}\) gives exactly \(V=V_{\mathrm{ref}}-S\).

The reference and octave properties should be tested as exact equality where the implementation preserves the specified arithmetic. Other vectors use the fixture tolerance.

## 6. Numerical implementation note

A direct evaluation of \(\log_2(f/f_{\mathrm{ref}})\) can overflow or underflow in the intermediate division even when both operands are individually finite and positive. A numerically safer equivalent is:

\[
V=V_{\mathrm{ref}}+S\cdot(\log_2(f)-\log_2(f_{\mathrm{ref}}))
\]

The implementation may use this equivalent form. It must still enforce the input and output error contract above. Avoid reassociation that breaks the exact reference-point property.

## 7. Test fixture

The companion JSON fixture defines:
- Default software-test parameters and tolerance.
- Valid reference, octave, and fractional-octave vectors.
- Invalid frequency vectors.
- Invalid scale and reference parameter vectors.

Non-finite values in the JSON fixture are represented as strings (`"NaN"`, `"Infinity"`, `"-Infinity"`) because JSON has no standard numeric representation for IEEE-754 non-finite values. The test harness must decode these sentinels explicitly.

## 8. Release boundary

This document defines a mathematical contract only. It does not authorize implementation in the production C engine, does not change module contracts, and does not lift any existing engine release block. Historical module integration requires its own verified conversion contract and review.
