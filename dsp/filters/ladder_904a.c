/**
 * @file ladder_904a.c
 * @brief Implementatie van het viertraps 904A-ladderfilter volgens
 *        dsp/filters/ladder_904a_contract.md.
 */

#include "ladder_904a.h"

#include <math.h>
#include <stddef.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static m55_ladder_904a_status_t validate_parameters(
    double sample_rate_hz,
    double cutoff_hz,
    double resonance_k
) {
    if (!isfinite(sample_rate_hz) || sample_rate_hz <= 0.0) {
        return M55_LADDER_904A_ERR_INVALID_SAMPLE_RATE;
    }

    if (!isfinite(cutoff_hz) ||
        cutoff_hz <= 0.0 ||
        cutoff_hz >= 0.5 * sample_rate_hz) {
        return M55_LADDER_904A_ERR_INVALID_CUTOFF;
    }

    if (!isfinite(resonance_k) || resonance_k < 0.0) {
        return M55_LADDER_904A_ERR_INVALID_RESONANCE;
    }

    return M55_LADDER_904A_OK;
}

m55_ladder_904a_status_t m55_ladder_904a_init(
    m55_ladder_904a_t *flt,
    double sample_rate_hz,
    double cutoff_hz,
    double resonance_k,
    int oversample
) {
    m55_ladder_904a_status_t st;

    if (flt == NULL) {
        return M55_LADDER_904A_ERR_NULL_POINTER;
    }

    if (oversample < 1) {
        return M55_LADDER_904A_ERR_INVALID_OVERSAMPLE;
    }

    st = validate_parameters(sample_rate_hz, cutoff_hz, resonance_k);
    if (st != M55_LADDER_904A_OK) {
        return st;
    }

    flt->sample_rate_hz = sample_rate_hz;
    flt->cutoff_hz = cutoff_hz;
    flt->resonance_k = resonance_k;
    flt->oversample = oversample;

    flt->state[0] = 0.0;
    flt->state[1] = 0.0;
    flt->state[2] = 0.0;
    flt->state[3] = 0.0;

    return M55_LADDER_904A_OK;
}

m55_ladder_904a_status_t m55_ladder_904a_set_parameters(
    m55_ladder_904a_t *flt,
    double cutoff_hz,
    double resonance_k
) {
    m55_ladder_904a_status_t st;

    if (flt == NULL) {
        return M55_LADDER_904A_ERR_NULL_POINTER;
    }

    st = validate_parameters(flt->sample_rate_hz, cutoff_hz, resonance_k);
    if (st != M55_LADDER_904A_OK) {
        return st;
    }

    flt->cutoff_hz = cutoff_hz;
    flt->resonance_k = resonance_k;

    return M55_LADDER_904A_OK;
}

m55_ladder_904a_status_t m55_ladder_904a_reset(m55_ladder_904a_t *flt) {
    if (flt == NULL) {
        return M55_LADDER_904A_ERR_NULL_POINTER;
    }

    flt->state[0] = 0.0;
    flt->state[1] = 0.0;
    flt->state[2] = 0.0;
    flt->state[3] = 0.0;

    return M55_LADDER_904A_OK;
}

m55_ladder_904a_status_t m55_ladder_904a_process_sample(
    m55_ladder_904a_t *flt,
    double x,
    double *out_y
) {
    int i;
    double dt;
    double omega_c;
    double k;
    double y0, y1, y2, y3;

    if (flt == NULL || out_y == NULL) {
        return M55_LADDER_904A_ERR_NULL_POINTER;
    }

    if (!isfinite(x)) {
        return M55_LADDER_904A_ERR_INVALID_INPUT;
    }

    dt = 1.0 / (flt->sample_rate_hz * (double)flt->oversample);
    omega_c = 2.0 * M_PI * flt->cutoff_hz;
    k = flt->resonance_k;

    y0 = flt->state[0];
    y1 = flt->state[1];
    y2 = flt->state[2];
    y3 = flt->state[3];

    for (i = 0; i < flt->oversample; ++i) {
        double t_in = tanh(x - k * y3);
        double t0 = tanh(y0);
        double t1 = tanh(y1);
        double t2 = tanh(y2);
        double t3 = tanh(y3);

        y0 += omega_c * (t_in - t0) * dt;
        y1 += omega_c * (t0 - t1) * dt;
        y2 += omega_c * (t1 - t2) * dt;
        y3 += omega_c * (t2 - t3) * dt;
    }

    flt->state[0] = y0;
    flt->state[1] = y1;
    flt->state[2] = y2;
    flt->state[3] = y3;

    *out_y = y3;

    return M55_LADDER_904A_OK;
}
