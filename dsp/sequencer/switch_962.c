#include "switch_962.h"
#include <math.h>
#include <stddef.h>

m55_sw_962_status_t m55_sw_962_init(m55_sw_962_t *sw) {
    if (sw == NULL) return M55_SW_962_ERR_NULL_POINTER;
    sw->index = 0;
    return M55_SW_962_OK;
}
m55_sw_962_status_t m55_sw_962_reset(m55_sw_962_t *sw) { return m55_sw_962_init(sw); }

m55_sw_962_status_t m55_sw_962_shift(m55_sw_962_t *sw) {
    if (sw == NULL) return M55_SW_962_ERR_NULL_POINTER;
    if (sw->index < 0 || sw->index > 2) return M55_SW_962_ERR_INVALID_CHANNEL;
    sw->index = (sw->index + 1) % 3;
    return M55_SW_962_OK;
}
m55_sw_962_status_t m55_sw_962_select(m55_sw_962_t *sw, int index) {
    if (sw == NULL) return M55_SW_962_ERR_NULL_POINTER;
    if (index < 0 || index > 2) return M55_SW_962_ERR_INVALID_CHANNEL;
    sw->index = index;
    return M55_SW_962_OK;
}
m55_sw_962_status_t m55_sw_962_process_sample(m55_sw_962_t *sw, double x0, double x1,
                                               double x2, int shift_trigger, double *out_y) {
    double inputs[3];
    int next_index;
    if (sw == NULL || out_y == NULL) return M55_SW_962_ERR_NULL_POINTER;
    if (sw->index < 0 || sw->index > 2) return M55_SW_962_ERR_INVALID_CHANNEL;
    if (!isfinite(x0) || !isfinite(x1) || !isfinite(x2)) return M55_SW_962_ERR_INVALID_INPUT;
    next_index = shift_trigger ? (sw->index + 1) % 3 : sw->index;
    inputs[0] = x0; inputs[1] = x1; inputs[2] = x2;
    *out_y = inputs[next_index];
    sw->index = next_index;
    return M55_SW_962_OK;
}
