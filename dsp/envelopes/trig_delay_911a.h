#ifndef M55_DSP_ENVELOPES_TRIG_DELAY_911A_H
#define M55_DSP_ENVELOPES_TRIG_DELAY_911A_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum m55_td_911a_status {
    M55_TD_911A_OK = 0,
    M55_TD_911A_ERR_INVALID_SAMPLE_RATE = 1,
    M55_TD_911A_ERR_INVALID_TIME = 2,
    M55_TD_911A_ERR_INVALID_CHANNEL = 3,
    M55_TD_911A_ERR_NULL_POINTER = 4,
    M55_TD_911A_ERR_NUMERIC_OVERFLOW = 5
} m55_td_911a_status_t;

typedef enum m55_td_911a_state {
    M55_TD_911A_STATE_IDLE = 0,
    M55_TD_911A_STATE_DELAYING = 1,
    M55_TD_911A_STATE_ACTIVE = 2
} m55_td_911a_state_t;

typedef struct m55_td_911a_channel {
    double delay_s;
    double width_s;
    m55_td_911a_state_t state;
    int32_t counter;
    int prev_trigger;
} m55_td_911a_channel_t;

typedef struct m55_td_911a {
    double sample_rate_hz;
    m55_td_911a_channel_t channels[2];
} m55_td_911a_t;

m55_td_911a_status_t m55_td_911a_init(m55_td_911a_t *td, double sample_rate_hz);
m55_td_911a_status_t m55_td_911a_set_channel_times(m55_td_911a_t *td, int channel, double delay_s, double width_s);
m55_td_911a_status_t m55_td_911a_reset(m55_td_911a_t *td);
m55_td_911a_status_t m55_td_911a_process_sample(m55_td_911a_t *td, int channel, int trigger_in, int *out_trig);

#ifdef __cplusplus
}
#endif
#endif
