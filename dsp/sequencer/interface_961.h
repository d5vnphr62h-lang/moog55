#ifndef M55_DSP_SEQUENCER_INTERFACE_961_H
#define M55_DSP_SEQUENCER_INTERFACE_961_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum m55_if_961_status {
    M55_IF_961_OK = 0,
    M55_IF_961_ERR_INVALID_INPUT = 1,
    M55_IF_961_ERR_INVALID_PARAMETER = 2,
    M55_IF_961_ERR_NULL_POINTER = 3
} m55_if_961_status_t;

typedef struct m55_if_961 {
    double threshold_v;
    double v_low;
    double v_high;
} m55_if_961_t;

m55_if_961_status_t m55_if_961_init(m55_if_961_t *iface, double threshold_v, double v_low, double v_high);
m55_if_961_status_t m55_if_961_v_to_s(const m55_if_961_t *iface, double v_in, int *out_s_active);
m55_if_961_status_t m55_if_961_s_to_v(const m55_if_961_t *iface, int s_active, double *out_v);

#ifdef __cplusplus
}
#endif
#endif
