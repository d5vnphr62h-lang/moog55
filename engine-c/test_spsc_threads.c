#include "m55_dsp.h"
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>

#define ITERATIONS 50000u

typedef struct {
    m55_engine_t *engine;
    atomic_bool producer_done;
    unsigned events_sent;
    unsigned patches_sent;
} test_ctx_t;

static void *producer_main(void *arg) {
    test_ctx_t *ctx = (test_ctx_t *)arg;
    m55_patch_t patch = ctx->engine->current_patch;
    for (unsigned i = 0; i < ITERATIONS; ++i) {
        m55_event_t ev = { .type = (i & 1u) ? M55_EVT_NOTE_ON : M55_EVT_NOTE_OFF,
                           .note = (uint8_t)(48u + (i % 36u)),
                           .velocity = (uint8_t)(1u + (i % 127u)) };
        while (!m55_engine_push_event(ctx->engine, ev)) sched_yield();
        ++ctx->events_sent;
        patch.master_gain = (i & 1u) ? 0.6f : 0.7f;
        while (!m55_engine_try_set_patch(ctx->engine, &patch)) sched_yield();
        ++ctx->patches_sent;
    }
    atomic_store_explicit(&ctx->producer_done, true, memory_order_release);
    return NULL;
}

int main(void) {
    m55_engine_t engine;
    m55_engine_init(&engine, 48000.0f);
    test_ctx_t ctx = { .engine = &engine, .events_sent = 0u, .patches_sent = 0u };
    atomic_init(&ctx.producer_done, false);
    pthread_t producer;
    if (pthread_create(&producer, NULL, producer_main, &ctx) != 0) return 2;

    float output[64];
    while (!atomic_load_explicit(&ctx.producer_done, memory_order_acquire) ||
           atomic_load_explicit(&engine.evt_head, memory_order_acquire) !=
               atomic_load_explicit(&engine.evt_tail, memory_order_acquire) ||
           atomic_load_explicit(&engine.patch_head, memory_order_acquire) !=
               atomic_load_explicit(&engine.patch_tail, memory_order_acquire)) {
        m55_engine_render_f32(&engine, output, 64u);
    }
    if (pthread_join(producer, NULL) != 0) return 3;
    if (ctx.events_sent != ITERATIONS || ctx.patches_sent != ITERATIONS) return 4;
    puts("PASS: SPSC producer/renderer stress test (50000 events + 50000 patches)");
    return 0;
}
