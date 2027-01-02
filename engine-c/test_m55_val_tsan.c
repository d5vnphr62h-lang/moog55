#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "m55_val_report.h"

enum { TSAN_TOTAL_PATCHES = 50000u };
typedef enum {
    TSAN_FAIL_NONE = 0, TSAN_FAIL_SEQ_FORMAT, TSAN_FAIL_VALIDATION_REJECTED,
    TSAN_FAIL_UI_MUTATED_ON_FULL, TSAN_FAIL_DUPLICATE_SEQ, TSAN_FAIL_GAP_OR_ORDER,
    TSAN_FAIL_CONSUMER_ABORTED, TSAN_FAIL_QUEUE_NOT_EMPTY
} tsan_fail_reason_t;

typedef struct {
    atomic_bool stop_requested, producer_done, consumer_done;
    atomic_uint fail_reason, fail_seq, expected_seq, last_seen_seq, last_val_err;
    atomic_uint queue_full_retries, accepted_commits, consumed_count, head_at_end, tail_at_end;
} tsan_diag_t;
typedef struct {
    m55_engine_t engine;
    m55_patch_t base;
    m55_val_policy_t policy;
    tsan_diag_t diag;
} tsan_ctx_t;

static void diag_init(tsan_diag_t *d) {
    atomic_init(&d->stop_requested, false); atomic_init(&d->producer_done, false);
    atomic_init(&d->consumer_done, false); atomic_init(&d->fail_reason, TSAN_FAIL_NONE);
    atomic_init(&d->fail_seq, 0u); atomic_init(&d->expected_seq, 1u);
    atomic_init(&d->last_seen_seq, 0u); atomic_init(&d->last_val_err, M55_VAL_OK);
    atomic_init(&d->queue_full_retries, 0u); atomic_init(&d->accepted_commits, 0u);
    atomic_init(&d->consumed_count, 0u); atomic_init(&d->head_at_end, 0u);
    atomic_init(&d->tail_at_end, 0u);
}
static void fail(tsan_diag_t *d, tsan_fail_reason_t why, uint32_t seq,
                 uint32_t expected, uint32_t last, m55_val_err_t err) {
    unsigned none = TSAN_FAIL_NONE;
    if (atomic_compare_exchange_strong_explicit(&d->fail_reason, &none, why,
                                                memory_order_acq_rel, memory_order_acquire)) {
        atomic_store_explicit(&d->fail_seq, seq, memory_order_release);
        atomic_store_explicit(&d->expected_seq, expected, memory_order_release);
        atomic_store_explicit(&d->last_seen_seq, last, memory_order_release);
        atomic_store_explicit(&d->last_val_err, (unsigned)err, memory_order_release);
    }
    atomic_store_explicit(&d->stop_requested, true, memory_order_release);
}
static bool parse_seq(const char *s, size_t cap, uint32_t *out) {
    if (!s || !out || cap < 11u || memcmp(s, "seq-", 4u) != 0) return false;
    uint32_t n = 0u;
    for (size_t i = 4u; i < 10u; ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        n = n * 10u + (uint32_t)(s[i] - '0');
    }
    if (s[10] != '\0') return false;
    *out = n; return true;
}
static bool patch_equal(const m55_patch_t *a, const m55_patch_t *b) {
    if (memcmp(a->name, b->name, sizeof(a->name)) != 0 ||
        a->poly_mode != b->poly_mode || a->octave_shift != b->octave_shift ||
        a->master_gain != b->master_gain || a->lfo_rate_hz != b->lfo_rate_hz ||
        a->noise_mode != b->noise_mode || a->env_attack_s != b->env_attack_s ||
        a->env_decay_s != b->env_decay_s || a->env_sustain != b->env_sustain ||
        a->env_release_s != b->env_release_s || a->vcf_cutoff_hz != b->vcf_cutoff_hz ||
        a->vcf_resonance != b->vcf_resonance || a->vca_exponential != b->vca_exponential ||
        a->vca_base_gain != b->vca_base_gain || a->cable_count != b->cable_count ||
        a->lfo_wave != b->lfo_wave || a->lfo_pitch != b->lfo_pitch ||
        a->lfo_amp != b->lfo_amp || a->glide_s != b->glide_s || a->noise_mix != b->noise_mix) return false;
    for (size_t i = 0; i < 3u; ++i) {
        if (a->vco_wave[i] != b->vco_wave[i] || a->vco_base_hz[i] != b->vco_base_hz[i] ||
            a->vco_fine_cents[i] != b->vco_fine_cents[i] || a->vco_pw[i] != b->vco_pw[i] ||
            a->vco_fm_index[i] != b->vco_fm_index[i] || a->mix[i] != b->mix[i]) return false;
    }
    if (a->cable_count > M55_MAX_CABLES) return false;
    for (size_t i = 0; i < M55_MAX_CABLES; ++i) {
        const m55_cable_t *x = &a->cables[i], *y = &b->cables[i];
        if (x->enabled != y->enabled || x->src != y->src || x->dst != y->dst ||
            x->sig_type != y->sig_type || x->amount != y->amount) return false;
    }
    return true;
}
static bool queue_empty(const m55_engine_t *e, unsigned *h_out, unsigned *t_out) {
    unsigned h = atomic_load_explicit(&e->patch_head, memory_order_acquire);
    unsigned t = atomic_load_explicit(&e->patch_tail, memory_order_acquire);
    if (h_out) *h_out = h;
    if (t_out) *t_out = t;
    return h == t;
}
static void *producer(void *arg) {
    tsan_ctx_t *c = arg; tsan_diag_t *d = &c->diag; m55_patch_t ui = c->base;
    for (uint32_t seq = 1u; seq <= TSAN_TOTAL_PATCHES; ++seq) {
        if (atomic_load_explicit(&d->stop_requested, memory_order_acquire)) break;
        m55_patch_t candidate = c->base; m55_val_report_t report;
        int n = snprintf(candidate.name, sizeof(candidate.name), "seq-%06u", (unsigned)seq);
        if (n != 10) { fail(d, TSAN_FAIL_SEQ_FORMAT, seq, seq, 0u, M55_VAL_OK); break; }
        m55_patch_t before = ui; bool committed = false;
        while (!atomic_load_explicit(&d->stop_requested, memory_order_acquire)) {
            if (m55_val_commit_patch(&c->engine, &candidate, &c->base, &c->policy, &report, &ui)) {
                atomic_fetch_add_explicit(&d->accepted_commits, 1u, memory_order_relaxed);
                committed = true; break;
            }
            if (report.error != M55_VAL_OK) {
                fail(d, TSAN_FAIL_VALIDATION_REJECTED, seq, seq, 0u, report.error); break;
            }
            if (!patch_equal(&ui, &before)) {
                fail(d, TSAN_FAIL_UI_MUTATED_ON_FULL, seq, seq, 0u, report.error); break;
            }
            atomic_fetch_add_explicit(&d->queue_full_retries, 1u, memory_order_relaxed);
            sched_yield();
        }
        if (!committed) break;
    }
    atomic_store_explicit(&d->producer_done, true, memory_order_release);
    return NULL;
}
static void *consumer(void *arg) {
    tsan_ctx_t *c = arg; tsan_diag_t *d = &c->diag;
    float sample = 0.0f; uint32_t expected = 1u, last = 0u, count = 0u;
    for (;;) {
        if (atomic_load_explicit(&d->stop_requested, memory_order_acquire)) break;
        m55_engine_render_f32(&c->engine, &sample, 1u);
        uint32_t seq;
        if (parse_seq(c->engine.current_patch.name, sizeof(c->engine.current_patch.name), &seq)) {
            if (seq == last) { /* Current patch remains active until next dequeue. */ }
            else if (seq == expected) {
                last = seq; ++expected; ++count;
                atomic_store_explicit(&d->last_seen_seq, last, memory_order_release);
                atomic_store_explicit(&d->expected_seq, expected, memory_order_release);
                atomic_store_explicit(&d->consumed_count, count, memory_order_release);
            } else {
                fail(d, seq <= last ? TSAN_FAIL_DUPLICATE_SEQ : TSAN_FAIL_GAP_OR_ORDER,
                     seq, expected, last, M55_VAL_OK); break;
            }
        }
        if (count == TSAN_TOTAL_PATCHES) break;
        if (atomic_load_explicit(&d->producer_done, memory_order_acquire) &&
            queue_empty(&c->engine, NULL, NULL)) {
            fail(d, TSAN_FAIL_CONSUMER_ABORTED, 0u, expected, last, M55_VAL_OK); break;
        }
        sched_yield();
    }
    atomic_store_explicit(&d->consumer_done, true, memory_order_release);
    return NULL;
}
int main(void) {
    tsan_ctx_t c; memset(&c, 0, sizeof(c)); diag_init(&c.diag);
    m55_engine_init(&c.engine, 44100.0f);
    c.policy.strict_mode = true; c.policy.allow_experimental = false;
    c.policy.max_extra_budget = 4u; c.policy.lookup = NULL; c.policy.lookup_ctx = NULL;
    pthread_t p, q;
    if (pthread_create(&p, NULL, producer, &c) != 0) return 2;
    if (pthread_create(&q, NULL, consumer, &c) != 0) {
        atomic_store_explicit(&c.diag.stop_requested, true, memory_order_release);
        (void)pthread_join(p, NULL); return 2;
    }
    (void)pthread_join(p, NULL); (void)pthread_join(q, NULL);
    unsigned head = 0u, tail = 0u; bool empty = queue_empty(&c.engine, &head, &tail);
    atomic_store_explicit(&c.diag.head_at_end, head, memory_order_release);
    atomic_store_explicit(&c.diag.tail_at_end, tail, memory_order_release);
    unsigned reason = atomic_load_explicit(&c.diag.fail_reason, memory_order_acquire);
    bool pd = atomic_load_explicit(&c.diag.producer_done, memory_order_acquire);
    bool cd = atomic_load_explicit(&c.diag.consumer_done, memory_order_acquire);
    unsigned accepted = atomic_load_explicit(&c.diag.accepted_commits, memory_order_acquire);
    unsigned consumed = atomic_load_explicit(&c.diag.consumed_count, memory_order_acquire);
    if (reason == TSAN_FAIL_NONE && !empty) reason = TSAN_FAIL_QUEUE_NOT_EMPTY;
    if (reason != TSAN_FAIL_NONE || !pd || !cd || !empty ||
        accepted != TSAN_TOTAL_PATCHES || consumed != TSAN_TOTAL_PATCHES) {
        fprintf(stderr, "TSAN SPSC FAIL reason=%u producer_done=%u consumer_done=%u accepted=%u consumed=%u retries=%u fail_seq=%u expected=%u last=%u val_err=%u head=%u tail=%u empty=%u\n",
            reason, pd, cd, accepted, consumed,
            atomic_load_explicit(&c.diag.queue_full_retries, memory_order_acquire),
            atomic_load_explicit(&c.diag.fail_seq, memory_order_acquire),
            atomic_load_explicit(&c.diag.expected_seq, memory_order_acquire),
            atomic_load_explicit(&c.diag.last_seen_seq, memory_order_acquire),
            atomic_load_explicit(&c.diag.last_val_err, memory_order_acquire), head, tail, empty);
        return 1;
    }
    printf("TSAN SPSC OK accepted=%u consumed=%u retries=%u head=%u tail=%u\n",
           accepted, consumed,
           atomic_load_explicit(&c.diag.queue_full_retries, memory_order_acquire), head, tail);
    return 0;
}
