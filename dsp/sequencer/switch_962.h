#ifndef M55_DSP_SEQUENCER_SWITCH_962_H
#define M55_DSP_SEQUENCER_SWITCH_962_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum m55_sw_962_status {
    M55_SW_962_OK = 0,
    M55_SW_962_ERR_INVALID_CHANNEL = 1,
    M55_SW_962_ERR_INVALID_INPUT = 2,
    M55_SW_962_ERR_NULL_POINTER = 3
} m55_sw_962_status_t;

typedef struct m55_sw_962 { int index; } m55_sw_962_t;

m55_sw_962_status_t m55_sw_962_init(m55_sw_962_t *sw);
m55_sw_962_status_t m55_sw_962_reset(m55_sw_962_t *sw);
m55_sw_962_status_t m55_sw_962_shift(m55_sw_962_t *sw);
m55_sw_962_status_t m55_sw_962_select(m55_sw_962_t *sw, int index);
m55_sw_962_status_t m55_sw_962_process_sample(m55_sw_962_t *sw, double x0, double x1,
                                               double x2, int shift_trigger, double *out_y);

#ifdef __cplusplus
}
#endif
#endif
