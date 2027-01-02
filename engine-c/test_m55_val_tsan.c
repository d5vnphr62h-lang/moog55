#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "m55_val_report.h"

enum {
    TSAN_TOTAL_PATCHES = 50000u,
    TSAN_RENDER_FRAMES = 1
};

typedef enum tsan_fail_reason_e {
    TSAN_FAIL_NONE = 0,
    TSAN_FAIL_SEQ_FORMAT,
    TSAN_FAIL_VAL_ERR_ON_FULL,
    TSAN_FAIL_UI_MUTATED_ON_FULL,
    TSAN_FAIL_DUPLICATE_SEQ,
    TSAN_FAIL_GAP_OR_ORDER,
    TSAN_FAIL_CONSUMER_ABORTED,
    TSAN_FAIL_QUEUE_NOT_EMPTY
} tsan_fail_reason_e;

typedef struct tsan_diag_s {
    atomic_bool        stop_requested;
    atomic_bool        producer_done;
    atomic_bool        consumer_done;
    atomic_uint        fail_reason;
    atomic_uint        fail_seq;
    atomic_uint        expected_seq;
    atomic_uint        last_seen_seq;
    atomic_uint        last_val_err;
    atomic_uint        queue_full_retries;
    atomic_uint        accepted_commits;
    atomic_uint        consumed_count;
    atomic_uint        head_at_end;
    atomic_uint        tail_at_end;
} tsan_diag_t;

typedef struct tsan_ctx_s {
    m55_engine_t       engine;
    m55_patch_t        base;
    m55_val_policy_t   policy;
    tsan_diag_t        diag;
} tsan_ctx_t;

static void record_failure(tsan_diag_t *d,
                           tsan_fail_reason_e reason,
                           uint32_t seq,
                           uint32_t expected,
                           uint32_t last_seen,
                           m55_val_err_t val_err) {
    unsigned expected_none = TSAN_FAIL_NONE;
    if (atomic_compare_exchange_strong_explicit(
            &d->fail_reason, &expected_none, (unsigned)reason,
            memory_order_acq_rel, memory_order_acquire)) {
        atomic_store_explicit(&d->fail_seq, seq, memory_order_release);
        atomic_store_explicit(&d->expected_seq, expected, memory_order_release);
        atomic_store_explicit(&d->last_seen_seq, last_seen, memory_order_release);
        atomic_store_explicit(&d->last_val_err, (unsigned)val_err, memory_order_release);
    }
    atomic_store_explicit(&d->stop_requested, true, memory_order_release);
}

static bool stub_lookup_verified(void *ctx,
                                 unsigned src,
                                 unsigned dst,
                                 unsigned sig_type,
                                 m55_val_route_info_t *out_info) {
    (void)ctx;
    (void)src;
    (void)dst;
    (void)sig_type;
    if (!out_info) return false;
    memset(out_info, 0, sizeof(*out_info));
    out_info->state = M55_VAL_ROUTE_RENDER_VERIFIED;
    out_info->flags_mask = 0u;
    out_info->ext_dsp_c_diff = false;
    /* Pas aan op de exacte bounded-array-capaciteit in de definitieve m55_val_report.h. */
    snprintf(out_info->evidence_id, sizeof(out_info->evidence_id), "%s", "tsan-h3-v1");
    return true;
}

static bool parse_seq_name(const char *name, size_t cap, uint32_t *out_seq) {
    if (!name || !out_seq || cap < 11u) return false;
    if (strncmp(name, "seq-", 4u) != 0) return false;

    uint32_t val = 0u;
    for (size_t i = 4u; i < 10u; ++i) {
        char ch = name[i];
        if (ch < '0' || ch > '9') return false;
        val = val * 10u + (uint32_t)(ch - '0');
    }
    if (name[10] != '\0') return false;
    *out_seq = val;
    return true;
}

static bool cable_fields_equal(const m55_cable_t *a, const m55_cable_t *b) {
    return a->enabled == b->enabled &&
           a->src == b->src &&
           a->dst == b->dst &&
           a->sig_type == b->sig_type &&
           a->amount == b->amount;
}

static bool ui_patch_matches_expected(const m55_patch_t *actual, const m55_patch_t *expected) {
    if (actual->cable_count != expected->cable_count) return false;
    if (strncmp(actual->name, expected->name, sizeof(actual->name)) != 0) return false;
    size_t count = (size_t)expected->cable_count;
    if (count > M55_MAX_CABLES) return false;
    for (size_t i = 0; i < count; ++i) {
        if (!cable_fields_equal(&actual->cables[i], &expected->cables[i])) return false;
    }
    return true;
}

static bool queue_is_empty_atomic(const m55_engine_t *engine,
                                  unsigned *out_head,
                                  unsigned *out_tail) {
    unsigned h = atomic_load_explicit(&engine->patch_head, memory_order_acquire);
    unsigned t = atomic_load_explicit(&engine->patch_tail, memory_order_acquire);
    if (out_head) *out_head = h;
    if (out_tail) *out_tail = t;
    return h == t;
}

static void *producer_thread(void *arg) {
    tsan_ctx_t *ctx = (tsan_ctx_t *)arg;
    tsan_diag_t *d = &ctx->diag;
    m55_patch_t ui_patch = ctx->base;

    for (uint32_t seq = 1u; seq <= TSAN_TOTAL_PATCHES; ++seq) {
        if (atomic_load_explicit(&d->stop_requested, memory_order_acquire)) {
            break;
        }

        m55_patch_t cand = ctx->base;
        m55_val_report_t rep;
        memset(&rep, 0, sizeof(rep));

        int written = snprintf(cand.name, sizeof(cand.name), "seq-%06u", (unsigned)seq);
        if (written < 0 || (size_t)written >= sizeof(cand.name)) {
            record_failure(d, TSAN_FAIL_SEQ_FORMAT, seq, seq, 0u, M55_VAL_OK);
            break;
        }

        m55_patch_t ui_snapshot_before = ui_patch;
        bool committed = false;

        while (!atomic_load_explicit(&d->stop_requested, memory_order_acquire)) {
            if (m55_val_commit_patch(&ctx->engine, &cand, &ctx->base,
                                     &ctx->policy, &rep, &ui_patch)) {
                atomic_fetch_add_explicit(&d->accepted_commits, 1u, memory_order_release);
                committed = true;
                break;
            }

            /* Gescheiden afhandeling: queue-full (validatie OK) vs. validatiefout. */
            if (rep.error != M55_VAL_OK) {
                record_failure(d, TSAN_FAIL_VAL_ERR_ON_FULL, seq, seq, 0u, rep.error);
                break;
            }
            if (!ui_patch_matches_expected(&ui_patch, &ui_snapshot_before)) {
                record_failure(d, TSAN_FAIL_UI_MUTATED_ON_FULL, seq, seq, 0u, rep.error);
                break;
            }
            atomic_fetch_add_explicit(&d->queue_full_retries, 1u, memory_order_release);
            sched_yield();
        }

        if (!committed) {
            break;
        }
    }

    atomic_store_explicit(&d->producer_done, true, memory_order_release);
    return NULL;
}

static void *consumer_thread(void *arg) {
    tsan_ctx_t *ctx = (tsan_ctx_t *)arg;
    tsan_diag_t *d = &ctx->diag;
    float sample = 0.0f;
    uint32_t expected_seq = 1u;
    uint32_t last_seen_seq = 0u;
    uint32_t consumed = 0u;

    for (;;) {
        if (atomic_load_explicit(&d->stop_requested, memory_order_acquire)) {
            break;
        }

        /* Maximaal 1 patch per frame: exact 1 frame per stap drainen voor FIFO-bewijs. */
        m55_engine_render_f32(&ctx->engine, &sample, TSAN_RENDER_FRAMES);
        (void)sample;

        uint32_t seq = 0u;
        if (parse_seq_name(ctx->engine.current_patch.name,
                           sizeof(ctx->engine.current_patch.name), &seq)) {
            if (seq == last_seen_seq) {
                /* Zelfde patch nog actief op dit frame. */
            } else if (seq == expected_seq) {
                last_seen_seq = seq;
                expected_seq++;
                consumed++;
                atomic_store_explicit(&d->last_seen_seq, last_seen_seq, memory_order_release);
                atomic_store_explicit(&d->expected_seq, expected_seq, memory_order_release);
                atomic_store_explicit(&d->consumed_count, consumed, memory_order_release);
            } else if (seq <= last_seen_seq) {
                record_failure(d, TSAN_FAIL_DUPLICATE_SEQ, seq, expected_seq,
                               last_seen_seq, M55_VAL_OK);
                break;
            } else {
                record_failure(d, TSAN_FAIL_GAP_OR_ORDER, seq, expected_seq,
                               last_seen_seq, M55_VAL_OK);
                break;
            }
        }

        if (consumed == TSAN_TOTAL_PATCHES) {
            break;
        }

        if (atomic_load_explicit(&d->producer_done, memory_order_acquire) &&
            queue_is_empty_atomic(&ctx->engine, NULL, NULL)) {
            /* Producer is klaar en queue is leeg, maar nog niet alle patches gezien. */
            record_failure(d, TSAN_FAIL_CONSUMER_ABORTED, 0u, expected_seq,
                           last_seen_seq, M55_VAL_OK);
            break;
        }

        sched_yield();
    }

    atomic_store_explicit(&d->consumer_done, true, memory_order_release);
    return NULL;
}

int main(void) {
    tsan_ctx_t ctx;
    memset(&ctx, 0, sizeof(ctx));

    atomic_init(&ctx.diag.stop_requested, false);
    atomic_init(&ctx.diag.producer_done, false);
    atomic_init(&ctx.diag.consumer_done, false);
    atomic_init(&ctx.diag.fail_reason, TSAN_FAIL_NONE);

    m55_engine_init(&ctx.engine, 44100.0f);

    ctx.policy.strict_mode = true;
    ctx.policy.allow_experimental = false;
    ctx.policy.max_extra_budget = 4u;
    ctx.policy.lookup = stub_lookup_verified;
    ctx.policy.lookup_ctx = NULL;

    pthread_t prod, cons;
    assert(pthread_create(&prod, NULL, producer_thread, &ctx) == 0);
    assert(pthread_create(&cons, NULL, consumer_thread, &ctx) == 0);
    assert(pthread_join(prod, NULL) == 0);
    assert(pthread_join(cons, NULL) == 0);

    unsigned head = 0u, tail = 0u;
    bool empty = queue_is_empty_atomic(&ctx.engine, &head, &tail);
    atomic_store_explicit(&ctx.diag.head_at_end, head, memory_order_release);
    atomic_store_explicit(&ctx.diag.tail_at_end, tail, memory_order_release);

    unsigned reason = atomic_load_explicit(&ctx.diag.fail_reason, memory_order_acquire);
    unsigned accepted = atomic_load_explicit(&ctx.diag.accepted_commits, memory_order_acquire);
    unsigned consumed = atomic_load_explicit(&ctx.diag.consumed_count, memory_order_acquire);
    unsigned retries = atomic_load_explicit(&ctx.diag.queue_full_retries, memory_order_acquire);

    if (reason != TSAN_FAIL_NONE || !empty ||
        accepted != TSAN_TOTAL_PATCHES || consumed != TSAN_TOTAL_PATCHES) {
        fprintf(stderr,
                "TSAN SPSC FAIL: reason=%u accepted=%u consumed=%u retries=%u "
                "fail_seq=%u expected=%u last_seen=%u val_err=%u head=%u tail=%u empty=%d\n",
                reason,
                accepted,
                consumed,
                retries,
                atomic_load_explicit(&ctx.diag.fail_seq, memory_order_acquire),
                atomic_load_explicit(&ctx.diag.expected_seq, memory_order_acquire),
                atomic_load_explicit(&ctx.diag.last_seen_seq, memory_order_acquire),
                atomic_load_explicit(&ctx.diag.last_val_err, memory_order_acquire),
                head,
                tail,
                empty ? 1 : 0);
        return 1;
    }

    printf("TSAN SPSC OK: accepted=%u consumed=%u retries=%u head=%u tail=%u\n",
           accepted, consumed, retries, head, tail);
    return 0;
}
