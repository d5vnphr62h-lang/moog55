#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include "../../dsp/envelopes/trig_delay_911a.h"
#include "../../dsp/filters/highpass_904b.h"
#include "../../dsp/sequencer/interface_961.h"
#include "../../dsp/sequencer/switch_962.h"

int main(void) {
    m55_td_911a_t td;
    int out = 99;
    assert(m55_td_911a_init(&td, 100.0) == M55_TD_911A_OK);
    assert(m55_td_911a_set_channel_times(&td, 0, 0.02, 0.02) == M55_TD_911A_OK);
    assert(m55_td_911a_set_channel_times(&td, 1, 0.0, 0.01) == M55_TD_911A_OK);
    assert(m55_td_911a_process_sample(&td, 0, 1, &out) == M55_TD_911A_OK && out == 0);
    assert(m55_td_911a_process_sample(&td, 1, 1, &out) == M55_TD_911A_OK && out == 1);
    assert(m55_td_911a_process_sample(&td, 0, 1, &out) == M55_TD_911A_OK && out == 0);
    assert(m55_td_911a_process_sample(&td, 0, 1, &out) == M55_TD_911A_OK && out == 1);
    assert(m55_td_911a_process_sample(&td, 0, 0, &out) == M55_TD_911A_OK && out == 1);
    assert(m55_td_911a_process_sample(&td, 0, 1, &out) == M55_TD_911A_OK && out == 0);
    assert(m55_td_911a_process_sample(&td, 0, 1, &out) == M55_TD_911A_OK && out == 0);
    assert(m55_td_911a_process_sample(&td, 0, 1, &out) == M55_TD_911A_OK && out == 1);
    td.sample_rate_hz = 0.0;
    assert(m55_td_911a_set_channel_times(&td, 0, 0.1, 0.1) == M55_TD_911A_ERR_INVALID_SAMPLE_RATE);
    assert(m55_td_911a_init(&td, 1.0) == M55_TD_911A_OK);
    assert(m55_td_911a_set_channel_times(&td, 0, (double)INT_MAX, 1.0) == M55_TD_911A_OK);
    assert(m55_td_911a_set_channel_times(&td, 0, (double)INT_MAX + 1.0, 1.0) == M55_TD_911A_ERR_NUMERIC_OVERFLOW);

    m55_hp_904b_t hp;
    double y = 123.0, old_state[4];
    assert(m55_hp_904b_init(&hp, 48000.0, 1000.0, 4) == M55_HP_904B_OK);
    hp.state[0] = -1e308;
    hp.state[1] = hp.state[2] = hp.state[3] = 0.0;
    for (int i = 0; i < 4; ++i) old_state[i] = hp.state[i];
    assert(m55_hp_904b_process_sample(&hp, 1e308, &y) == M55_HP_904B_ERR_NUMERIC_OVERFLOW);
    assert(y == 123.0);
    for (int i = 0; i < 4; ++i) assert(hp.state[i] == old_state[i]);
    hp.state[0] = hp.state[1] = hp.state[2] = hp.state[3] = 0.0;
    hp.sample_rate_hz = 1e308;
    hp.oversample = 2;
    assert(m55_hp_904b_process_sample(&hp, 0.1, &y) == M55_HP_904B_ERR_NUMERIC_OVERFLOW);
    assert(hp.state[0] == 0.0 && hp.state[1] == 0.0 && hp.state[2] == 0.0 && hp.state[3] == 0.0);

    m55_if_961_t iface = {1.5, 0.0, 5.0};
    double v = 77.0;
    int active = 77;
    assert(m55_if_961_init(&iface, 2.0, 0.0, 5.0) == M55_IF_961_OK);
    assert(m55_if_961_init(&iface, 2.0, 5.0, 5.0) == M55_IF_961_ERR_INVALID_PARAMETER);
    assert(iface.threshold_v == 2.0 && iface.v_low == 0.0 && iface.v_high == 5.0);
    assert(m55_if_961_s_to_v(&iface, 0, &v) == M55_IF_961_OK && v == 0.0);
    assert(m55_if_961_s_to_v(&iface, 2, &v) == M55_IF_961_OK && v == 5.0);
    assert(m55_if_961_s_to_v(&iface, -7, &v) == M55_IF_961_OK && v == 5.0);
    assert(m55_if_961_v_to_s(&iface, 2.0, &active) == M55_IF_961_OK && active == 1);

    m55_sw_962_t sw;
    y = 88.0;
    assert(m55_sw_962_init(&sw) == M55_SW_962_OK);
    assert(m55_sw_962_process_sample(&sw, 1.0, 2.0, 3.0, 1, &y) == M55_SW_962_OK && y == 2.0 && sw.index == 1);
    assert(m55_sw_962_process_sample(&sw, 1.0, NAN, 3.0, 1, &y) == M55_SW_962_ERR_INVALID_INPUT && y == 2.0 && sw.index == 1);
    sw.index = 8;
    assert(m55_sw_962_process_sample(&sw, 1.0, 2.0, 3.0, 1, &y) == M55_SW_962_ERR_INVALID_CHANNEL && y == 2.0 && sw.index == 8);

    puts("PASS: isolated C regression checks for 911A, 904B, 961 and 962");
    return 0;
}
