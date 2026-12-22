#include "highpass_904b.h"
#include <math.h>
#include <stddef.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static m55_hp_904b_status_t validate_params(double fs, double fc, int oversample) {
    if (!isfinite(fs) || fs <= 0.0) return M55_HP_904B_ERR_INVALID_SAMPLE_RATE;
    if (!isfinite(fc) || fc <= 0.0 || fc >= 0.5 * fs) return M55_HP_904B_ERR_INVALID_CUTOFF;
    if (oversample < 1) return M55_HP_904B_ERR_INVALID_OVERSAMPLE;
    return M55_HP_904B_OK;
}

m55_hp_904b_status_t m55_hp_904b_init(m55_hp_904b_t *flt, double fs, double fc, int oversample) {
    m55_hp_904b_status_t st;
    if (flt == NULL) return M55_HP_904B_ERR_NULL_POINTER;
    st = validate_params(fs, fc, oversample);
    if (st != M55_HP_904B_OK) return st;
    flt->sample_rate_hz = fs; flt->cutoff_hz = fc; flt->oversample = oversample;
    flt->state[0] = flt->state[1] = flt->state[2] = flt->state[3] = 0.0;
    return M55_HP_904B_OK;
}

m55_hp_904b_status_t m55_hp_904b_set_cutoff(m55_hp_904b_t *flt, double fc) {
    m55_hp_904b_status_t st;
    if (flt == NULL) return M55_HP_904B_ERR_NULL_POINTER;
    st = validate_params(flt->sample_rate_hz, fc, flt->oversample);
    if (st != M55_HP_904B_OK) return st;
    flt->cutoff_hz = fc;
    return M55_HP_904B_OK;
}

m55_hp_904b_status_t m55_hp_904b_reset(m55_hp_904b_t *flt) {
    if (flt == NULL) return M55_HP_904B_ERR_NULL_POINTER;
    flt->state[0] = flt->state[1] = flt->state[2] = flt->state[3] = 0.0;
    return M55_HP_904B_OK;
}

m55_hp_904b_status_t m55_hp_904b_process_sample(m55_hp_904b_t *flt, double x, double *out_y) {
    m55_hp_904b_status_t st;
    double rate_product, dt, omega_c, alpha;
    double s0, s1, s2, s3, y = 0.0;
    int i;
    if (flt == NULL || out_y == NULL) return M55_HP_904B_ERR_NULL_POINTER;
    st = validate_params(flt->sample_rate_hz, flt->cutoff_hz, flt->oversample);
    if (st != M55_HP_904B_OK) return st;
    if (!isfinite(x)) return M55_HP_904B_ERR_INVALID_INPUT;
    rate_product = flt->sample_rate_hz * (double)flt->oversample;
    if (!isfinite(rate_product) || rate_product <= 0.0) return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
    dt = 1.0 / rate_product;
    omega_c = 2.0 * M_PI * flt->cutoff_hz;
    alpha = omega_c * dt;
    if (!isfinite(dt) || dt <= 0.0 || !isfinite(omega_c) || omega_c <= 0.0 ||
        !isfinite(alpha) || alpha <= 0.0) return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
    s0 = flt->state[0]; s1 = flt->state[1]; s2 = flt->state[2]; s3 = flt->state[3];
    if (!isfinite(s0) || !isfinite(s1) || !isfinite(s2) || !isfinite(s3))
        return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
    for (i = 0; i < flt->oversample; ++i) {
        double y0 = x - s0, sig, y1, y2, y3;
        if (!isfinite(y0)) return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
        s0 += alpha * y0; sig = tanh(y0);
        y1 = sig - s1;
        if (!isfinite(y1)) return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
        s1 += alpha * y1; sig = tanh(y1);
        y2 = sig - s2;
        if (!isfinite(y2)) return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
        s2 += alpha * y2; sig = tanh(y2);
        y3 = sig - s3;
        if (!isfinite(y3)) return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
        s3 += alpha * y3; y = tanh(y3);
        if (!isfinite(s0) || !isfinite(s1) || !isfinite(s2) || !isfinite(s3) || !isfinite(y))
            return M55_HP_904B_ERR_NUMERIC_OVERFLOW;
    }
    flt->state[0] = s0; flt->state[1] = s1; flt->state[2] = s2; flt->state[3] = s3;
    *out_y = y;
    return M55_HP_904B_OK;
}
