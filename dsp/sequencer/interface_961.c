#include "interface_961.h"
#include <math.h>
#include <stddef.h>

static m55_if_961_status_t validate_values(double threshold_v, double v_low, double v_high) {
    if (!isfinite(threshold_v) || !isfinite(v_low) || !isfinite(v_high))
        return M55_IF_961_ERR_INVALID_INPUT;
    if (v_high <= v_low) return M55_IF_961_ERR_INVALID_PARAMETER;
    return M55_IF_961_OK;
}
static m55_if_961_status_t validate_config(const m55_if_961_t *iface) {
    if (iface == NULL) return M55_IF_961_ERR_NULL_POINTER;
    return validate_values(iface->threshold_v, iface->v_low, iface->v_high);
}
m55_if_961_status_t m55_if_961_init(m55_if_961_t *iface, double threshold_v,
                                     double v_low, double v_high) {
    m55_if_961_status_t st;
    if (iface == NULL) return M55_IF_961_ERR_NULL_POINTER;
    /* Validate candidates before mutating the existing configuration. */
    st = validate_values(threshold_v, v_low, v_high);
    if (st != M55_IF_961_OK) return st;
    iface->threshold_v = threshold_v;
    iface->v_low = v_low;
    iface->v_high = v_high;
    return M55_IF_961_OK;
}
m55_if_961_status_t m55_if_961_v_to_s(const m55_if_961_t *iface, double v_in,
                                      int *out_s_active) {
    m55_if_961_status_t st;
    if (iface == NULL || out_s_active == NULL) return M55_IF_961_ERR_NULL_POINTER;
    st = validate_config(iface);
    if (st != M55_IF_961_OK) return st;
    if (!isfinite(v_in)) return M55_IF_961_ERR_INVALID_INPUT;
    *out_s_active = (v_in >= iface->threshold_v) ? 1 : 0;
    return M55_IF_961_OK;
}
m55_if_961_status_t m55_if_961_s_to_v(const m55_if_961_t *iface, int s_active,
                                      double *out_v) {
    m55_if_961_status_t st;
    if (iface == NULL || out_v == NULL) return M55_IF_961_ERR_NULL_POINTER;
    st = validate_config(iface);
    if (st != M55_IF_961_OK) return st;
    /* Every nonzero C int is interpreted as logically active. */
    *out_v = (s_active != 0) ? iface->v_high : iface->v_low;
    return M55_IF_961_OK;
}
