#include "m55_val_report.h"
#include <math.h>
#include <string.h>

static bool valid_error(m55_val_err_t e) {
    return e >= M55_VAL_OK && e <= M55_VAL_ERR_REPORT_INCONSISTENT;
}
static bool valid_state(m55_val_route_state_e s) {
    return s == M55_VAL_ROUTE_BLOCKED || s == M55_VAL_ROUTE_EXPERIMENTAL ||
           s == M55_VAL_ROUTE_RENDER_VERIFIED;
}
static uint8_t effective_budget(const m55_val_policy_t *p) {
    return p->max_extra_budget;
}
static uint8_t used_extra(size_t base, size_t candidate) {
    size_t n = candidate > base ? candidate - base : 0u;
    return n > UINT8_MAX ? UINT8_MAX : (uint8_t)n;
}
static uint8_t remaining_extra(size_t base, size_t used, uint8_t budget) {
    size_t free_slots = base < M55_MAX_CABLES ? M55_MAX_CABLES - base : 0u;
    size_t allowed = free_slots < budget ? free_slots : budget;
    return allowed > used ? (uint8_t)(allowed - used) : 0u;
}
static void report_init(m55_val_report_t *r, size_t base, size_t candidate, uint8_t budget) {
    memset(r, 0, sizeof(*r));
    r->error = M55_VAL_OK;
    r->failing_cable_index = UINT8_MAX;
    r->extra_used = used_extra(base, candidate);
    r->extra_remaining = remaining_extra(base, r->extra_used, budget);
}
static bool cable_equal(const m55_cable_t *a, const m55_cable_t *b) {
    return a->enabled == b->enabled && a->src == b->src && a->dst == b->dst &&
           a->sig_type == b->sig_type && isfinite(a->amount) && isfinite(b->amount) &&
           a->amount == b->amount;
}
const char *m55_val_err_name(m55_val_err_t e) {
    switch (e) {
        case M55_VAL_OK: return "OK";
        case M55_VAL_ERR_NULL_ARG: return "ERR_NULL_ARG";
        case M55_VAL_ERR_CABLE_COUNT: return "ERR_CABLE_COUNT";
        case M55_VAL_ERR_EXTRA_BUDGET: return "ERR_EXTRA_BUDGET";
        case M55_VAL_ERR_BASE_MUTATION: return "ERR_BASE_MUTATION";
        case M55_VAL_ERR_DISABLED_CABLE: return "ERR_DISABLED_CABLE";
        case M55_VAL_ERR_NON_FINITE: return "ERR_NON_FINITE";
        case M55_VAL_ERR_AMOUNT_RANGE: return "ERR_AMOUNT_RANGE";
        case M55_VAL_ERR_CABLE_INCOMPATIBLE: return "ERR_CABLE_INCOMPATIBLE";
        case M55_VAL_ERR_ROUTE_LOOKUP: return "ERR_ROUTE_LOOKUP";
        case M55_VAL_ERR_ROUTE_STATE: return "ERR_ROUTE_STATE";
        case M55_VAL_ERR_ROUTE_FLAGS: return "ERR_ROUTE_FLAGS";
        case M55_VAL_ERR_ROUTE_BLOCKED: return "ERR_ROUTE_BLOCKED";
        case M55_VAL_ERR_FEEDBACK_DENIED: return "ERR_FEEDBACK_DENIED";
        case M55_VAL_ERR_GATE_TRIGGER_DENIED: return "ERR_GATE_TRIGGER_DENIED";
        case M55_VAL_ERR_EXPERIMENTAL_DENIED: return "ERR_EXPERIMENTAL_DENIED";
        case M55_VAL_ERR_MISSING_EVIDENCE: return "ERR_MISSING_EVIDENCE";
        case M55_VAL_ERR_REPORT_INCONSISTENT: return "ERR_REPORT_INCONSISTENT";
        default: return "ERR_UNKNOWN";
    }
}

bool m55_val_patch_validate(const m55_patch_t *candidate, const m55_patch_t *approved_base,
                            const m55_val_policy_t *policy, m55_val_report_t *out) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    out->failing_cable_index = UINT8_MAX;
    if (!candidate || !approved_base || !policy) {
        out->error = M55_VAL_ERR_NULL_ARG;
        return false;
    }
    const size_t bc = approved_base->cable_count, cc = candidate->cable_count;
    const uint8_t budget = policy->max_extra_budget;
    report_init(out, bc, cc, budget <= M55_VAL_MAX_EXTRA_BUDGET ? budget : M55_VAL_MAX_EXTRA_BUDGET);

    /* Priority 1: all structural and budget failures, before any registry callback. */
    if (bc > M55_MAX_CABLES || cc > M55_MAX_CABLES) {
        out->error = M55_VAL_ERR_CABLE_COUNT; return false;
    }
    if (budget > M55_VAL_MAX_EXTRA_BUDGET) {
        out->error = M55_VAL_ERR_EXTRA_BUDGET; return false;
    }
    if (cc < bc) {
        out->error = M55_VAL_ERR_BASE_MUTATION; return false;
    }
    for (size_t i = 0; i < bc; ++i) {
        if (!cable_equal(&approved_base->cables[i], &candidate->cables[i])) {
            out->error = M55_VAL_ERR_BASE_MUTATION;
            out->failing_cable_index = (uint8_t)i; return false;
        }
    }
    if ((size_t)out->extra_used > (size_t)remaining_extra(bc, 0u, budget)) {
        out->error = M55_VAL_ERR_EXTRA_BUDGET; return false;
    }
    for (size_t i = 0; i < cc; ++i) {
        const m55_cable_t *c = &candidate->cables[i];
        out->failing_cable_index = (uint8_t)i;
        if (!c->enabled) {
            out->error = M55_VAL_ERR_DISABLED_CABLE; out->cleanup_required = true; return false;
        }
        if (!isfinite(c->amount)) { out->error = M55_VAL_ERR_NON_FINITE; return false; }
        if (c->amount < -1.0f || c->amount > 1.0f) {
            out->error = M55_VAL_ERR_AMOUNT_RANGE; return false;
        }
        if ((unsigned)c->src >= M55_SRC_COUNT || (unsigned)c->dst >= M55_DST_COUNT ||
            (unsigned)c->sig_type >= M55_SIG_COUNT ||
            !m55_cable_compatible(c->src, c->dst, c->sig_type)) {
            out->error = M55_VAL_ERR_CABLE_INCOMPATIBLE; return false;
        }
    }
    out->failing_cable_index = UINT8_MAX;
    if (cc == 0u) return true;
    if (!policy->lookup) { out->error = M55_VAL_ERR_ROUTE_LOOKUP; return false; }

    m55_val_route_info_t infos[M55_MAX_CABLES];
    memset(infos, 0, sizeof(infos));
    /* Priority 2: complete all lookups before applying any policy decision. */
    for (size_t i = 0; i < cc; ++i) {
        const m55_cable_t *c = &candidate->cables[i];
        if (!policy->lookup(policy->lookup_ctx, c->src, c->dst, (unsigned)c->sig_type, &infos[i])) {
            out->error = M55_VAL_ERR_ROUTE_LOOKUP; out->failing_cable_index = (uint8_t)i; return false;
        }
    }
    /* Priority 3: invalid state/flags, globally before BLOCKED and policy denials. */
    for (size_t i = 0; i < cc; ++i) {
        if (!valid_state(infos[i].state)) {
            out->error = M55_VAL_ERR_ROUTE_STATE; out->failing_cable_index = (uint8_t)i; return false;
        }
        if ((infos[i].flags_mask & (uint8_t)~M55_VAL_FLAG_KNOWN_MASK) != 0u) {
            out->error = M55_VAL_ERR_ROUTE_FLAGS; out->failing_cable_index = (uint8_t)i; return false;
        }
    }
    /* Summarize all known policy classes and independent renderer metadata. */
    for (size_t i = 0; i < cc; ++i) {
        if (infos[i].state == M55_VAL_ROUTE_EXPERIMENTAL) out->route_mask |= M55_VAL_RMASK_EXPERIMENTAL;
        if ((infos[i].flags_mask & M55_VAL_FLAG_FEEDBACK) != 0u) out->route_mask |= M55_VAL_RMASK_FEEDBACK;
        if ((infos[i].flags_mask & M55_VAL_FLAG_GATE_TRIG) != 0u) out->route_mask |= M55_VAL_RMASK_GATE_TRIG;
        if (infos[i].ext_dsp_c_diff) out->ext_dsp_c_diff_seen = true;
    }
    for (size_t i = 0; i < cc; ++i) {
        if (infos[i].state == M55_VAL_ROUTE_BLOCKED) {
            out->error = M55_VAL_ERR_ROUTE_BLOCKED; out->failing_cable_index = (uint8_t)i; return false;
        }
    }
    if (policy->strict_mode && (out->route_mask & M55_VAL_RMASK_FEEDBACK) != 0u) {
        out->error = M55_VAL_ERR_FEEDBACK_DENIED; return false;
    }
    if (policy->strict_mode && (out->route_mask & M55_VAL_RMASK_GATE_TRIG) != 0u) {
        out->error = M55_VAL_ERR_GATE_TRIGGER_DENIED; return false;
    }
    if ((out->route_mask & M55_VAL_RMASK_EXPERIMENTAL) != 0u &&
        (!policy->allow_experimental || policy->strict_mode)) {
        out->error = M55_VAL_ERR_EXPERIMENTAL_DENIED; return false;
    }
    for (size_t i = 0; i < cc; ++i) {
        if (infos[i].state == M55_VAL_ROUTE_RENDER_VERIFIED &&
            (memchr(infos[i].evidence_id, '\0', sizeof(infos[i].evidence_id)) == NULL ||
             infos[i].evidence_id[0] == '\0')) {
            out->error = M55_VAL_ERR_MISSING_EVIDENCE; out->failing_cable_index = (uint8_t)i; return false;
        }
    }
    out->failing_cable_index = UINT8_MAX;
    out->error = M55_VAL_OK;
    return true;
}

bool m55_val_report_consistent(const m55_val_report_t *r, const m55_val_policy_t *p,
                               size_t bc, size_t cc) {
    if (!r || !p || !valid_error(r->error)) return false;
    if (p->max_extra_budget > M55_VAL_MAX_EXTRA_BUDGET || bc > M55_MAX_CABLES || cc > M55_MAX_CABLES) return false;
    if ((r->route_mask & (uint8_t)~M55_VAL_RMASK_KNOWN_MASK) != 0u) return false;
    if (r->extra_used != used_extra(bc, cc)) return false;
    if (r->extra_remaining != remaining_extra(bc, r->extra_used, p->max_extra_budget)) return false;
    if (r->cleanup_required != (r->error == M55_VAL_ERR_DISABLED_CABLE)) return false;
    if (r->error == M55_VAL_OK && r->failing_cable_index != UINT8_MAX) return false;
    if (r->error != M55_VAL_OK && r->error != M55_VAL_ERR_REPORT_INCONSISTENT &&
        r->failing_cable_index != UINT8_MAX && r->failing_cable_index >= cc) return false;
    return true;
}

bool m55_val_can_commit(bool ok, const m55_val_report_t *r, const m55_val_policy_t *p,
                        size_t bc, size_t cc) {
    return ok && r && r->error == M55_VAL_OK && !r->cleanup_required &&
           m55_val_report_consistent(r, p, bc, cc);
}

bool m55_val_commit_patch(m55_engine_t *engine, const m55_patch_t *candidate,
                          const m55_patch_t *approved_base, const m55_val_policy_t *policy,
                          m55_val_report_t *out, m55_patch_t *ui_patch_out) {
    if (!engine || !candidate || !approved_base || !policy || !out) {
        if (out) { memset(out, 0, sizeof(*out)); out->error = M55_VAL_ERR_NULL_ARG; out->failing_cable_index = UINT8_MAX; }
        return false;
    }
    const bool valid = m55_val_patch_validate(candidate, approved_base, policy, out);
    if (!m55_val_can_commit(valid, out, policy, approved_base->cable_count, candidate->cable_count)) return false;
    if (!m55_engine_try_set_patch(engine, candidate)) return false; /* queue-full: report remains OK */
    if (ui_patch_out) *ui_patch_out = *candidate;
    return true;
}
