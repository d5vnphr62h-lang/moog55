/**
 * @file vca_902.h
 * @brief Geïsoleerde C99/C11-referentie-implementatie van de 902 VCA.
 *
 * Contract: dsp/vca/vca_902_contract.md
 */

#ifndef M55_DSP_VCA_VCA_902_H
#define M55_DSP_VCA_VCA_902_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum m55_vca_902_status {
    M55_VCA_902_OK = 0,
    M55_VCA_902_ERR_INVALID_MODE = 1,
    M55_VCA_902_ERR_INVALID_PARAMETER = 2,
    M55_VCA_902_ERR_INVALID_INPUT = 3,
    M55_VCA_902_ERR_NULL_POINTER = 4,
    M55_VCA_902_ERR_NUMERIC_OVERFLOW = 5
} m55_vca_902_status_t;

typedef enum m55_vca_902_mode {
    M55_VCA_902_MODE_LINEAR = 0,
    M55_VCA_902_MODE_EXPONENTIAL = 1
} m55_vca_902_mode_t;

typedef struct m55_vca_902_output {
    double out_1;
    double out_2;
    double gain;
} m55_vca_902_output_t;

typedef struct m55_vca_902 {
    m55_vca_902_mode_t mode;
    double cv_max;
    double exp_dynamic_range_db;
    double initial_gain_offset;
} m55_vca_902_t;

m55_vca_902_status_t m55_vca_902_init(
    m55_vca_902_t *vca,
    m55_vca_902_mode_t mode,
    double cv_max,
    double exp_dynamic_range_db,
    double initial_gain_offset
);

m55_vca_902_status_t m55_vca_902_set_mode(
    m55_vca_902_t *vca,
    m55_vca_902_mode_t mode
);

m55_vca_902_status_t m55_vca_902_process_sample(
    const m55_vca_902_t *vca,
    double signal_in_1,
    double signal_in_2,
    double control_cv,
    m55_vca_902_output_t *out
);

#ifdef __cplusplus
}
#endif

#endif /* M55_DSP_VCA_VCA_902_H */
