/**
 * @file inv_oct.c
 * @brief Implementation of m55_inv_oct() per dsp/pitch/inv_oct_contract.md.
 *
 * This translation unit is isolated from the M55 production engine and all
 * module adapters. It performs no clipping or physical-range enforcement.
 */
#include "inv_oct.h"

#include <math.h>
#include <stddef.h>

m55_inv_oct_status_t m55_inv_oct(
    double f_hz,
    const m55_inv_oct_params_t *params,
    double *out_v
) {
    double result;
    double octave_delta;

    /* 0. Validate pointers before dereferencing either pointer. */
    if (params == NULL || out_v == NULL) {
        return M55_INV_OCT_ERR_NULL_POINTER;
    }

    /* 1. Validate reference parameters. */
    if (!isfinite(params->f_ref_hz) || params->f_ref_hz <= 0.0 ||
        !isfinite(params->v_ref_v)) {
        return M55_INV_OCT_ERR_INVALID_REFERENCE;
    }

    /* 2. Validate the positive, finite volts-per-octave scale. */
    if (!isfinite(params->volts_per_octave) ||
        params->volts_per_octave <= 0.0) {
        return M55_INV_OCT_ERR_INVALID_SCALE;
    }

    /* 3. Validate the input frequency. */
    if (!isfinite(f_hz)) {
        return M55_INV_OCT_ERR_INVALID_NUMERIC;
    }
    if (f_hz <= 0.0) {
        return M55_INV_OCT_ERR_DOMAIN;
    }

    /*
     * Preserve the reference point exactly. For other values, subtract
     * logarithms instead of dividing frequencies: f_hz / f_ref_hz can
     * overflow or underflow even when both operands are finite and positive.
     */
    if (f_hz == params->f_ref_hz) {
        result = params->v_ref_v;
    } else {
        octave_delta = log2(f_hz) - log2(params->f_ref_hz);
        result = params->v_ref_v +
                 params->volts_per_octave * octave_delta;
    }

    /* 4. Reject an unrepresentable result; never clip it. */
    if (!isfinite(result)) {
        return M55_INV_OCT_ERR_INVALID_NUMERIC;
    }

    /* Commit output only after every validation and calculation succeeds. */
    *out_v = result;
    return M55_INV_OCT_OK;
}
