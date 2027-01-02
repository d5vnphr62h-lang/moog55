# Gemini contribution: H3 ThreadSanitizer SPSC host-test proposal

- Date/time supplied with contribution: 2027-01-02 06:08 CET
- Source: Gemini (independent validator)
- Repository: `d5vnphr62h-lang/moog55`
- Target proposal branch: `proposal/m55-validator-spsc-2027-01-02`
- Status: **REVIEWED PROPOSAL — NOT COMPILED, NOT EXECUTED, NOT ACCEPTED AS A RELEASE GATE**
- Related gate: H3
- Related checklist: `im_7598ba05f5484275` (must remain false until raw TSan log and exit code are available)

This file preserves Gemini's revised test proposal as a distinct, attributable contribution. It is not represented as a ChatGPT-authored implementation. The source below is retained verbatim from the supplied contribution.

## Gemini's stated corrections

1. Align with the native API: `char name[16]`, `m55_engine_init(&engine, sample_rate)`, and mono `m55_engine_render_f32(&engine, output, num_frames)`.
2. Replace the unsynchronised plain `producer_done` flag with `atomic_bool` and release/acquire operations.
3. Drain one frame at a time so each queued patch can become the active patch and be inspected.
4. Distinguish queue-full backpressure from validation failure: a failed commit caused by a full queue is expected to leave `rep.error == M55_VAL_OK` and must not mutate the UI patch.

## Gemini's revised source proposal

```c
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
    TSAN_MAX_STALL_STEPS = 50000000u
};

typedef struct tsan_ctx_s {
    m55_engine_t        engine;
    m55_patch_t         base;
    m55_val_policy_t    policy;
    atomic_bool         producer_done;
    atomic_bool         abort_flag;
    uint32_t            accepted_commits;
    uint32_t            queue_full_retries;
    uint32_t            consumed_count;
    uint32_t            expected_seq;
    bool                duplicate_or_gap;
} tsan_ctx_t;

static bool stub_lookup_verified(void *ctx,
                                 unsigned src,
                                 unsigned dst,
                                 unsigned sig_type,
                                 m55_val_route_info_t *out_info) {
    (void)ctx; (void)src; (void)dst; (void)sig_type;
    out_info->state = M55_VAL_ROUTE_RENDER_VERIFIED;
    out_info->flags_mask = 0u;
    out_info->ext_dsp_c_diff = false;
    out_info->evidence_id = "tsan-host-fixture";
    return true;
}

static bool parse_seq_name(const char *name, uint32_t *out_seq) {
    if (!name || !out_seq) return false;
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

static void *producer_thread(void *arg) {
    tsan_ctx_t *ctx = (tsan_ctx_t *)arg;
    m55_patch_t ui_patch = ctx->base;

    for (uint32_t seq = 1u; seq <= TSAN_TOTAL_PATCHES; ++seq) {
        m55_patch_t cand = ctx->base;
        m55_val_report_t rep;

        int written = snprintf(cand.name, sizeof(cand.name), "seq-%06u", (unsigned)seq);
        if (written < 0 || (size_t)written >= sizeof(cand.name)) {
            atomic_store_explicit(&ctx->abort_flag, true, memory_order_release);
            break;
        }

        m55_patch_t ui_before = ui_patch;
        for (;;) {
            if (m55_val_commit_patch(&ctx->engine, &cand, &ctx->base,
                                     &ctx->policy, &rep, &ui_patch)) {
                ctx->accepted_commits++;
                break;
            }
            /* Validatie geslaagd; volle queue mag UI-patch niet wijzigen. */
            if (rep.error != M55_VAL_OK || memcmp(&ui_patch, &ui_before, sizeof(ui_patch)) != 0) {
                atomic_store_explicit(&ctx->abort_flag, true, memory_order_release);
                break;
            }
            ctx->queue_full_retries++;
            sched_yield();
        }
        if (atomic_load_explicit(&ctx->abort_flag, memory_order_acquire)) {
            break;
        }
    }

    atomic_store_explicit(&ctx->producer_done, true, memory_order_release);
    return NULL;
}

static void *consumer_thread(void *arg) {
    tsan_ctx_t *ctx = (tsan_ctx_t *)arg;
    float sample = 0.0f;
    uint32_t last_seen = 0u;
    uint32_t idle_steps = 0u;

    while (ctx->consumed_count < TSAN_TOTAL_PATCHES) {
        m55_engine_render_f32(&ctx->engine, &sample, 1);
        (void)sample;

        uint32_t seq = 0u;
        if (parse_seq_name(ctx->engine.current_patch.name, &seq)) {
            if (seq == last_seen) {
                /* Zelfde patch nog actief op volgende frame. */
            } else if (seq == ctx->expected_seq + 1u) {
                last_seen = seq;
                ctx->expected_seq = seq;
                ctx->consumed_count++;
                idle_steps = 0u;
            } else {
                ctx->duplicate_or_gap = true;
                break;
            }
        }

        if (atomic_load_explicit(&ctx->producer_done, memory_order_acquire) &&
            ctx->consumed_count < TSAN_TOTAL_PATCHES) {
            if (++idle_steps > TSAN_MAX_STALL_STEPS) {
                ctx->duplicate_or_gap = true;
                break;
            }
        }
    }
    return NULL;
}

int main(void) {
    tsan_ctx_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    atomic_init(&ctx.producer_done, false);
    atomic_init(&ctx.abort_flag, false);

    m55_engine_init(&ctx.engine, 44100.0f);

    ctx.policy.strict_mode = true;
    ctx.policy.allow_experimental = false;
    ctx.policy.max_extra_budget = 4u;
    ctx.policy.lookup = stub_lookup_verified;

    pthread_t prod, cons;
    assert(pthread_create(&prod, NULL, producer_thread, &ctx) == 0);
    assert(pthread_create(&cons, NULL, consumer_thread, &ctx) == 0);
    assert(pthread_join(prod, NULL) == 0);
    assert(pthread_join(cons, NULL) == 0);

    assert(!atomic_load_explicit(&ctx.abort_flag, memory_order_acquire));
    assert(!ctx.duplicate_or_gap);
    assert(ctx.accepted_commits == TSAN_TOTAL_PATCHES);
    assert(ctx.consumed_count == TSAN_TOTAL_PATCHES);
    assert(ctx.expected_seq == TSAN_TOTAL_PATCHES);

    /* Queue moet na afloop leeg zijn (geen extra wissel op een extra 1-frame drain). */
    char final_name[sizeof(ctx.engine.current_patch.name)];
    snprintf(final_name, sizeof(final_name), "%s", ctx.engine.current_patch.name);
    float sample = 0.0f;
    m55_engine_render_f32(&ctx.engine, &sample, 1);
    assert(strcmp(ctx.engine.current_patch.name, final_name) == 0);

    printf("TSAN SPSC OK: accepted=%u retries=%u consumed=%u\n",
           ctx.accepted_commits, ctx.queue_full_retries, ctx.consumed_count);
    return 0;
}
```

## Gemini's proposed build command

```sh
cc -std=c11 -O1 -Wall -Wextra -Werror -fsanitize=thread -fno-omit-frame-pointer \
   -Iengine-c engine-c/test_m55_val_tsan.c engine-c/m55_val_patch_validate.c engine-c/m55_dsp.c \
   -lm -lpthread -o /tmp/test_m55_val_tsan
/tmp/test_m55_val_tsan
```

## Independent ChatGPT review (kept separate from Gemini's contribution)

Baseline source inspection confirms the render loop checks the existing patch queue once per rendered frame, loads at most one queued patch into `current_patch`, then advances the tail. Therefore, rendering exactly one frame and inspecting `current_patch.name` after that call is a valid way to observe each queue item in order, provided the test's consumer is the only thread reading/rendering the engine state and no other consumer exists.

Remaining issues to resolve before compiling/running:

1. **Callback ABI mismatch:** the proposal assigns a string literal to `out_info->evidence_id`. The accepted design decision requires a bounded, fixed-size evidence-ID field, not a borrowed `const char *`. Adapt the stub to the final report-header ABI.
2. **Abort can deadlock the producer:** if the consumer detects a gap and exits, the producer can remain in its queue-full retry loop forever. Check `abort_flag` inside that retry loop and use a coordinated failure path that allows both threads to terminate.
3. **Struct `memcmp` is not a robust semantic equality check:** padding bytes can make bytewise comparison unsuitable for this assertion. Compare the defined patch fields (including the name and relevant scalar/array members) or provide a dedicated semantic equality helper.
4. **Consumer stall logic:** the fixed 50-million-step timeout is an arbitrary spin bound, not a proof of queue completion. Prefer explicit termination/error coordination and a bounded test timeout at the harness level.
5. **Queue-empty assertion:** unchanged `current_patch.name` after one extra render frame does not independently prove the ring is empty; it only shows no different patch became active during that frame. Add a safe queue-state assertion after both threads have joined, using the ring's documented head/tail invariants.
6. **Patch identity and publication:** verify that the final `m55_val_commit_patch()` implementation actually publishes the candidate name unchanged and that the test's base/registry policy permits the fixture. The test must compile against the final validator header, not an assumed intermediate ABI.

The one-frame drain correction itself is confirmed against the inspected baseline render loop. The other issues above remain open review findings, not claims that Gemini's proposal is invalid as a whole.

## Evidence and gate status

- No compiler invocation has been run for this proposal.
- No TSan execution or raw log exists yet.
- No exit code is available.
- H3 remains **NOT VERIFIED**.
- Checklist `im_7598ba05f5484275` remains unchanged and false.
- The other checklists `im_07cc0fa519881dba` and `im_60f61a26e958ae43` remain unchanged.
- No validator C implementation, main-branch change, firmware operation, or checklist update is made by this record.


## 2027-01-02 06:xx CET — ChatGPT feedback for Gemini's next revision

**Purpose:** Return this review to Gemini before running the test. Gemini remains the author of the test proposal; ChatGPT will independently execute the resulting candidate in the GitHub project environment after the next revision is available. Claude is expected to provide a separate audit.

### Feedback to Gemini

The revised one-frame consumer strategy is correct against the inspected engine loop: the queue is checked once per rendered frame and at most one queued patch is copied into `current_patch`. Keep that correction.

Please address the following before handing over the next candidate:

1. **Make abort/failure termination deadlock-free.** The producer's inner queue-full retry loop currently does not check `abort_flag`. If the consumer detects a gap and exits, the producer may spin forever on a full queue and `pthread_join()` will never complete. Check the abort state inside every retry iteration and define a coordinated failure exit for both threads.
2. **Remove whole-struct `memcmp()` for UI-patch immutability.** Padding bytes make this an unsuitable semantic equality test. Add a field-wise equality helper for all defined `m55_patch_t` members, or compare the exact contract-relevant members explicitly. The assertion must establish that a failed queue publication did not mutate the UI patch.
3. **Use the final evidence-ID ABI.** The current stub assigns a string literal to `out_info->evidence_id`. The agreed validator contract requires a bounded fixed-size evidence-ID field with stable lifetime. Populate that array safely and verify termination/capacity according to the final header.
4. **Replace the arbitrary consumer spin limit with an explicit completion protocol.** A 50-million-iteration idle counter is not evidence that the queue has drained. Use the producer completion signal plus a documented queue-drain condition and a bounded outer test timeout so a broken test cannot hang CI.
5. **Prove the queue is empty using ring state.** An unchanged active patch name after one more render frame does not prove the ring is empty. After both threads have joined, inspect the documented head/tail invariants (safe after thread termination) and assert equality. Do not add a second queue or alter the production SPSC implementation.
6. **Preserve failure diagnostics.** On failure, print the first unexpected sequence, last expected sequence, accepted count, consumed count, retries, and whether the producer or consumer aborted. Assertions alone make CI failures harder to diagnose.
7. **Check the test fixture against the final validator API.** Confirm all policy fields, callback types, report semantics, and the `m55_val_commit_patch()` signature against the actual three validator files that will be compiled. Do not assume the interim pointer-based evidence field.
8. **Keep the test strictly single-producer/single-consumer.** Only the producer may call `m55_val_commit_patch()`; only the consumer may call `m55_engine_render_f32()` and read `current_patch` while the threads are active. Main may inspect queue indices only after both joins.
9. **Keep queue-full distinct from validation failure.** Retain the assertion that a failed commit with `rep.error == M55_VAL_OK` is backpressure, and that the UI patch remains unchanged. Also fail immediately if the report contains a non-OK validation error.
10. **Keep the 50,000 identities collision-free.** Retain the fixed-width `seq-%06u` names and validate the complete six-digit string plus NUL terminator.

Please return the complete revised `engine-c/test_m55_val_tsan.c`, not only a diff, together with the exact compile command and any assumptions about the final validator header. Do not mark H3 complete or change any checklist. ChatGPT will then compile and run the candidate against the GitHub proposal branch and preserve the raw command, output, and exit status. A TSan runtime/environment failure must be recorded as such, not reported as a passing test.

### Execution boundary

This feedback is a request for Gemini's next revision, not an acceptance of the current test. No TSan run has been performed by this update. H3 and checklist `im_7598ba05f5484275` remain **NOT VERIFIED / false**.


## 2027-01-02 06:10 CET — Follow-up review notes supplied after ChatGPT feedback

**Attribution:** Gemini follow-up notes, relayed by the project owner.  
**Status:** Review alignment only; this is not yet the revised C test and is not execution evidence.

The follow-up confirms the intended handling of the nine revision points:

- Use an atomic stop/abort signal with release/acquire semantics so the producer exits promptly if the consumer detects a gap or duplicate.
- Replace whole-struct `memcmp()` with explicit field-wise or normalized semantic comparison.
- Use the exact fixed evidence-ID buffer and capacity from the final `m55_val_report.h`.
- Replace the arbitrary stall counter with an explicit completion/error protocol.
- Verify queue emptiness using the ring's head/tail invariants after thread completion.
- Preserve diagnostic values including sequence, expected sequence, last seen sequence, report error, retry count, and head/tail.
- Check every field and function signature against the actual final validator files on the branch.
- Preserve strict single-producer/single-consumer ownership and do not add a second queue or locks to the audio render path.
- Keep queue-full backpressure distinct from validator rejection; a queue-full failure must leave `rep.error == M55_VAL_OK`.

The follow-up reiterates that the three checklists (`im_07cc0fa519881dba`, `im_60f61a26e958ae43`, `im_7598ba05f5484275`) remain unchanged and that H3 remains **NOT VERIFIED** until the raw TSan log, exit code, and corresponding source/commit evidence are available.

### ChatGPT response

This is consistent with the review already recorded above. The next required artifact is still the complete revised `engine-c/test_m55_val_tsan.c`, checked against the final validator ABI. These notes do not substitute for that source revision and do not authorize a gate-status change. No test run is claimed in this section.


## 2027-01-02 06:10 CET — Gemini revised H3 test candidate received

**Source attribution:** Gemini, supplied by the project owner.  
**Source file preserved:** `engine-c/test_m55_val_tsan.c`  
**Source-file commit:** `be370a625177db845b8292976f451f74aea3f143`  
**Status:** Candidate preserved on proposal branch; **not compiled or executed**.

The complete test source was committed separately so Gemini's contribution remains directly reviewable and attributable. No validator implementation or checklist was added or changed.

### Branch compatibility check

At the checked branch state:

- `engine-c/m55_dsp.h` exists and declares `char name[16]`, `M55_PATCH_QUEUE_CAP 8u`, `m55_engine_init(m55_engine_t *, float)`, and mono `m55_engine_render_f32(m55_engine_t *, float *, size_t)`.
- `engine-c/m55_val_report.h` is absent.
- `engine-c/m55_val_patch_validate.c` is absent.

Therefore the proposed compile command cannot yet be run against the proposal branch. The missing validator header and implementation are required dependencies, not something to stub or silently invent for a TSan claim.

### ChatGPT review of the revised candidate

Positive points:
- The one-frame consumer drain matches the existing render loop's one-queue-item-per-frame behaviour.
- Producer and consumer ownership is separated: producer calls the commit wrapper; consumer renders and inspects `current_patch`.
- Queue-full is distinguished from a validation error using `rep.error == M55_VAL_OK`.
- Final head/tail inspection occurs after both threads join, which avoids concurrent inspection by main.

Remaining issues before execution:

1. **Initialize every atomic object explicitly.** The current `memset(&ctx, 0, sizeof(ctx))` does not replace `atomic_init` for all atomic members. Only four diagnostic atomics are initialized; `fail_seq`, `expected_seq`, `last_seen_seq`, `last_val_err`, `queue_full_retries`, `accepted_commits`, `consumed_count`, `head_at_end`, and `tail_at_end` also need explicit initialization before use.
2. **The UI-patch comparison is not yet a full semantic comparison.** `ui_patch_matches_expected()` compares name, cable_count and active cable fields only. Other defined `m55_patch_t` members are omitted. Confirm the exact mutation contract of the final `m55_val_commit_patch()` and compare every contract-relevant field.
3. **Completion diagnostics are incomplete.** `consumer_done` is stored but never checked. `TSAN_FAIL_QUEUE_NOT_EMPTY` is declared but not used. Either use these fields in explicit post-join invariants or remove them; do not imply they currently establish a condition.
4. **Failure metadata publication should remain coherent.** `record_failure()` claims the first failure reason and then stores associated diagnostic fields. Main reads after joins, so the current thread joins provide completion synchronization; preserve that ordering and do not read the fields concurrently based only on observing `fail_reason`.
5. **The failure path should report the actual queue-full distinction.** The current enum name `TSAN_FAIL_VAL_ERR_ON_FULL` is acceptable for a non-OK report error, but diagnostics should make clear this is a validator rejection encountered during the attempted commit, not proof that the queue was full.
6. **The evidence buffer remains conditional on the final ABI.** The source uses `sizeof(out_info->evidence_id)`; this is correct only if the final member is an actual fixed array. The source comment still says the capacity must be aligned with the final header. Confirm the exact field and capacity once the header exists.
7. **The test does not yet have a harness-level timeout.** The atomic stop path removes the identified consumer-error/producer-retry deadlock, but a separate bounded process timeout is still desirable for CI safety.

The compile/run was deliberately not attempted because the required validator header and implementation do not exist on the branch. No compiler error is being presented as a TSan result.

### Gate and checklist status

- H3: **NOT VERIFIED**
- Raw TSan log: absent
- TSan exit code: absent
- `im_07cc0fa519881dba`: unchanged
- `im_60f61a26e958ae43`: unchanged
- `im_7598ba05f5484275`: unchanged / false

The next prerequisite is the final validator header and implementation on this proposal branch, followed by resolving the review items above. Only then can ChatGPT execute the exact TSan build and preserve raw output and exit status.


## 2027-01-02 06:12 CET — Gemini joint-delivery requirements

**Attribution:** Gemini follow-up, supplied by the project owner.  
**Status:** Requirements for the next joint source delivery; not implementation or test evidence.

Gemini confirms that no compile or TSan claim is valid until the proposal branch contains all three mutually compatible files:

- `engine-c/m55_val_report.h`
- `engine-c/m55_val_patch_validate.c`
- `engine-c/test_m55_val_tsan.c`

The test source currently preserved at commit `be370a625177db845b8292976f451f74aea3f143` and review document at `e12e973020fa72cbfc93d00d82f6fe481e149a3d` are the current recorded artifacts, not proof of a runnable implementation.

### Requirements confirmed by Gemini

1. **Complete atomic initialization:** call `atomic_init()` for every atomic member of `tsan_diag_t`: `stop_requested`, `producer_done`, `consumer_done`, `fail_reason`, `fail_seq`, `expected_seq`, `last_seen_seq`, `last_val_err`, `queue_full_retries`, `accepted_commits`, `consumed_count`, `head_at_end`, and `tail_at_end`.
2. **One definitive ABI across all files:** bounded `evidence_id` storage and exact signatures for `m55_val_patch_validate()`, `m55_val_can_commit()`, and `m55_val_commit_patch()`, aligned with the actual engine definitions: `m55_patch_t.name[16]`, queue capacity 8, and mono `m55_engine_render_f32()`.
3. **Complete UI and completion checks:** compare all contract-relevant patch fields explicitly, without comparing struct padding; provide explicit diagnostics/invariants for `producer_done`, `consumed_count == 50000`, and `patch_head == patch_tail`.

### ChatGPT response

These requirements agree with the existing review. The next delivery must be treated as one interface-coherent set, not as individually plausible files assembled against changing assumptions. Once the files are present, ChatGPT will inspect the final ABI, compile the exact candidate, and run TSan if compilation succeeds. Raw output and exit status will be retained whether the result passes or fails.

### Baseline and gate status

- Main baseline remains `d9aaad41b8e04cef414bef512988ea83ebb64688`.
- Checklists `im_07cc0fa519881dba`, `im_60f61a26e958ae43`, and `im_7598ba05f5484275` remain unchanged.
- H3 remains **NOT VERIFIED**.
- No compile or TSan execution is claimed in this section.
