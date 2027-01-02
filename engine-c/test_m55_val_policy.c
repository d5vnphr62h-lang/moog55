#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "m55_val_report.h"

typedef struct stub_route_entry_s {
    unsigned src;
    unsigned dst;
    unsigned sig_type;
    bool lookup_ok;
    bool raw_evidence_no_nul;
    m55_val_route_info_t info;
} stub_route_entry_t;

typedef struct stub_registry_s {
    const stub_route_entry_t *entries;
    size_t count;
    unsigned calls;
} stub_registry_t;

static bool stub_lookup(void *ctx, unsigned src, unsigned dst, unsigned sig_type,
                        m55_val_route_info_t *out_info) {
    stub_registry_t *reg = (stub_registry_t *)ctx;
    if (!reg || !out_info) return false;
    reg->calls++;
    for (size_t i = 0; i < reg->count; ++i) {
        const stub_route_entry_t *e = &reg->entries[i];
        if (e->src == src && e->dst == dst && e->sig_type == sig_type) {
            if (!e->lookup_ok) return false;
            *out_info = e->info;
            if (e->raw_evidence_no_nul)
                memset(out_info->evidence_id, 'X', sizeof(out_info->evidence_id));
            return true;
        }
    }
    return false;
}

static m55_val_policy_t make_policy(stub_registry_t *reg, bool strict_mode,
                                    bool allow_experimental, uint8_t max_extra_budget) {
    m55_val_policy_t pol;
    memset(&pol, 0, sizeof(pol));
    pol.strict_mode = strict_mode;
    pol.allow_experimental = allow_experimental;
    pol.max_extra_budget = max_extra_budget;
    pol.lookup = stub_lookup;
    pol.lookup_ctx = reg;
    return pol;
}

static m55_cable_t make_cable(bool enabled, uint8_t src, uint8_t dst,
                              m55_sig_type_t sig, float amount) {
    m55_cable_t c;
    memset(&c, 0, sizeof(c));
    c.enabled = enabled;
    c.src = src;
    c.dst = dst;
    c.sig_type = sig;
    c.amount = amount;
    return c;
}

static stub_route_entry_t make_entry(unsigned src, unsigned dst, m55_sig_type_t sig,
                                     m55_val_route_state_e state, uint8_t flags_mask,
                                     const char *ev_id, bool ext_diff) {
    stub_route_entry_t e;
    memset(&e, 0, sizeof(e));
    e.src = src;
    e.dst = dst;
    e.sig_type = (unsigned)sig;
    e.lookup_ok = true;
    e.info.state = state;
    e.info.flags_mask = flags_mask;
    e.info.ext_dsp_c_diff = ext_diff;
    if (ev_id && ev_id[0] != '\0')
        snprintf(e.info.evidence_id, sizeof(e.info.evidence_id), "%s", ev_id);
    return e;
}

static void test_null_and_empty_base(void) {
    m55_engine_t engine;
    m55_engine_init(&engine, 44100.0f);
    m55_patch_t base, cand, ui_out;
    memset(&base, 0, sizeof(base));
    memset(&cand, 0, sizeof(cand));
    memset(&ui_out, 0, sizeof(ui_out));
    stub_registry_t reg = { .entries = NULL, .count = 0u, .calls = 0u };
    m55_val_policy_t pol = make_policy(&reg, true, false, M55_VAL_MAX_EXTRA_BUDGET);
    m55_val_report_t rep;
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_patch_validate(NULL, &base, &pol, &rep));
    assert(rep.error == M55_VAL_ERR_NULL_ARG);
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_patch_validate(&cand, NULL, &pol, &rep));
    assert(rep.error == M55_VAL_ERR_NULL_ARG);
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_patch_validate(&cand, &base, NULL, &rep));
    assert(rep.error == M55_VAL_ERR_NULL_ARG);
    assert(!m55_val_patch_validate(&cand, &base, &pol, NULL));
    assert(!m55_val_commit_patch(&engine, &cand, &base, &pol, NULL, &ui_out));
    assert(!m55_val_commit_patch(NULL, &cand, &base, &pol, &rep, &ui_out));
    assert(rep.error == M55_VAL_ERR_NULL_ARG);
    memset(&rep, 0, sizeof(rep));
    assert(m55_val_patch_validate(&cand, &base, &pol, &rep));
    assert(rep.error == M55_VAL_OK);
    assert(rep.extra_used == 0u);
    assert(m55_val_report_consistent(&rep, &pol, 0u, 0u));
    assert(m55_val_can_commit(true, &rep, &pol, 0u, 0u));
}

static void test_budget_and_exact_four_extra(void) {
    m55_patch_t base, cand;
    memset(&base, 0, sizeof(base));
    memset(&cand, 0, sizeof(cand));
    const uint8_t valid_cv_pairs[4][2] = {
        { 0u, 0u }, { 1u, 2u }, { 2u, 4u }, { 3u, 5u }
    };
    stub_route_entry_t entries[4];
    for (size_t i = 0; i < 4u; ++i)
        entries[i] = make_entry(valid_cv_pairs[i][0], valid_cv_pairs[i][1],
                                M55_SIG_CV, M55_VAL_ROUTE_RENDER_VERIFIED, 0u, "ok-ev", false);
    stub_registry_t reg = { .entries = entries, .count = 4u, .calls = 0u };
    m55_val_policy_t over_cap_pol = make_policy(
        &reg, true, false, (uint8_t)(M55_VAL_MAX_EXTRA_BUDGET + 1u));
    m55_val_report_t rep;
    memset(&rep, 0, sizeof(rep));
    rep.error = M55_VAL_OK;
    assert(!m55_val_report_consistent(&rep, &over_cap_pol, 0u, 0u));
    assert(!m55_val_can_commit(true, &rep, &over_cap_pol, 0u, 0u));
    m55_val_policy_t pol4 = make_policy(&reg, true, false, 4u);
    cand.cable_count = 4;
    for (size_t i = 0; i < 4u; ++i)
        cand.cables[i] = make_cable(true, valid_cv_pairs[i][0], valid_cv_pairs[i][1],
                                    M55_SIG_CV, 0.25f);
    memset(&rep, 0, sizeof(rep));
    assert(m55_val_patch_validate(&cand, &base, &pol4, &rep));
    assert(rep.error == M55_VAL_OK);
    assert(rep.extra_used == 4u);
    assert(m55_val_report_consistent(&rep, &pol4, 0u, 4u));
    m55_val_policy_t pol2 = make_policy(&reg, true, false, 2u);
    cand.cable_count = 3;
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_patch_validate(&cand, &base, &pol2, &rep));
    assert(rep.error == M55_VAL_ERR_EXTRA_BUDGET);
    assert(!m55_val_can_commit(false, &rep, &pol2, 0u, 3u));
    cand.cable_count = (uint8_t)(M55_MAX_CABLES + 1u);
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_patch_validate(&cand, &base, &pol4, &rep));
    assert(rep.error == M55_VAL_ERR_CABLE_COUNT);
}

static void test_pre_sanitizer_guards_and_amounts(void) {
    m55_engine_t engine;
    m55_engine_init(&engine, 44100.0f);
    m55_patch_t base, cand, ui_out;
    memset(&base, 0, sizeof(base));
    memset(&cand, 0, sizeof(cand));
    memset(&ui_out, 0, sizeof(ui_out));
    snprintf(ui_out.name, sizeof(ui_out.name), "%s", "sentinel-ui");
    base.cable_count = 1;
    base.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, 0.5f);
    cand = base;
    cand.cables[0].amount = -0.5f;
    unsigned head_before = atomic_load_explicit(&engine.patch_head, memory_order_acquire);
    unsigned tail_before = atomic_load_explicit(&engine.patch_tail, memory_order_acquire);
    char cur_before[sizeof(engine.current_patch.name)];
    snprintf(cur_before, sizeof(cur_before), "%s", engine.current_patch.name);
    stub_registry_t reg = { .entries = NULL, .count = 0u, .calls = 0u };
    m55_val_policy_t pol = make_policy(&reg, true, false, 4u);
    m55_val_report_t rep;
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_commit_patch(&engine, &cand, &base, &pol, &rep, &ui_out));
    assert(rep.error == M55_VAL_ERR_BASE_MUTATION);
    assert(rep.failing_cable_index == 0u);
    assert(strcmp(ui_out.name, "sentinel-ui") == 0);
    assert(atomic_load_explicit(&engine.patch_head, memory_order_acquire) == head_before);
    assert(atomic_load_explicit(&engine.patch_tail, memory_order_acquire) == tail_before);
    assert(strcmp(engine.current_patch.name, cur_before) == 0);
    stub_route_entry_t e_ok = make_entry(0u, 0u, M55_SIG_CV,
                                         M55_VAL_ROUTE_RENDER_VERIFIED, 0u, "ok-1", false);
    stub_registry_t reg_ok = { .entries = &e_ok, .count = 1u, .calls = 0u };
    m55_val_policy_t pol_ok = make_policy(&reg_ok, true, false, 4u);
    memset(&base, 0, sizeof(base));
    cand = base;
    cand.cable_count = 1;
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, -1.0f);
    memset(&rep, 0, sizeof(rep));
    assert(m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, 1.0f);
    memset(&rep, 0, sizeof(rep));
    assert(m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    cand.cables[0] = make_cable(false, 0u, 0u, M55_SIG_CV, 0.0f);
    assert(!m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    assert(rep.error == M55_VAL_ERR_DISABLED_CABLE);
    assert(rep.cleanup_required);
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, NAN);
    assert(!m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    assert(rep.error == M55_VAL_ERR_NON_FINITE);
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, INFINITY);
    assert(!m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    assert(rep.error == M55_VAL_ERR_NON_FINITE);
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, -INFINITY);
    assert(!m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    assert(rep.error == M55_VAL_ERR_NON_FINITE);
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, 1.0001f);
    assert(!m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    assert(rep.error == M55_VAL_ERR_AMOUNT_RANGE);
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, -1.0001f);
    assert(!m55_val_patch_validate(&cand, &base, &pol_ok, &rep));
    assert(rep.error == M55_VAL_ERR_AMOUNT_RANGE);
}

static void test_compatibility_registry_and_experimental_toggle(void) {
    m55_patch_t base, cand;
    memset(&base, 0, sizeof(base));
    memset(&cand, 0, sizeof(cand));
    bool found_incompatible = false;
    uint8_t bad_src = 0u, bad_dst = 0u;
    for (unsigned s = 0u; s < 32u && !found_incompatible; ++s)
        for (unsigned d = 0u; d < 32u && !found_incompatible; ++d)
            if (!m55_cable_compatible((uint8_t)s, (uint8_t)d, M55_SIG_CV)) {
                bad_src = (uint8_t)s; bad_dst = (uint8_t)d; found_incompatible = true;
            }
    assert(found_incompatible);
    stub_registry_t reg_empty = { .entries = NULL, .count = 0u, .calls = 0u };
    m55_val_policy_t pol = make_policy(&reg_empty, true, false, 4u);
    m55_val_report_t rep;
    memset(&rep, 0, sizeof(rep));
    cand.cable_count = 1;
    cand.cables[0] = make_cable(true, bad_src, bad_dst, M55_SIG_CV, 0.25f);
    assert(!m55_val_patch_validate(&cand, &base, &pol, &rep));
    assert(rep.error != M55_VAL_OK);
    assert(reg_empty.calls == 0u);
    stub_route_entry_t e_fail = make_entry(0u, 0u, M55_SIG_CV,
                                         M55_VAL_ROUTE_RENDER_VERIFIED, 0u, "x", false);
    e_fail.lookup_ok = false;
    stub_registry_t reg_fail = { .entries = &e_fail, .count = 1u, .calls = 0u };
    m55_val_policy_t pol_fail = make_policy(&reg_fail, true, false, 4u);
    cand.cables[0] = make_cable(true, 0u, 0u, M55_SIG_CV, 0.25f);
    assert(!m55_val_patch_validate(&cand, &base, &pol_fail, &rep));
    assert(rep.error == M55_VAL_ERR_ROUTE_LOOKUP);
    stub_route_entry_t e_unk_state = make_entry(0u, 0u, M55_SIG_CV,
                                                (m55_val_route_state_e)250, 0u, "x", false);
    stub_registry_t reg_unk_st = { .entries = &e_unk_state, .count = 1u, .calls = 0u };
    m55_val_policy_t pol_unk_st = make_policy(&reg_unk_st, false, true, 4u);
    assert(!m55_val_patch_validate(&cand, &base, &pol_unk_st, &rep));
    assert(rep.error != M55_VAL_OK);
    stub_route_entry_t e_flags = make_entry(0u, 0u, M55_SIG_CV,
                                            M55_VAL_ROUTE_RENDER_VERIFIED, 0x80u, "ev-1", false);
    stub_registry_t reg_flg = { .entries = &e_flags, .count = 1u, .calls = 0u };
    m55_val_policy_t pol_flg = make_policy(&reg_flg, false, true, 4u);
    assert(!m55_val_patch_validate(&cand, &base, &pol_flg, &rep));
    assert(rep.error != M55_VAL_OK);
    stub_route_entry_t e_raw = make_entry(0u, 0u, M55_SIG_CV,
                                          M55_VAL_ROUTE_RENDER_VERIFIED, 0u, "ev-1", false);
    e_raw.raw_evidence_no_nul = true;
    stub_registry_t reg_raw = { .entries = &e_raw, .count = 1u, .calls = 0u };
    m55_val_policy_t pol_raw = make_policy(&reg_raw, false, true, 4u);
    assert(!m55_val_patch_validate(&cand, &base, &pol_raw, &rep));
    assert(rep.error != M55_VAL_OK);
    stub_route_entry_t e_exp = make_entry(0u, 0u, M55_SIG_CV,
                                          M55_VAL_ROUTE_EXPERIMENTAL, 0u, "exp-1", false);
    stub_registry_t reg_exp = { .entries = &e_exp, .count = 1u, .calls = 0u };
    m55_val_policy_t pol_exp_off = make_policy(&reg_exp, false, false, 4u);
    m55_val_policy_t pol_exp_on = make_policy(&reg_exp, false, true, 4u);
    assert(!m55_val_patch_validate(&cand, &base, &pol_exp_off, &rep));
    assert(rep.error == M55_VAL_ERR_EXPERIMENTAL_DENIED);
    assert(m55_val_patch_validate(&cand, &base, &pol_exp_on, &rep));
    assert(rep.error == M55_VAL_OK);
}

static void assert_pair_priority(stub_route_entry_t a, stub_route_entry_t b,
                                 m55_val_err_t expected_err, bool strict_mode, bool allow_exp) {
    assert(m55_cable_compatible((uint8_t)a.src, (uint8_t)a.dst, M55_SIG_CV));
    assert(m55_cable_compatible((uint8_t)b.src, (uint8_t)b.dst, M55_SIG_CV));
    m55_patch_t base, cand;
    memset(&base, 0, sizeof(base));
    memset(&cand, 0, sizeof(cand));
    cand.cable_count = 2;
    cand.cables[0] = make_cable(true, (uint8_t)a.src, (uint8_t)a.dst, M55_SIG_CV, 0.2f);
    cand.cables[1] = make_cable(true, (uint8_t)b.src, (uint8_t)b.dst, M55_SIG_CV, 0.2f);
    stub_route_entry_t entries[2] = { a, b };
    stub_registry_t reg = { .entries = entries, .count = 2u, .calls = 0u };
    m55_val_policy_t pol = make_policy(&reg, strict_mode, allow_exp, 4u);
    m55_val_report_t rep;
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_patch_validate(&cand, &base, &pol, &rep));
    assert(rep.error == expected_err);
    cand.cables[0] = make_cable(true, (uint8_t)b.src, (uint8_t)b.dst, M55_SIG_CV, 0.2f);
    cand.cables[1] = make_cable(true, (uint8_t)a.src, (uint8_t)a.dst, M55_SIG_CV, 0.2f);
    memset(&rep, 0, sizeof(rep));
    assert(!m55_val_patch_validate(&cand, &base, &pol, &rep));
    assert(rep.error == expected_err);
}

static void test_global_priority_matrix(void) {
    stub_route_entry_t e_blk = make_entry(0u, 0u, M55_SIG_CV,
                                          M55_VAL_ROUTE_BLOCKED, 0u, "blk-1", false);
    stub_route_entry_t e_fb = make_entry(1u, 2u, M55_SIG_CV,
                                         M55_VAL_ROUTE_RENDER_VERIFIED,
                                         M55_VAL_FLAG_FEEDBACK, "fb-1", false);
    stub_route_entry_t e_gt = make_entry(2u, 4u, M55_SIG_CV,
                                         M55_VAL_ROUTE_RENDER_VERIFIED,
                                         M55_VAL_FLAG_GATE_TRIG, "gt-1", false);
    stub_route_entry_t e_exp = make_entry(3u, 5u, M55_SIG_CV,
                                          M55_VAL_ROUTE_EXPERIMENTAL, 0u, "exp-1", true);
    stub_route_entry_t e_ev = make_entry(4u, 6u, M55_SIG_CV,
                                         M55_VAL_ROUTE_RENDER_VERIFIED, 0u, "", false);
    assert_pair_priority(e_blk, e_fb, M55_VAL_ERR_ROUTE_BLOCKED, true, false);
    assert_pair_priority(e_blk, e_gt, M55_VAL_ERR_ROUTE_BLOCKED, true, false);
    assert_pair_priority(e_blk, e_exp, M55_VAL_ERR_ROUTE_BLOCKED, true, false);
    assert_pair_priority(e_blk, e_ev, M55_VAL_ERR_ROUTE_BLOCKED, true, false);
    assert_pair_priority(e_fb, e_gt, M55_VAL_ERR_FEEDBACK_DENIED, true, false);
    assert_pair_priority(e_fb, e_exp, M55_VAL_ERR_FEEDBACK_DENIED, true, false);
    assert_pair_priority(e_fb, e_ev, M55_VAL_ERR_FEEDBACK_DENIED, true, false);
    assert_pair_priority(e_gt, e_exp, M55_VAL_ERR_GATE_TRIGGER_DENIED, true, false);
    assert_pair_priority(e_gt, e_ev, M55_VAL_ERR_GATE_TRIGGER_DENIED, true, false);
    assert_pair_priority(e_exp, e_ev, M55_VAL_ERR_EXPERIMENTAL_DENIED, false, false);
}

static void test_consistency_queue_full_and_formatter(void) {
    stub_registry_t reg = { .entries = NULL, .count = 0u, .calls = 0u };
    m55_val_policy_t pol = make_policy(&reg, true, false, 4u);
    m55_val_report_t rep;
    memset(&rep, 0, sizeof(rep));
    rep.error = M55_VAL_OK;
    rep.extra_used = 1u;
    rep.extra_remaining = 3u;
    rep.route_mask = M55_VAL_RMASK_FEEDBACK;
    rep.cleanup_required = false;
    assert(!m55_val_report_consistent(&rep, &pol, 0u, 1u));
    assert(!m55_val_can_commit(true, &rep, &pol, 0u, 1u));
    rep.route_mask = M55_VAL_RMASK_NONE;
    rep.cleanup_required = true;
    assert(!m55_val_report_consistent(&rep, &pol, 0u, 1u));
    rep.cleanup_required = false;
    rep.route_mask = 0x80u;
    assert(!m55_val_report_consistent(&rep, &pol, 0u, 1u));
    m55_engine_t engine;
    m55_engine_init(&engine, 44100.0f);
    m55_patch_t base, cand, ui_patch;
    memset(&base, 0, sizeof(base));
    memset(&cand, 0, sizeof(cand));
    memset(&ui_patch, 0, sizeof(ui_patch));
    snprintf(ui_patch.name, sizeof(ui_patch.name), "%s", "ui-keep");
    bool queue_full = false;
    unsigned head_at_full = 0u, tail_at_full = 0u;
    for (int i = 0; i < 32; ++i) {
        snprintf(cand.name, sizeof(cand.name), "q-%d", i);
        memset(&rep, 0, sizeof(rep));
        if (!m55_val_commit_patch(&engine, &cand, &base, &pol, &rep, &ui_patch)) {
            assert(rep.error == M55_VAL_OK);
            head_at_full = atomic_load_explicit(&engine.patch_head, memory_order_acquire);
            tail_at_full = atomic_load_explicit(&engine.patch_tail, memory_order_acquire);
            queue_full = true;
            break;
        }
    }
    assert(queue_full);
    /* Successful commits update ui_patch_out; reset the sentinel immediately
       before the failing queue-full commit whose non-mutation is under test. */
    memset(&ui_patch, 0, sizeof(ui_patch));
    snprintf(ui_patch.name, sizeof(ui_patch.name), "%s", "ui-keep");
    assert(!m55_val_commit_patch(&engine, &cand, &base, &pol, &rep, &ui_patch));
    assert(strcmp(ui_patch.name, "ui-keep") == 0);
    assert(atomic_load_explicit(&engine.patch_head, memory_order_acquire) == head_at_full);
    assert(atomic_load_explicit(&engine.patch_tail, memory_order_acquire) == tail_at_full);
    char buf[128];
    rep.error = M55_VAL_ERR_EXTRA_BUDGET;
    rep.extra_used = 5u;
    rep.extra_remaining = 9u;
    rep.route_mask = 0x03u;
    rep.cleanup_required = false;
    int full_len = m55_val_report_status_line(&rep, buf, sizeof(buf));
    assert(full_len > 0);
    assert(strcmp(buf, "ERR_EXTRA_BUDGET | bud=5/4 rem=9 | rmask=0x03 | cln=0") == 0);
    char small[12];
    int sn = m55_val_report_status_line(&rep, small, sizeof(small));
    assert(sn == full_len);
    assert(strcmp(small, "ERR_EXTRA_B") == 0);
    assert(small[sizeof(small) - 1u] == '\0');
    rep.error = (m55_val_err_t)999;
    assert(m55_val_report_status_line(&rep, buf, sizeof(buf)) > 0);
    assert(strstr(buf, "ERR_UNKNOWN") != NULL);
    char one[1] = { 'Z' };
    assert(m55_val_report_status_line(&rep, one, sizeof(one)) > 0);
    assert(one[0] == '\0');
    assert(m55_val_report_status_line(&rep, NULL, sizeof(buf)) == -1);
    assert(m55_val_report_status_line(&rep, buf, 0u) == -1);
}

int main(void) {
    test_null_and_empty_base();
    test_budget_and_exact_four_extra();
    test_pre_sanitizer_guards_and_amounts();
    test_compatibility_registry_and_experimental_toggle();
    test_global_priority_matrix();
    test_consistency_queue_full_and_formatter();
    puts("ALL M55 VALIDATOR POLICY TESTS PASSED");
    return 0;
}
