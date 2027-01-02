#ifndef M55_VAL_REPORT_H
#define M55_VAL_REPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "m55_dsp.h"

#ifdef __cplusplus
extern "C" {
#endif

#define M55_VAL_MAX_EXTRA_BUDGET 4u
#define M55_VAL_EVIDENCE_ID_CAP 64u

typedef enum m55_val_err_e {
    M55_VAL_OK = 0,
    M55_VAL_ERR_NULL_ARG,
    M55_VAL_ERR_CABLE_COUNT,
    M55_VAL_ERR_EXTRA_BUDGET,
    M55_VAL_ERR_BASE_MUTATION,
    M55_VAL_ERR_DISABLED_CABLE,
    M55_VAL_ERR_NON_FINITE,
    M55_VAL_ERR_AMOUNT_RANGE,
    M55_VAL_ERR_CABLE_INCOMPATIBLE,
    M55_VAL_ERR_ROUTE_LOOKUP,
    M55_VAL_ERR_ROUTE_STATE,
    M55_VAL_ERR_ROUTE_FLAGS,
    M55_VAL_ERR_ROUTE_BLOCKED,
    M55_VAL_ERR_FEEDBACK_DENIED,
    M55_VAL_ERR_GATE_TRIGGER_DENIED,
    M55_VAL_ERR_EXPERIMENTAL_DENIED,
    M55_VAL_ERR_MISSING_EVIDENCE,
    M55_VAL_ERR_REPORT_INCONSISTENT
} m55_val_err_t;

typedef enum m55_val_route_mask_e {
    M55_VAL_RMASK_NONE = 0x00u,
    M55_VAL_RMASK_EXPERIMENTAL = 0x01u,
    M55_VAL_RMASK_FEEDBACK = 0x02u,
    M55_VAL_RMASK_GATE_TRIG = 0x04u
} m55_val_route_mask_e;

#define M55_VAL_RMASK_KNOWN_MASK ((uint8_t)(M55_VAL_RMASK_EXPERIMENTAL | M55_VAL_RMASK_FEEDBACK | M55_VAL_RMASK_GATE_TRIG))

typedef enum m55_val_route_flags_e {
    M55_VAL_FLAG_FEEDBACK = 0x01u,
    M55_VAL_FLAG_GATE_TRIG = 0x02u
} m55_val_route_flags_e;

#define M55_VAL_FLAG_KNOWN_MASK ((uint8_t)(M55_VAL_FLAG_FEEDBACK | M55_VAL_FLAG_GATE_TRIG))

typedef enum m55_val_route_state_e {
    M55_VAL_ROUTE_UNKNOWN = 0,
    M55_VAL_ROUTE_BLOCKED,
    M55_VAL_ROUTE_EXPERIMENTAL,
    M55_VAL_ROUTE_RENDER_VERIFIED
} m55_val_route_state_e;

typedef struct m55_val_route_info_s {
    m55_val_route_state_e state;
    uint8_t flags_mask;
    bool ext_dsp_c_diff;
    char evidence_id[M55_VAL_EVIDENCE_ID_CAP];
} m55_val_route_info_t;

typedef bool (*m55_val_route_lookup_fn)(void *ctx, unsigned src, unsigned dst,
                                        unsigned sig_type, m55_val_route_info_t *out_info);

typedef struct m55_val_policy_s {
    bool strict_mode;
    bool allow_experimental;
    uint8_t max_extra_budget;
    m55_val_route_lookup_fn lookup;
    void *lookup_ctx;
} m55_val_policy_t;

typedef struct m55_val_report_s {
    m55_val_err_t error;
    uint8_t extra_used;
    uint8_t extra_remaining;
    uint8_t route_mask;
    uint8_t failing_cable_index;
    bool cleanup_required;
    bool ext_dsp_c_diff_seen;
} m55_val_report_t;

const char *m55_val_err_name(m55_val_err_t err);
bool m55_val_patch_validate(const m55_patch_t *candidate, const m55_patch_t *approved_base,
                            const m55_val_policy_t *policy, m55_val_report_t *out_report);
bool m55_val_report_consistent(const m55_val_report_t *report, const m55_val_policy_t *policy,
                               size_t base_count, size_t candidate_count);
bool m55_val_can_commit(bool validator_ok, const m55_val_report_t *report,
                        const m55_val_policy_t *policy, size_t base_count, size_t candidate_count);
bool m55_val_commit_patch(m55_engine_t *engine, const m55_patch_t *candidate,
                          const m55_patch_t *approved_base, const m55_val_policy_t *policy,
                          m55_val_report_t *out_report, m55_patch_t *ui_patch_out);

static inline int m55_val_report_status_line(const m55_val_report_t *report, char *buf, size_t cap) {
    if (!buf || cap == 0u) return -1;
    buf[0] = '\0';
    int n;
    if (!report) {
        n = snprintf(buf, cap, "ERR_NULL | bud=0/%u rem=0 | rmask=0x00 | cln=0",
                     (unsigned)M55_VAL_MAX_EXTRA_BUDGET);
    } else {
        const char *name = m55_val_err_name(report->error);
        if (!name) name = "ERR_UNKNOWN";
        n = snprintf(buf, cap, "%s | bud=%u/%u rem=%u | rmask=0x%02x | cln=%u",
                     name, (unsigned)report->extra_used, (unsigned)M55_VAL_MAX_EXTRA_BUDGET,
                     (unsigned)report->extra_remaining, (unsigned)report->route_mask,
                     report->cleanup_required ? 1u : 0u);
    }
    if (n < 0) { buf[0] = '\0'; return -1; }
    buf[cap - 1u] = '\0';
    return n;
}

#ifdef __cplusplus
}
#endif
#endif
