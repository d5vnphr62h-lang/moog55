#include "ffb_907a.h"
#include <math.h>
#include <stddef.h>

m55_ffb_907a_status_t m55_ffb_907a_init(m55_ffb_907a_t *ffb, double sr) {
    int i;
    if (ffb == NULL) {
        return M55_FFB_907A_ERR_NULL_POINTER;
    }
    if (!isfinite(sr) || sr <= 0.0) {
        return M55_FFB_907A_ERR_INVALID_SAMPLE_RATE;
    }
    ffb->sample_rate_hz = sr;
    for (i = 0; i < M55_FFB_907A_NUM_BANDS; ++i) {
        ffb->gains[i] = 1.0;
    }
    return M55_FFB_907A_OK;
}

m55_ffb_907a_status_t m55_ffb_907a_set_band_gain(m55_ffb_907a_t *ffb, int band, double gain) {
    if (ffb == NULL) {
        return M55_FFB_907A_ERR_NULL_POINTER;
    }
    if (band < 0 || band >= M55_FFB_907A_NUM_BANDS) {
        return M55_FFB_907A_ERR_INVALID_BAND;
    }
    if (!isfinite(gain) || gain < 0.0 || gain > 1.0) {
        return M55_FFB_907A_ERR_INVALID_PARAMETER;
    }
    ffb->gains[band] = gain;
    return M55_FFB_907A_OK;
}
