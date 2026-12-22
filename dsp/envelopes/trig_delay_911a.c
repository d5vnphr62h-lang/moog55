#include "trig_delay_911a.h"
#include <limits.h>
#include <math.h>
#include <stddef.h>

static m55_td_911a_status_t to_sample_count(double time_s, double sample_rate_hz,
                                             int32_t minimum, int32_t *out_count) {
    double scaled;
    double rounded;
    if (out_count == NULL) return M55_TD_911A_ERR_NULL_POINTER;
    scaled = time_s * sample_rate_hz;
    if (!isfinite(scaled) || scaled < 0.0 || scaled > (double)INT32_MAX)
        return M55_TD_911A_ERR_NUMERIC_OVERFLOW;
    rounded = floor(scaled + 0.5);
    if (!isfinite(rounded) || rounded > (double)INT32_MAX)
        return M55_TD_911A_ERR_NUMERIC_OVERFLOW;
    *out_count = ((int32_t)rounded < minimum) ? minimum : (int32_t)rounded;
    return M55_TD_911A_OK;
}

m55_td_911a_status_t m55_td_911a_init(m55_td_911a_t *td, double sample_rate_hz) {
    int i;
    if (td == NULL) return M55_TD_911A_ERR_NULL_POINTER;
    if (!isfinite(sample_rate_hz) || sample_rate_hz <= 0.0)
        return M55_TD_911A_ERR_INVALID_SAMPLE_RATE;
    td->sample_rate_hz = sample_rate_hz;
    for (i = 0; i < 2; ++i) {
        td->channels[i].delay_s = 0.0;
        td->channels[i].width_s = 0.01;
        td->channels[i].state = M55_TD_911A_STATE_IDLE;
        td->channels[i].counter = 0;
        td->channels[i].prev_trigger = 0;
    }
    return M55_TD_911A_OK;
}

m55_td_911a_status_t m55_td_911a_set_channel_times(m55_td_911a_t *td, int channel,
                                                     double delay_s, double width_s) {
    int32_t delay_count, width_count;
    m55_td_911a_status_t st;
    if (td == NULL) return M55_TD_911A_ERR_NULL_POINTER;
    if (channel != 0 && channel != 1) return M55_TD_911A_ERR_INVALID_CHANNEL;
    if (!isfinite(td->sample_rate_hz) || td->sample_rate_hz <= 0.0)
        return M55_TD_911A_ERR_INVALID_SAMPLE_RATE;
    if (!isfinite(delay_s) || delay_s < 0.0 || !isfinite(width_s) || width_s <= 0.0)
        return M55_TD_911A_ERR_INVALID_TIME;
    st = to_sample_count(delay_s, td->sample_rate_hz, 0, &delay_count);
    if (st != M55_TD_911A_OK) return st;
    st = to_sample_count(width_s, td->sample_rate_hz, 1, &width_count);
    if (st != M55_TD_911A_OK) return st;
    td->channels[channel].delay_s = delay_s;
    td->channels[channel].width_s = width_s;
    return M55_TD_911A_OK;
}

m55_td_911a_status_t m55_td_911a_reset(m55_td_911a_t *td) {
    int i;
    if (td == NULL) return M55_TD_911A_ERR_NULL_POINTER;
    for (i = 0; i < 2; ++i) {
        td->channels[i].state = M55_TD_911A_STATE_IDLE;
        td->channels[i].counter = 0;
        td->channels[i].prev_trigger = 0;
    }
    return M55_TD_911A_OK;
}

m55_td_911a_status_t m55_td_911a_process_sample(m55_td_911a_t *td, int channel,
                                                 int trigger_in, int *out_trig) {
    m55_td_911a_channel_t *ch;
    int32_t delay_samples, width_samples;
    m55_td_911a_status_t st;
    int trig_high, rising_edge, result = 0;
    if (td == NULL || out_trig == NULL) return M55_TD_911A_ERR_NULL_POINTER;
    if (!isfinite(td->sample_rate_hz) || td->sample_rate_hz <= 0.0)
        return M55_TD_911A_ERR_INVALID_SAMPLE_RATE;
    if (channel != 0 && channel != 1) return M55_TD_911A_ERR_INVALID_CHANNEL;
    ch = &td->channels[channel];
    st = to_sample_count(ch->delay_s, td->sample_rate_hz, 0, &delay_samples);
    if (st != M55_TD_911A_OK) return st;
    st = to_sample_count(ch->width_s, td->sample_rate_hz, 1, &width_samples);
    if (st != M55_TD_911A_OK) return st;
    trig_high = (trigger_in != 0);
    rising_edge = trig_high && !ch->prev_trigger;
    ch->prev_trigger = trig_high;
    if (rising_edge) {
        ch->state = (delay_samples == 0) ? M55_TD_911A_STATE_ACTIVE : M55_TD_911A_STATE_DELAYING;
        ch->counter = (delay_samples == 0) ? width_samples : delay_samples;
    }
    if (ch->state == M55_TD_911A_STATE_DELAYING) {
        --ch->counter;
        if (ch->counter <= 0) {
            ch->state = M55_TD_911A_STATE_ACTIVE;
            ch->counter = width_samples;
        }
    } else if (ch->state == M55_TD_911A_STATE_ACTIVE) {
        result = 1;
        --ch->counter;
        if (ch->counter <= 0) {
            ch->state = M55_TD_911A_STATE_IDLE;
            ch->counter = 0;
        }
    } else if (ch->state != M55_TD_911A_STATE_IDLE) {
        return M55_TD_911A_ERR_INVALID_TIME;
    }
    *out_trig = result;
    return M55_TD_911A_OK;
}
