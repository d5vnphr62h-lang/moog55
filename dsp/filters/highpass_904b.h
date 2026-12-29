#ifndef M55_DSP_FILTERS_HIGHPASS_904B_H
#define M55_DSP_FILTERS_HIGHPASS_904B_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum m55_hp_904b_status {
    M55_HP_904B_OK = 0,
    M55_HP_904B_ERR_INVALID_SAMPLE_RATE = 1,
    M55_HP_904B_ERR_INVALID_CUTOFF = 2,
    M55_HP_904B_ERR_INVALID_OVERSAMPLE = 3,
    M55_HP_904B_ERR_INVALID_INPUT = 4,
    M55_HP_904B_ERR_NULL_POINTER = 5,
    M55_HP_904B_ERR_NUMERIC_OVERFLOW = 6
} m55_hp_904b_status_t;

typedef struct m55_hp_904b {
    double sample_rate_hz;
    double cutoff_hz;
    int oversample;
    double state[4];
} m55_hp_904b_t;

m55_hp_904b_status_t m55_hp_904b_init(m55_hp_904b_t *flt, double sample_rate_hz, double cutoff_hz, int oversample);
m55_hp_904b_status_t m55_hp_904b_set_cutoff(m55_hp_904b_t *flt, double cutoff_hz);
m55_hp_904b_status_t m55_hp_904b_reset(m55_hp_904b_t *flt);
m55_hp_904b_status_t m55_hp_904b_process_sample(m55_hp_904b_t *flt, double x, double *out_y);

#ifdef __cplusplus
}
#endif
#endif
