#ifndef M55_DSP_ENVELOPES_ENV_FOLLOWER_912_H
#define M55_DSP_ENVELOPES_ENV_FOLLOWER_912_H
#ifdef __cplusplus
extern "C" {
#endif
typedef enum m55_ef_912_status {
    M55_EF_912_OK = 0, M55_EF_912_ERR_INVALID_SAMPLE_RATE = 1,
    M55_EF_912_ERR_INVALID_TIME = 2, M55_EF_912_ERR_INVALID_PARAMETER = 3,
    M55_EF_912_ERR_INVALID_INPUT = 4, M55_EF_912_ERR_NULL_POINTER = 5,
    M55_EF_912_ERR_NUMERIC_OVERFLOW = 6
} m55_ef_912_status_t;
typedef struct m55_ef_912_output { double envelope; int trigger; } m55_ef_912_output_t;
typedef struct m55_ef_912 {
    double sample_rate_hz, attack_s, release_s, threshold, env;
} m55_ef_912_t;
m55_ef_912_status_t m55_ef_912_init(m55_ef_912_t*, double, double, double, double);
m55_ef_912_status_t m55_ef_912_reset(m55_ef_912_t*);
m55_ef_912_status_t m55_ef_912_process_sample(m55_ef_912_t*, double, m55_ef_912_output_t*);
#ifdef __cplusplus
}
#endif
#endif
