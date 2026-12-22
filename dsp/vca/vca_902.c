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

static m55_vca_902_status_t validate_config(const m55_vca_902_t *vca) {
    if (!is_valid_mode(vca->mode)) {
        return M55_VCA_902_ERR_INVALID_MODE;
    }
    if (!isfinite(vca->cv_max) || vca->cv_max <= 0.0 ||
        !isfinite(vca->exp_dynamic_range_db) || vca->exp_dynamic_range_db <= 0.0 ||
        !isfinite(vca->initial_gain_offset)) {
        return M55_VCA_902_ERR_INVALID_PARAMETER;
    }
    return M55_VCA_902_OK;
}

m55_vca_902_status_t m55_vca_902_init(
    m55_vca_902_t *vca,
    m55_vca_902_mode_t mode,
    double cv_max,
    double exp_dynamic_range_db,
    double initial_gain_offset
) {
    if (vca == NULL) {
        return M55_VCA_902_ERR_NULL_POINTER;
    }
    if (!is_valid_mode(mode)) {
        return M55_VCA_902_ERR_INVALID_MODE;
    }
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
    if (vca == NULL) {
        return M55_VCA_902_ERR_NULL_POINTER;
    }
    if (!is_valid_mode(mode)) {
        return M55_VCA_902_ERR_INVALID_MODE;
    }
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
    m55_vca_902_status_t cfg_st;
    double diff;
    double eff;
    double norm;
    double gain;
    double y1;
    double y2;

    if (vca == NULL || out == NULL) {
        return M55_VCA_902_ERR_NULL_POINTER;
    }
    cfg_st = validate_config(vca);
    if (cfg_st != M55_VCA_902_OK) {
        return cfg_st;
    }
    if (!isfinite(signal_in_1) || !isfinite(signal_in_2) || !isfinite(control_cv)) {
        return M55_VCA_902_ERR_INVALID_INPUT;
    }

    diff = signal_in_1 - signal_in_2;
    if (!isfinite(diff)) {
        return M55_VCA_902_ERR_NUMERIC_OVERFLOW;
    }

    eff = control_cv + vca->initial_gain_offset;
    if (!isfinite(eff)) {
        return M55_VCA_902_ERR_NUMERIC_OVERFLOW;
    }

    if (eff <= 0.0) {
        gain = 0.0;
    } else if (eff >= vca->cv_max) {
        gain = 1.0;
    } else {
        norm = eff / vca->cv_max;
        if (vca->mode == M55_VCA_902_MODE_LINEAR) {
            gain = norm;
        } else {
            gain = pow(10.0, (vca->exp_dynamic_range_db / 20.0) * (norm - 1.0));
            if (!isfinite(gain)) {
                return M55_VCA_902_ERR_NUMERIC_OVERFLOW;
            }
        }
    }

    y1 = gain * diff;
    y2 = -y1;
    if (!isfinite(y1) || !isfinite(y2)) {
        return M55_VCA_902_ERR_NUMERIC_OVERFLOW;
    }

    out->out_1 = y1;
    out->out_2 = y2;
    out->gain = gain;
    return M55_VCA_902_OK;
}
