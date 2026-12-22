/**
 * @file vca_902.c
 * @brief Implementatie van de 902 VCA volgens dsp/vca/vca_902_contract.md.
 */
#include "vca_902.h"
#include <math.h>
#include <stddef.h>

static int is_valid_mode(m55_vca_902_mode_t mode) {
    return mode == M55_VCA_902_MODE_LINEAR ||
           mode == M55_VCA_902_MODE_EXPONENTIAL;
}

m55_vca_902_status_t m55_vca_902_init(
    m55_vca_902_t *vca,
    m55_vca_902_mode_t mode,
    double cv_max,
    double exp_dynamic_range_db,
    double initial_gain_offset
) {
    if (vca == NULL) return M55_VCA_902_ERR_NULL_POINTER;
    if (!is_valid_mode(mode)) return M55_VCA_902_ERR_INVALID_MODE;
    if (!isfinite(cv_max) || cv_max <= 0.0 ||
        !isfinite(exp_dynamic_range_db) || exp_dynamic_range_db <= 0.0 ||
        !isfinite(initial_gain_offset)) {
        return M55_VCA_902_ERR_INVALID_PARAMETER;
    }
    vca->mode = mode;
    vca->cv_max = cv_max;
    vca->exp_dynamic_range_db = exp_dynamic_range_db;
    vca->initial_gain_offset = initial_gain_offset;
    return M55_VCA_902_OK;
}

m55_vca_902_status_t m55_vca_902_set_mode(
    m55_vca_902_t *vca,
    m55_vca_902_mode_t mode
) {
    if (vca == NULL) return M55_VCA_902_ERR_NULL_POINTER;
    if (!is_valid_mode(mode)) return M55_VCA_902_ERR_INVALID_MODE;
    vca->mode = mode;
    return M55_VCA_902_OK;
}

m55_vca_902_status_t m55_vca_902_process_sample(
    const m55_vca_902_t *vca,
    double signal_in_1,
    double signal_in_2,
    double control_cv,
    m55_vca_902_output_t *out
) {
    double eff, norm, gain, y1;
    if (vca == NULL || out == NULL) return M55_VCA_902_ERR_NULL_POINTER;
    if (!isfinite(signal_in_1) || !isfinite(signal_in_2) || !isfinite(control_cv)) {
        return M55_VCA_902_ERR_INVALID_INPUT;
    }
    /* Callers must pass a struct successfully initialized by m55_vca_902_init. */
    if (!is_valid_mode(vca->mode) ||
        !isfinite(vca->cv_max) || vca->cv_max <= 0.0 ||
        !isfinite(vca->exp_dynamic_range_db) || vca->exp_dynamic_range_db <= 0.0 ||
        !isfinite(vca->initial_gain_offset)) {
        return M55_VCA_902_ERR_INVALID_PARAMETER;
    }

    eff = control_cv + vca->initial_gain_offset;
    if (eff <= 0.0) gain = 0.0;
    else if (eff >= vca->cv_max) gain = 1.0;
    else {
        norm = eff / vca->cv_max;
        if (vca->mode == M55_VCA_902_MODE_LINEAR) gain = norm;
        else gain = pow(10.0, (vca->exp_dynamic_range_db / 20.0) * (norm - 1.0));
    }

    y1 = gain * (signal_in_1 - signal_in_2);
    out->out_1 = y1;
    out->out_2 = -y1;
    out->gain = gain;
    return M55_VCA_902_OK;
}
