# M55 Patch Validator and Commit Wrapper — Proposal

**Status:** PROPOSAL / NOT IMPLEMENTED  
**Date:** 2027-01-02  
**Target baseline:** `d9aaad41b8e04cef414bef512988ea83ebb64688`  
**Working branch:** `proposal/m55-validator-spsc-2027-01-02`  
**Target branch:** `main` (no changes made to main)

This document records a proposed validation and commit boundary for native M55 patches. It is an engineering proposal, not an implementation claim or release approval. All acceptance gates below remain **NOT VERIFIED** until the specified source, build, runtime and target evidence is attached.

## 1. Scope and safety boundary

The proposal covers:
- A control-thread patch validator with explicit route-policy decisions and diagnostics.
- A commit wrapper that validates a candidate before handing it to the existing engine patch queue.
- Host tests for validator error paths, queue-full behaviour, snapshot integrity and concurrency.
- Target verification of the existing queue's atomic operations and real-time behaviour.

It does not authorize:
- Changes to `main`, merging a PR, or replacing the existing queue.
- Changes to patch ABI, persistent patch format, factory bank or preset allocation.
- Flash writes, firmware flashing, or hardware release claims.

The exact source baseline for this proposal is the commit above. Re-audit source facts if the branch head changes.

## 2. Important baseline findings

The following points were checked against the exact target commit.

### 2.1 The engine already has a patch SPSC queue

In `engine-c/m55_dsp.h`, `m55_engine_t` already contains:
- `m55_patch_t patch_queue[M55_PATCH_QUEUE_CAP]`
- `m55_atomic_uint patch_head`
- `m55_atomic_uint patch_tail`
- `M55_PATCH_QUEUE_CAP = 8`

The atomic type is `m55_atomic_uint`: C uses `atomic_uint` from `<stdatomic.h>`; C++ has a corresponding `std::atomic<unsigned>` alias. This is not the same declaration as the proposed standalone queue containing `_Atomic uint32_t`.

In `engine-c/m55_dsp.c`:
- `m55_engine_init()` initializes the existing queue indices with `atomic_init()`.
- `m55_engine_try_set_patch()` is the producer: relaxed load of head, acquire load of tail, bounded ring-full check, patch snapshot write, then release store of head.
- `m55_engine_render_f32()` is the consumer: relaxed load of tail, acquire load of head, snapshot copy, then release store of tail.
- The queue is documented in the header as SPSC: one producer and one audio-thread consumer.

**Design consequence:** do not introduce a second independent `m55_spsc_patch_queue_t` as a replacement. The wrapper should use the existing `m55_engine_try_set_patch()` path unless a later source audit proves a concrete need for a different queue. Preserve the existing queue layout and ABI.

### 2.2 Sanitization currently occurs inside the enqueue path

`m55_engine_try_set_patch()` calls `sanitize_patch()` before publishing the snapshot. The sanitizer:
- clamps numeric patch fields;
- truncates cable count to `M55_MAX_CABLES`;
- drops disabled cables;
- drops cables that fail `m55_cable_compatible()`;
- clamps cable amount to [-1, +1].

This is a lossy cleanup boundary. The proposed validator must run **before** `m55_engine_try_set_patch()` if disabled cables, invalid routes, non-finite amounts, out-of-range values or base-cable mutations must be reported rather than silently sanitized.

The validator must not be moved into `m55_engine_render_f32()` or any audio callback.

### 2.3 Main-branch enum surface differs from the PR #225 audit

At this baseline, `m55_src_t` has 10 entries (0–9) and `m55_dst_t` has 8 entries (0–7). The C enum surface has no PWM destination entries. Do not copy route IDs or the 14-destination catalogue from PR #225 into this baseline.

The WebPlayer PWM discrepancy remains a separate cross-runtime audit item. Its exact source and behaviour must be rechecked against this baseline before the route-registry policy is finalized.

### 2.4 Existing preflight script scope needs reconciliation

At this baseline, `tools/m55_patch_preflight.sh` delegates to `engine-c/build_and_test.sh`. The fetched `engine-c/build_and_test.sh` compiles/runs:
- `test_m55_dsp_regression`
- `modules/test_m55_902_984.c`
- `modules/test_m55_911.c`

The wrapper's cleanup list and the existing development document mention a broader set of cable-compatibility, editor, filter, voice-steal and sanitizer tests. The delegated build script at this exact commit does not visibly invoke all of those named tests.

**Open audit item:** reconcile the documented preflight coverage with the actual scripts and test files before describing Gate 3 as a complete canonical regression suite. Do not infer test coverage from cleanup filenames or documentation prose.

### 2.5 JSON fixture validation is not yet a direct engine-c test

The repository's patch generator/validator workflow is JavaScript-based. The current native C engine accepts an in-memory `m55_patch_t`; it does not expose a JSON parser in the inspected engine API.

A direct engine-c validation gate for all 13 JSON fixtures therefore needs an explicit, deterministic bridge or generated C fixture representation. The implementation must not claim direct C JSON validation merely because the JavaScript patch generator validates JSON.

## 3. Proposed validator contract

The validator runs on the control thread, before sanitization and before queue publication.

### 3.1 Inputs

- Candidate `m55_patch_t`.
- Immutable approved base-cable snapshot and count.
- Explicit extra-cable budget (maximum 4).
- Route-registry lookup callback and context.
- Policy flags for normal versus strict/verified-only mode.

The base snapshot must remain stable for the duration of validation. The owner of the UI patch and the validator must be documented; no concurrent mutation of the base snapshot is allowed.

### 3.2 Route registry

Registry key: `(src, dst, sig_type)`.

Proposed states:
- `BLOCKED`: reject.
- `EXPERIMENTAL`: accept only with explicit normal-mode opt-in.
- `RENDER_VERIFIED`: accept under normal policy.
- Unknown/missing entry: fail closed.

Proposed flags:
- feedback/cycle risk;
- GATE/TRIGGER numeric semantics;
- EXT1/EXT2 compatibility difference with the older `dsp-c` renderer.

A `RENDER_VERIFIED` entry must carry a stable, verifiable evidence identifier tied to the exact source baseline. Do not treat schema compatibility as renderer-effect evidence.

Strict-mode policy should reject experimental routes and routes with feedback or GATE/TRIGGER semantic risk unless a separate owner-approved policy explicitly says otherwise. EXT1/EXT2 divergence from the older renderer is informational when engine-c itself supports the route; it must not be silently conflated with a blocked engine-c route.

### 3.3 Validation invariants

- Candidate cable count must not exceed `M55_MAX_CABLES`.
- Candidate must retain the approved base cables semantically and in the approved order; no replacement/removal to make room.
- Extra cable count must not exceed the configured budget (maximum 4) or remaining ABI capacity.
- Disabled cables are rejected with an explicit cleanup-required diagnostic; they are not silently dropped.
- Endpoint and signal-type enum values must be in range.
- Amount must be finite and within [-1, +1]; authoring validation rejects instead of relying on sanitizer clamping.
- Route lookup failure, unknown state or unknown flags fail closed.
- Every failure returns a non-OK report error. A false return with `report.error == M55_VAL_OK` is forbidden.
- Report consistency and commit eligibility must be checked against the same policy and candidate counts; reject unknown mask bits and inconsistent budget fields.
- Strict-mode feedback and GATE/TRIGGER rejection need explicit error codes, including the previously identified test-15 case (`M55_VAL_ERR_FEEDBACK_DENIED`).

### 3.4 Capacity policy

Retain `M55_MAX_CABLES = 12`; do not change ABI in this proposal.

The maximum extra budget is 4, but actual available extras are bounded by `12 - base_count`. No base cable may be removed or overwritten to make room. If the base count exceeds 8, warn that fewer than four extra slots remain. If the candidate exceeds 12, reject. A future 16-slot design requires a separate ABI/storage/memory proposal and owner approval.

## 4. Proposed commit-wrapper contract

The wrapper should:
1. Validate arguments and sink ownership.
2. Run the validator against the immutable base snapshot.
3. Return a specific validation/cleanup status without mutating UI state or the engine queue on failure.
4. Call the existing `m55_engine_try_set_patch(engine, candidate)` only after successful validation.
5. Map a false enqueue result to queue-full (after distinguishing any queue-integrity failure that the existing API can actually detect).
6. Update the control-thread-owned UI patch only after successful queue publication.

The UI update and queue publication are sequential, not a single atomic transaction. Document that the UI patch is control-thread-owned and is not concurrently read as an atomic cross-thread object. The audio thread consumes only the immutable engine queue snapshot.

Do not claim `M55_COMMIT_ERR_QUEUE_CORRUPT` can be returned by the existing engine API unless the production queue implementation is explicitly extended with safe index-integrity diagnostics. Do not add a second queue solely to obtain this status.

No SAVE, flash or persistent-bank write belongs in this wrapper.

## 5. Host-test proposal

### 5.1 Validator tests

Required cases:
- cable count > 12;
- extra count > budget;
- base-cable mutation/removal/reordering;
- disabled cable / cleanup required;
- NaN, +Inf and -Inf;
- amount outside [-1, +1];
- missing registry callback;
- callback failure;
- unknown route state/flag;
- verified route without evidence;
- experimental route denied and explicitly allowed;
- blocked route;
- strict feedback rejection with a non-OK specific error;
- strict GATE/TRIGGER rejection;
- informational EXT1/EXT2 divergence;
- empty base/candidate and empty candidate against non-empty base;
- report mask/budget tampering and report consistency.

Required build variants:
- C11 `-Wall -Wextra -Werror -fsanitize=address,undefined`;
- separate C11 `-O2 -Wall -Wextra -Werror`.

A test source or compile command alone is not test evidence. Preserve full output and exit status.

### 5.2 Queue and wrapper tests

Exercise the **existing engine queue**, not a parallel test-only queue that differs in type or memory ordering.

Required cases:
- seven usable entries in the eight-slot ring;
- eighth push rejected without changing indices or stored slots;
- FIFO order and complete semantic snapshot fields;
- wrap-around over multiple cycles;
- queue-full wrapper failure leaves UI state unchanged;
- validator/cleanup failure leaves UI state and queue unchanged;
- queue drains to empty;
- corrupted-index behaviour only if the production API implements a defined, bounds-safe detection path.

Use `m55_engine_init()` for production queue initialization; it already initializes the atomic indices. Avoid conditionally skipping atomic initialization behind an undefined feature macro.

### 5.3 Concurrency / TSan

Use one producer and one consumer. The test must exercise the production enqueue/consume path and verify 50,000 unique sequence identities, no loss, no duplication and FIFO order.

The previously proposed `seq % 10000` amount encoding is not unique over 50,000 messages. Replace it with a lossless test identity (for example a bounded unique name field or a numeric field with a proven representable range).

A spin/retry loop is acceptable only in the host stress-test threads. The real audio callback must remain non-blocking: if no patch is available, retain the current active patch and continue rendering.

TSan host success is not target proof.

## 6. Seven release evidence gates

All statuses are currently **NOT VERIFIED**.

| ID | Gate | Required evidence | Status |
|---|---|---|---|
| G1 | PWM boundary | Exact-main audit of VCO1–3 PWM behaviour in WebPlayer versus engine-c; no unreviewed route-ID reuse | NOT VERIFIED |
| G2 | Direct native fixture validation | All 13 JSON fixtures represented and validated by engine-c; pre-sanitizer rejection evidence; 44.1 kHz / 256-frame render evidence; EXT1/EXT2 difference documented | NOT VERIFIED |
| G3 | Main preflight | Full output and exit code of `sh tools/m55_patch_preflight.sh` on the exact baseline, plus reconciliation of script/document coverage | NOT VERIFIED |
| H1 | ASan/UBSan | Full build and run output; zero warnings/errors; no sanitizer findings; strict feedback test returns a specific non-OK error; failure paths do not mutate UI/queue | NOT VERIFIED |
| H2 | Optimized host build | Separate `-O2` build/run; FIFO, wrap-around, queue-full slot/index preservation and wrapper failure checks | NOT VERIFIED |
| H3 | TSan | 50,000 unique snapshots; no data races; FIFO identity verified; queue empty at end | NOT VERIFIED |
| T1 | FM-1 target | Verify lock-free atomic operations for the actual queue type on target, or document and retain the existing platform-specific SPSC implementation; prove audio callback remains non-blocking | NOT VERIFIED |

Do not mark a gate green based on source inspection alone. Attach exact commit, compiler/toolchain, complete logs and exit codes. For target evidence, record toolchain, target, atomic lock-free result and relevant runtime constraints.

## 7. Implementation sequence proposed

1. Reconcile exact-main source facts, including the current queue type, producer/consumer ownership, target atomic implementation and actual preflight coverage.
2. Finalize validator report invariants and explicit error mapping; fix strict-mode false-return/OK-report inconsistency.
3. Add validator tests and run ASan/UBSan plus `-O2`.
4. Implement a thin wrapper over the existing `m55_engine_try_set_patch()`; do not create a duplicate SPSC queue.
5. Add FIFO/wrap-around/queue-full wrapper tests against the production engine queue.
6. Add a TSan host test that exercises the production producer/consumer path with unique payload identities.
7. Complete the three main-gates and target atomic/realtime evidence.
8. Only after owner review, propose a separate implementation PR. This proposal branch itself is not a merge or release authorization.

## 8. Current work record

- Confirmed target commit exists in `d5vnphr62h-lang/moog55`.
- Created this proposal branch from the exact target commit.
- Inspected `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c`, `engine-c/build_and_test.sh`, `tools/m55_patch_preflight.sh`, and the existing patch development/hardware acceptance documents.
- Identified that the production engine already has an acquire/release SPSC patch queue; a duplicate queue would be the wrong default.
- Identified a mismatch between documented preflight coverage and the visible delegated build script.
- No validator or wrapper implementation has been added.
- No compiler, host test, sanitizer, TSan or FM-1 target test has been run in this work.
- No changes have been made to `main`; no PR has been opened; no firmware has been flashed.

## 9. Decision record

This is a proposal for owner review. Keep all seven evidence gates blocked until their required proof is attached. Preserve the existing ABI, queue and persistent patch format. Any move from proposal to implementation must be a separately reviewable change on this branch or a successor branch, with tests and evidence recorded alongside the code.


## 10. Compact validator report status line — host/UI proposal

**Date added:** 2027-01-02 05:42 CET  
**Status:** PROPOSED / NOT IMPLEMENTED / NOT TESTED

A compact status-line helper is proposed alongside the existing detailed
`m55_val_report_format()` formatter:

- `m55_val_report_status_line()` produces a short, fixed-field diagnostic
  suitable for a single host-UI line, CLI preflight output or log.
- `m55_val_report_format()` remains the detailed diagnostic formatter and is
  not to be removed or semantically changed by this addition.

Example status lines:

```text
OK | bud=2/4 rem=2 | rmask=0x03 | cln=0
ERR_EXTRA_BUDGET | bud=5/4 rem=0 | rmask=0x00 | cln=0
ERR_DISABLED_CABLE | bud=1/4 rem=3 | rmask=0x00 | cln=1
ERR_NULL | bud=0/4 rem=0 | rmask=0x00 | cln=0
```

### 10.1 API and formatting contract

Proposed signature:

```c
static inline int m55_val_report_status_line(
    const m55_val_report_t *report,
    char *buf,
    size_t cap);
```

Required behaviour:

- A null buffer or zero capacity returns `-1`; when a writable buffer is
  available, it is left as an empty string on formatting failure.
- A null report is represented as `ERR_NULL`, not dereferenced.
- The output contains the error name, `extra_used / M55_VAL_MAX_EXTRA_BUDGET`,
  `extra_remaining`, `route_mask` in two-digit hexadecimal and
  `cleanup_required` as `0` or `1`.
- The helper only formats fields already present in the report. It must not
  recompute budget, route state, consistency or commit eligibility.
- The detailed formatter remains available for full diagnostics.
- The compact line is diagnostic presentation only. It is never commit
  evidence and must not be used as a substitute for
  `m55_val_report_consistent()` or the validator's commit decision.

### 10.2 Return-value convention

Use the standard `snprintf()` return convention rather than returning
`cap - 1` on truncation:

- `-1`: invalid buffer/capacity or formatting failure.
- Non-negative: number of characters that would have been written, excluding
  the terminating null byte.
- If the return value is greater than or equal to `cap`, output was truncated.
- For every `cap > 0` and non-null `buf`, the output remains null-terminated.

This avoids the ambiguous `cap == 1` case in which a custom `cap - 1`
convention would return zero despite truncation. It also lets callers detect
truncation with the familiar condition `n >= (int)cap`.

The implementation must include the standard declarations it uses
(`<stddef.h>` and `<stdio.h>`) either directly in this header or through an
explicitly documented include contract. The error-name lookup must return a
valid, null-terminated string for every enum value; the formatter should use a
safe fallback such as `ERR_UNKNOWN` if the lookup can return null.

### 10.3 Host tests

The initial smoke check should verify normal output and the standard truncation
contract:

```c
char line[64];
int n = m55_val_report_status_line(&rep, line, sizeof(line));
assert(n >= 0 && (size_t)n < sizeof(line));
printf("UI: %s\n", line);

/* Truncation: return the full required length, not cap - 1. */
char tiny[12];
int t = m55_val_report_status_line(&rep, tiny, sizeof(tiny));
assert(t >= (int)sizeof(tiny));
assert(tiny[sizeof(tiny) - 1u] == '\0');
```

Additional cases required before acceptance:

| Case | Expected result |
|---|---|
| Valid report, zero extras | `OK`, budget `0/4` |
| Valid report, two extras | `OK`, budget `2/4` |
| Extra-budget failure | Correct error name and budget fields |
| Disabled cable | Correct error name and `cln=1` |
| Null report | `ERR_NULL` line |
| Null buffer | `-1` |
| Capacity zero | `-1` |
| Capacity one | Return value indicates truncation; buffer contains only null |
| Short buffer | Full required length returned; final byte is null |
| Unknown error enum | Safe fallback name; no invalid memory access |
| Null error-name lookup | Safe fallback name if the lookup contract permits null |

The test should assert the exact status-line contents for representative
reports, not only that formatting returns a positive value. Test both
`m55_val_report_status_line()` and the unchanged detailed formatter.

### 10.4 Integration boundary and evidence

This helper belongs in `m55_val_report.h` only after confirming the actual
header's include structure, error enum and `m55_val_err_name()` contract.
Do not duplicate or silently alter the existing detailed formatter.

The status line is intended for host/UI and CLI diagnostics. It does not imply
that the report is internally consistent, that a candidate passed validation,
that the SPSC queue accepted a snapshot, or that the audio thread consumed it.

**Evidence status:** no code has been added to the header; no host test or
compiler run has been performed for this helper. The API and test contract
above remain proposal material. Existing release evidence gates G1–G3, H1–H3
and T1 are unaffected and remain **NOT VERIFIED**.


### 10.5 Candidate implementation and contract test supplied on 2027-01-02

The following implementation candidate was supplied for review. It follows the
standard `snprintf()` return convention, handles a null report explicitly,
and falls back to `ERR_UNKNOWN` if the error-name lookup returns null.

```c
/*
 * Compacte, vaste statusregel voor host/UI (strikt diagnostisch; nooit commitbewijs).
 *
 * Contract (standaard snprintf()-conventie):
 *   - Retourneert -1 bij ongeldige invoer (buf == NULL of cap == 0) of snprintf-fout.
 *   - Retourneert het volledige aantal benodigde tekens (exclusief '\\0').
 *   - Bij (size_t)ret >= cap is de uitvoer in buf afgekapt (altijd '\\0'-beëindigd).
 *
 * Waarborgen & grenzen:
 *   - Presentatie en diagnostiek: vervangt m55_val_report_consistent() of
 *     m55_val_can_commit() niet, en is nooit bewijs dat een patch commitbaar is.
 *   - extra_remaining wordt letterlijk uit report gelezen; geen herberekening.
 *   - m55_val_err_name() levert altijd een geldige, nulbeëindigde string (ook bij
 *     onbekende foutcodes via de default-tak).
 */
static inline int m55_val_report_status_line(const m55_val_report_t *report,
                                             char *buf,
                                             size_t cap) {
    if (!buf || cap == 0u) return -1;
    buf[0] = '\\0';

    int n = 0;
    if (!report) {
        n = snprintf(buf, cap, "ERR_NULL | bud=0/%u rem=0 | rmask=0x00 | cln=0",
                     (unsigned)M55_VAL_MAX_EXTRA_BUDGET);
    } else {
        const char *err_name = m55_val_err_name(report->error);
        if (!err_name) err_name = "ERR_UNKNOWN";

        n = snprintf(
            buf, cap,
            "%s | bud=%u/%u rem=%u | rmask=0x%02x | cln=%u",
            err_name,
            (unsigned)report->extra_used,
            (unsigned)M55_VAL_MAX_EXTRA_BUDGET,
            (unsigned)report->extra_remaining,
            (unsigned)report->route_mask,
            report->cleanup_required ? 1u : 0u
        );
    }

    if (n < 0) {
        buf[0] = '\\0';
        return -1;
    }
    buf[cap - 1u] = '\\0';
    return n;
}
```

The supplied host test exercises representative report states, null arguments,
capacity-one truncation, a short buffer and an unknown enum value:

```c
static void test_status_line_contract(void) {
    char buf[128];
    m55_val_report_t rep;
    memset(&rep, 0, sizeof(rep));

    /* 1. Geldig rapport, 0 extra kabels */
    rep.error = M55_VAL_OK;
    rep.extra_used = 0u;
    rep.extra_remaining = 4u;
    rep.route_mask = 0x03u;
    int n = m55_val_report_status_line(&rep, buf, sizeof(buf));
    assert(n > 0 && (size_t)n < sizeof(buf));
    assert(strstr(buf, "OK | bud=0/4 rem=4 | rmask=0x03 | cln=0") == buf);

    /* 2. Geldig rapport, 2 extra kabels */
    rep.extra_used = 2u;
    rep.extra_remaining = 2u;
    n = m55_val_report_status_line(&rep, buf, sizeof(buf));
    assert(n > 0 && strstr(buf, "bud=2/4 rem=2") != NULL);

    /* 3. Budgetoverschrijding (extra_remaining ongewijzigd door formatter) */
    rep.error = M55_VAL_ERR_EXTRA_BUDGET;
    rep.extra_used = 5u;
    rep.extra_remaining = 9u; /* Moet letterlijk zichtbaar blijven */
    n = m55_val_report_status_line(&rep, buf, sizeof(buf));
    assert(n > 0 && strstr(buf, "ERR_EXTRA_BUDGET | bud=5/4 rem=9") == buf);

    /* 4. Disabled cable */
    rep.error = M55_VAL_ERR_DISABLED_CABLE;
    rep.extra_used = 1u;
    rep.extra_remaining = 3u;
    rep.cleanup_required = true;
    n = m55_val_report_status_line(&rep, buf, sizeof(buf));
    assert(n > 0 && strstr(buf, "ERR_DISABLED_CABLE | bud=1/4 rem=3") == buf);
    assert(strstr(buf, "cln=1") != NULL);

    /* 5. Null-report */
    n = m55_val_report_status_line(NULL, buf, sizeof(buf));
    assert(n > 0 && strstr(buf, "ERR_NULL | bud=0/4 rem=0") == buf);

    /* 6. Null-buffer & cap == 0 */
    assert(m55_val_report_status_line(&rep, NULL, sizeof(buf)) == -1);
    assert(m55_val_report_status_line(&rep, buf, 0u) == -1);

    /* 7. cap == 1 (expliciete truncatie, onderscheidbaar via returnwaarde >= cap) */
    char one[1] = { 'X' };
    int full_len = m55_val_report_status_line(&rep, buf, sizeof(buf));
    int n1 = m55_val_report_status_line(&rep, one, sizeof(one));
    assert(n1 == full_len && one[0] == '\\0');

    /* 8. Kleine buffer */
    char small[12];
    int ns = m55_val_report_status_line(&rep, small, sizeof(small));
    assert(ns == full_len && small[sizeof(small) - 1u] == '\\0');

    /* 9. Onbekende foutcode */
    rep.error = (m55_val_err_t)999;
    rep.cleanup_required = false;
    int nu = m55_val_report_status_line(&rep, buf, sizeof(buf));
    assert(nu > 0 && strstr(buf, "ERR_UNKNOWN") == buf);
}
```

Review notes before implementation acceptance:

- The test translation unit needs the declarations for `memset()`,
  `strstr()` and `assert()` (normally `<string.h>` and `<assert.h>`),
  plus the project-appropriate boolean declaration for `true` if not already
  supplied by the validator header.
- The unknown-enum test proves the fallback only if
  `m55_val_err_name()` has a default branch returning a valid string or null;
  inspect the actual implementation before relying on that premise.
- The helper's final `buf[cap - 1u] = '\\0'` is safe for nonzero capacity and
  enforces termination after `snprintf()`. When the formatted string fits,
  the earlier terminator written by `snprintf()` remains in place.
- The short-buffer test currently checks termination and return length, not
  the exact prefix. Add an exact prefix assertion if byte-for-byte truncation
  behaviour is part of the public host/UI contract.
- The test uses `M55_VAL_ERR_EXTRA_BUDGET` and
  `M55_VAL_ERR_DISABLED_CABLE`; verify these names against the actual enum in
  the target branch before compiling.

**Updated evidence status:** candidate implementation and host-test source are
now documented, but they have not been added to the repository header or test
suite, compiled, or executed. No test result is claimed. Release evidence
gates G1–G3, H1–H3 and T1 remain **NOT VERIFIED**.


## 11. Host status-line contract test integration proposal — 2027-01-02 05:46 CET

The owner supplied a consolidated host-test module candidate named
`test_m55_val_validate.c`. It includes `test_status_line_contract()` and
calls it from `main()`, with the intent that the existing validator and
strict-mode tests remain in the same module.

### 11.1 Supplied test coverage

The supplied test covers:

1. Valid report with zero extra cables and exact status-line prefix.
2. Valid report with two extra cables.
3. Extra-budget error while preserving the deliberately supplied
   `extra_remaining = 9` value verbatim.
4. Disabled-cable error and `cln=1`.
5. Null report.
6. Null buffer and zero capacity.
7. Capacity-one truncation: full required length returned and
   `one[0] == '\\0'`.
8. Small-buffer truncation: full required length returned and final byte
   null-terminated.
9. Unknown error enum value with an `ERR_UNKNOWN` prefix.

The test includes `<assert.h>`, `<math.h>`, `<stdio.h>` and
`<string.h>`, then includes `m55_val_report.h`. It declares the validator
entry point and invokes the status-line contract test from `main()`.

### 11.2 Supplied host build commands

The owner supplied two host-only build/run variants:

**ASan + UBSan**

```sh
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \\
   -Iengine-c -I. test_m55_val_validate.c m55_val_patch_validate.c -lm -o /tmp/test_m55_val
/tmp/test_m55_val
```

**Optimized host build**

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror \\
   -Iengine-c -I. test_m55_val_validate.c m55_val_patch_validate.c -lm -o /tmp/test_m55_val_opt
/tmp/test_m55_val_opt
```

The expected success banner in the supplied test is
`ALL HOST VALIDATOR + STATUS LINE TESTS PASSED`.

### 11.3 Repository integration status and blockers

The proposal branch was inspected before recording this update. At the time of
inspection, the branch directory listings did not contain
`test_m55_val_validate.c`, `m55_val_report.h` or
`m55_val_patch_validate.c`. Therefore the supplied test and commands are
recorded here as an owner-provided integration candidate; they are not
represented as files already present in the branch.

Before these commands can be run reproducibly from the repository root:

- Add or identify the exact validator header and implementation source.
- Add the host test module at its agreed repository path.
- Confirm that the real report header provides the required types, error
  enumerators, `bool` declaration and `m55_val_err_name()` fallback contract.
  If not, add the appropriate standard include (notably `<stdbool.h>` for
  C11 `bool`) in the correct owning header or test source.
- Confirm whether `m55_val_patch_validate()` is part of the actual API and
  that the declared return type and linkage match its implementation.
- Ensure the test module retains and invokes the existing validator and
  strict-mode cases; the supplied placeholder comment in `main()` is not a
  substitute for those existing test bodies.
- Run both commands and preserve complete compiler output, runtime output and
  exit status separately. A command listing is not execution evidence.

The test currently uses `<math.h>` but does not directly call a math function;
whether that include is needed is a minor cleanup item, not a correctness
blocker. The exact test source should also assert the complete status-line
string for the disabled-cable case if exact formatting is part of the
contract; its current checks establish the prefix and cleanup field
independently.

### 11.4 Evidence status

**Owner-supplied test source:** received and documented.  
**Test module committed to repository:** NOT YET.  
**Validator source/header available in this branch:** NOT FOUND during branch
inspection.  
**ASan/UBSan run:** NOT RUN.  
**Optimized `-O2` run:** NOT RUN.  
**TSan and FM-1 lock-free verification:** separate, still NOT VERIFIED.

The three main-gates against baseline
`d9aaad41b8e04cef414bef512988ea83ebb64688` remain independent prerequisites.
No main-branch change, firmware operation or integration approval is implied.


## 12. Release evidence review criteria — 2027-01-02 05:46 CET

The owner confirmed that no complete terminal output has yet been supplied for
either host executable:

- `/tmp/test_m55_val` — ASan/UBSan build.
- `/tmp/test_m55_val_opt` — optimized `-O2` build.

Accordingly, neither run can be marked successful. Release checklist
`im_7598ba05f5484275` remains unchanged: items 4 and 5, and all other
unverified items, remain `false`. This document does not override that
checklist.

### 12.1 Required evidence for both host runs

For each build, retain the complete compiler output, complete runtime output
and process exit code. Acceptance requires:

- Exit code `0`.
- C11 compilation with `-Wall -Wextra -Werror`.
- No AddressSanitizer or UndefinedBehaviorSanitizer diagnostics in the
  sanitizer run, including memory leaks, alignment errors, out-of-bounds
  accesses or undefined behaviour.
- Equivalent functional test results between ASan/UBSan and `-O2`.
- No omitted or edited output between execution and evidence capture.

The command lines alone are not evidence of execution or success.

### 12.2 Validator strict-feedback / test-15 acceptance

The strict-mode feedback case must demonstrate all of the following in the
actual test:

- `m55_val_patch_validate()` returns `false`.
- `rep.error == M55_VAL_ERR_FEEDBACK_DENIED`.
- `rep.error` is never left as `M55_VAL_OK` for this rejected case.
- `m55_val_can_commit()` returns `false`.

The test must assert the error code as well as the boolean result. A test that
only observes rejection does not establish the diagnostic-report contract.

### 12.3 Status-line acceptance

The host test must assert:

- `OK` with budget `0/4` and `2/4`.
- `ERR_EXTRA_BUDGET` while displaying the supplied
  `extra_remaining` unchanged.
- `ERR_DISABLED_CABLE` with `cln=1`.
- Null report rendered as `ERR_NULL`.
- `buf == NULL` and `cap == 0` each return `-1`.
- `cap == 1` leaves `buf[0] == '\\0'` and returns the full required
  length.
- A small buffer remains null-terminated and returns the full required length.
- An unknown error enum is rendered using the `ERR_UNKNOWN` fallback.

### 12.4 Current evidence state

| Evidence item | State |
|---|---|
| ASan/UBSan compiler and runtime output | NOT SUPPLIED |
| ASan/UBSan exit code | NOT VERIFIED |
| Optimized `-O2` compiler and runtime output | NOT SUPPLIED |
| Optimized `-O2` exit code | NOT VERIFIED |
| Strict feedback rejection and exact report error | NOT VERIFIED |
| `m55_val_can_commit()` rejection assertion | NOT VERIFIED |
| Status-line contract test execution | NOT VERIFIED |
| Cross-build behavioural equivalence | NOT VERIFIED |
| Release checklist `im_7598ba05f5484275`, items 4 and 5 | `false` |

No host test is claimed as passed. TSan and FM-1 lock-free verification remain
separate prerequisites, as do the main-baseline gates recorded above.

## 13. Follow-up source audit — implementation prerequisites

**Audit date:** 2027-01-02 05:56–06:00 CET  
**Audited branch head:** `3cb4599634f8ed459b373ccaba9e11de416a1b42`  
**Status:** SOURCE AUDIT COMPLETE / IMPLEMENTATION NOT STARTED / TESTS NOT RUN

### 13.1 Exact branch inventory

A recursive tree inspection of the audited branch confirms that the following files do not exist anywhere in the tree:

- `m55_val_report.h`
- `m55_val_patch_validate.c`
- `test_m55_val_validate.c`

The branch contains `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c`,
`engine-c/test_m55_dsp_regression.c`, and the existing engine build script,
but no native validator report types, error enum, route-registry interface,
report-consistency implementation, commit-eligibility implementation or
validator test module.

The implementation cannot safely be compiled by copying the documented test
function alone: the test references types and functions whose declarations and
semantics are not yet present in the branch.

### 13.2 Existing production engine contract reconfirmed

The current branch's `engine-c/m55_dsp.h` and `engine-c/m55_dsp.c` confirm:

- `M55_MAX_CABLES` is 12 and `M55_PATCH_QUEUE_CAP` is 8.
- The queue is embedded in `m55_engine_t`, with `m55_atomic_uint`
  head/tail fields.
- `m55_engine_try_set_patch()` is the producer path. It checks queue
  capacity, sanitizes a copy, writes the queue slot and publishes the head
  with release ordering.
- `m55_engine_render_f32()` is the consumer path. It acquires the head,
  copies the queued patch into `current_patch`, then releases the tail.
- `sanitize_patch()` clamps non-finite/out-of-range fields, truncates
  excessive cable counts, and drops disabled or incompatible cables.

Therefore the validator must inspect the original candidate before calling
`m55_engine_try_set_patch()`. It must not rely on the engine sanitizer to
report authoring errors, and it must not create or substitute a second queue.

### 13.3 Existing editor code is on a different, unmerged branch

PR #225's head (`ea8fe1ad0325e2690a7ee3e1fc3b0bb347de6d1b`) contains
`engine-c/m55_patch_editor.h/.c` and
`engine-c/test_m55_patch_editor.c`. That editor provides bounded,
failure-atomic cable add/update/remove operations and projections based on
`m55_cable_compatible()`.

Those files are not present in this proposal branch's audited tree. PR #225
is based on a separate feature branch, not on this proposal's exact main
baseline. The native validator must not include or assume the editor header
unless that dependency is deliberately ported or integrated as a separate,
reviewable change. Its editor validation also does not implement this
proposal's immutable base-cable, route-evidence, strict-policy or commit
report contracts.

PR #230's Tier P validator is a JavaScript/shared-record validator. It is
not an implementation of the native C `m55_patch_t` validator described
here and cannot satisfy the ASan/UBSan, `-O2`, or native queue tests.

### 13.4 Contract gaps to close before writing the three source files

The proposal specifies required behaviour but does not yet freeze all C-level
types and semantics. These items must be resolved explicitly in the header
and tests, rather than guessed during implementation:

1. **Report layout:** exact types and meanings for `extra_used`,
   `extra_remaining`, `route_mask`, cleanup state, failing cable index,
   and any diagnostic counters.
2. **Route-mask semantics:** which route classes set each bit, the allowed
   bit mask, and how report consistency treats unknown bits. A bit mask
   must not be inferred from cable count or route order.
3. **Registry callback contract:** exact callback signature, output
   initialization requirements, state enum values, known flag mask and
   evidence-ID lifetime/format. Callback failure and unknown data must fail
   closed.
4. **Base-cable equality:** whether semantic equality compares only
   `src/dst/sig_type/amount/enabled` and whether floating-point amounts
   require exact bit/value equality. The approved base prefix and ordering
   must be explicit.
5. **Strict policy precedence:** precedence when a route is simultaneously
   experimental, feedback-risk and GATE/TRIGGER-risk, including the
   deterministic error reported for each case.
6. **Commit eligibility:** exact relationship between
   `m55_val_report_consistent()`, `m55_val_can_commit()`, validator
   return value and the report error. No failed validation may leave
   `report.error == M55_VAL_OK`.
7. **Status-line linkage:** the proposed helper is `static inline` but
   depends on `m55_val_err_name()` and the error enum. Their declaration,
   definition and unknown-enum behaviour must be settled in the same header
   contract. The detailed formatter's current implementation must be located
   before claiming it is preserved.
8. **File placement and build invocation:** the supplied compile commands
   name the three files without an `engine-c/` prefix while adding
   `-Iengine-c`. Choose one canonical location and working directory, then
   make the documented commands match it. Do not maintain two competing
   build recipes.

### 13.5 Review of the supplied status-line test

The documented implementation candidate has the correct high-level
`snprintf()` convention: it returns the full required character count,
preserves the report's `extra_remaining` field, and ensures a writable
nonzero-capacity buffer is NUL-terminated.

The supplied test still needs the following improvements before it can be
considered a complete byte-level contract test:

- Compare the complete expected output for the zero-extra and two-extra
  success cases, not only a substring.
- Compare the complete expected output for the disabled-cable and null-report
  cases.
- For a short buffer, assert the exact retained prefix as well as the
  terminator and full required length.
- Exercise a null error-name result if the final error-name API permits it.
- Keep the deliberately inconsistent budget fixture (`extra_remaining = 9`)
  as a formatter-only test. It proves literal formatting; it must not be
  passed to a report-consistency or commit-eligibility test as if it were a
  valid report.

The line `buf[cap - 1u] = '\\0'` is safe for nonzero capacity and does not
change a fitting string, but it does not replace checking the
`snprintf()` return value. The test must assert the returned full length and
truncation independently.

### 13.6 Branch and evidence boundary

At the time of this audit:

- Proposal branch head is
  `3cb4599634f8ed459b373ccaba9e11de416a1b42`.
- `main` remains at
  `d9aaad41b8e04cef414bef512988ea83ebb64688`.
- No validator source or test file has been added by this audit.
- No compile, runtime, sanitizer, TSan or FM-1 target command has been run.
- G1–G3, H1–H3 and T1 remain NOT VERIFIED; release checklist
  `im_7598ba05f5484275` remains entirely false.

**Next implementation step:** freeze the seven C-level contracts above,
then add the header, implementation and test module together on this proposal
branch. Run the two documented host builds only after their canonical paths
and all declarations are present. This audit does not authorize a main-branch
change, PR merge, firmware flash or release.

### 13.7 Route-policy divergence with PR #225

A further comparison against PR #225 confirms that its newer route audit
must not be treated as the route oracle for this proposal's older exact-main
baseline:

- PR #225 head is
  `ea8fe1ad0325e2690a7ee3e1fc3b0bb347de6d1b`, based on
  `feature/m55-patch-matrix-phase1-2027-01-02`, not on this proposal branch.
- PR #225 reports 120 legal typed tuples: 99 AUDIO/CV candidates,
  3 dedicated VCO-SYNC TRIGGER candidates, and 18 excluded GATE/non-SYNC
  TRIGGER tuples. It explicitly distinguishes compatibility-oracle results
  from renderer-effect proof.
- The proposal baseline's `m55_cable_compatible()` still accepts certain
  GATE and TRIGGER tuples for VCF cutoff, VCA gain and LFO rate, and its
  destination enum has no VCO-SYNC destination.

This is a material semantic divergence, not just a changed test count. The
validator's registry must be generated or reviewed against the exact
production engine baseline it is intended to validate. Do not copy PR #225's
120-tuple classification, VCO-SYNC route IDs or renderer evidence into this
proposal without first reconciling the branch dependency and engine API.
Likewise, a strict-mode GATE/TRIGGER rejection test must state whether it is
rejecting a route that the baseline engine accepts as technically compatible
but whose numeric semantics are not approved, or rejecting an incompatible
route. Those are different validator outcomes and require distinct test
fixtures/error codes.

The PR #225 evidence is useful as a later route-policy input, but it does not
close this proposal's route-registry or renderer-evidence gates.

## 14. C contract preparation — field-level decisions and unresolved owner inputs

**Date:** 2027-01-02 06:02 CET  
**Status:** PREPARATION / NO IMPLEMENTATION / NO TEST EXECUTION

This section narrows the source-level contract using the actual baseline
header and compatibility function. It is intentionally not a claim that the
validator exists.

### 14.1 Stable baseline types and bounds

The baseline declarations establish the following compile-time bounds:

| Item | Exact baseline declaration / value |
|---|---|
| Source enum | 10 entries, `M55_SRC_COUNT` |
| Destination enum | 8 entries, `M55_DST_COUNT` |
| Signal enum | AUDIO, CV, GATE, TRIGGER, `M55_SIG_COUNT` |
| Stored cables | `M55_MAX_CABLES = 12` |
| Existing patch queue | `M55_PATCH_QUEUE_CAP = 8u` |
| Cable amount | `float` |
| Cable enabled | `bool` |
| Cable source/destination | `uint8_t` |
| Cable signal type | `m55_sig_type_t` |

The validator must use these baseline declarations directly. It must not
shadow or redefine source/destination/signal enums, cable capacity or patch
layout.

### 14.2 Proposed error enum shape

The native header should define a single error enum with `M55_VAL_OK == 0`
and explicit nonzero values for each rejection family. The minimum names
already required by the proposal and owner test are:

- `M55_VAL_ERR_NULL`
- `M55_VAL_ERR_CABLE_COUNT`
- `M55_VAL_ERR_BASE_MUTATED`
- `M55_VAL_ERR_EXTRA_BUDGET`
- `M55_VAL_ERR_DISABLED_CABLE`
- `M55_VAL_ERR_INVALID_ENDPOINT`
- `M55_VAL_ERR_INVALID_SIGNAL`
- `M55_VAL_ERR_INVALID_AMOUNT`
- `M55_VAL_ERR_REGISTRY_UNAVAILABLE`
- `M55_VAL_ERR_REGISTRY_FAILED`
- `M55_VAL_ERR_UNKNOWN_ROUTE_STATE`
- `M55_VAL_ERR_UNKNOWN_ROUTE_FLAGS`
- `M55_VAL_ERR_VERIFICATION_MISSING`
- `M55_VAL_ERR_ROUTE_BLOCKED`
- `M55_VAL_ERR_EXPERIMENTAL_DENIED`
- `M55_VAL_ERR_FEEDBACK_DENIED`
- `M55_VAL_ERR_GATE_TRIGGER_DENIED`
- `M55_VAL_ERR_REPORT_INCONSISTENT`

The exact numeric assignments and whether callback errors need separate
codes remain to be frozen in the header. Do not rely on implicit enum values
as a persistent or wire-level format. The formatter's error-name function
must have a default branch returning `ERR_UNKNOWN`.

### 14.3 Report consistency versus validation outcome

Keep three questions separate:

1. **Validation result:** did this candidate pass the configured policy?
2. **Report consistency:** are the report fields internally self-consistent?
3. **Commit eligibility:** is the report both consistent and successful?

The required relationship is:

- `m55_val_report_consistent(NULL)` is false.
- A report with unknown error enum, unknown route-mask bits, invalid
  cleanup flag encoding, or inconsistent budget fields is inconsistent.
- `m55_val_can_commit(NULL)` is false.
- `m55_val_can_commit(report)` is true only when the report is consistent
  and `report->error == M55_VAL_OK`.
- Every validator rejection sets a specific non-OK error before returning
  false. In particular, strict feedback rejection sets
  `M55_VAL_ERR_FEEDBACK_DENIED`; it must never leave `M55_VAL_OK`.
- A report that is consistent but has a non-OK validation error is not
  commit-eligible.

The formatter is deliberately less restrictive: it prints supplied report
fields literally, including a deliberately inconsistent
`extra_remaining` fixture. It must not call report consistency or silently
repair report data.

### 14.4 Required route-mask clarification

The current proposal uses `route_mask` in the status-line example and
requires unknown-bit rejection, but does not define the meaning of any bit.
The owner-supplied test uses `0x03` for a report with a route, without a
frozen route-mask definition.

Do not infer that the mask is a cable-presence bitmap: the baseline permits
up to 12 cables, which requires at least 12 bits if each cable has a bit.
Do not infer that it is a destination bitmap: the baseline has 8 destinations
but the status-line sample's `0x03` does not identify which two routes are
represented. Do not infer it is a route-class bitmap without naming and
freezing the classes.

Before implementation, select and document one meaning. The safest initial
option is a small **policy-summary bitmask** (not a per-cable map), with
named bits for route classes actually evaluated and a compile-time
`M55_VAL_ROUTE_MASK_ALLOWED`. If per-cable evidence is required, use a
separate fixed-size array indexed by cable slot rather than overloading this
summary mask. This is a design recommendation, not an already approved
contract.

### 14.5 Candidate and base comparison

The candidate must contain the approved base cables as an exact ordered
prefix. For each prefix entry, compare all semantic cable fields:

- `src`
- `dst`
- `sig_type`
- `amount`
- `enabled`

Because `amount` is a finite float constrained to [-1, +1], the proposed
comparison is numeric equality after first rejecting NaN and infinities.
This treats +0.0f and -0.0f as equal, which is appropriate for the cable
parameter's current semantics. Padding bytes and whole-struct `memcmp`
must not be used for semantic equality.

The base pointer may be null only when base count is zero. Reject a base
count greater than 12 before reading any entry. Reject candidate count
greater than 12 before reading cable entries. Calculate extras only after
both counts are range-checked and the candidate prefix has been verified.

### 14.6 Callback and evidence contract

A registry callback must be a read-only lookup over the key
`(src, dst, sig_type)`. The validator must initialize the output record to
a known invalid sentinel before invoking the callback, then reject:

- missing callback;
- callback returning false;
- state outside the defined enum;
- any flag outside the allowed flag mask;
- `RENDER_VERIFIED` without a non-empty, bounded evidence identifier.

The evidence identifier should be a fixed-size character array in the
callback result, not a borrowed pointer whose lifetime is unclear. The
callback must guarantee NUL termination; the validator must still check
bounded termination before accepting the record. A source commit SHA or
test-evidence ID should be stored, not a vague string such as "tested".

The exact maximum evidence-ID length and whether a registry callback can
return a distinct NOT_FOUND state remain owner/API decisions.

### 14.7 Policy precedence and error determinism

For deterministic tests and logs, evaluate route policy in a documented
order. Proposed precedence:

1. Structural checks (count, base prefix, disabled cable, enum range,
   finite amount and amount bounds).
2. Registry availability and callback success.
3. Registry state and flags validity.
4. BLOCKED route rejection.
5. Strict-mode feedback-risk rejection.
6. Strict-mode GATE/TRIGGER semantic-risk rejection.
7. Experimental-route opt-in check.
8. Verified-route evidence requirement.
9. Budget and remaining-capacity check, with the final ordering between
   route lookup and budget checks chosen explicitly.

The order of feedback versus GATE/TRIGGER denial means a route carrying both
risk flags returns the feedback error. This must be confirmed or changed
before implementation; tests must assert one deterministic result rather
than accept either.

### 14.8 Main-gate separation

The main-gates listed by the owner remain independent of the two validator
builds:

- PWM validation (G1);
- 13-patch engine-c render (G2);
- `tools/m55_patch_preflight.sh` (G3);
- 50,000-unique-patch TSan test (H3);
- FM-1 lock-free atomic check (T1).

Passing ASan/UBSan and `-O2` does not imply any of these gates passed.
Likewise, source preparation or a successful compiler invocation does not
change any release-checklist state.

### 14.9 Current implementation decision

Do not create a speculative route registry or choose route-mask semantics
silently. The baseline compatibility function provides technical legality,
not route verification evidence or policy approval. The next code change
should be made only after the route-mask meaning and registry data contract
are explicitly selected. The other report, formatting, base-prefix and
commit-eligibility invariants above can then be encoded and tested against
that frozen registry interface.

## 15. Main-gate source audit — PWM, 13 patches, preflight and TSan

**Audit date:** 2027-01-02 06:04 CET  
**Audited proposal head before this section:** `20c4a947382e72a12f275e8f544877098dbc9be4`  
**Status:** SOURCE INSPECTION ONLY / NO COMMAND EXECUTED

### 15.1 PWM mismatch is confirmed at source level

The exact proposal baseline contains a concrete WebPlayer/native-engine mismatch:

- `web/m55-worklet.js` declares 11 destinations, including
  `VCO1_PWM`, `VCO2_PWM`, and `VCO3_PWM`, and its renderer has explicit
  cases that alter the three oscillator pulse widths.
- `web/model.js` maps `VCO1.PW`, `VCO2.PW`, and `VCO3.PW` to those
  WebPlayer destination IDs.
- `engine-c/m55_dsp.h` declares only eight native destinations and has no
  PWM destination enum values.
- The native `m55_patch_t` does contain three base pulse-width parameters
  (`vco_pw[3]`), but that is not equivalent to a patchable CV destination.

Consequently, a WebPlayer LFO-to-PW cable can be legal and audible in the
JavaScript engine while having no corresponding native engine-c route ID.
This is a real cross-runtime capability gap, not evidence that native PWM
validation passes. G1 must remain blocked until the owner decides whether
PWM modulation is (a) WebPlayer-only and explicitly rejected by native
candidate validation, or (b) a separately designed native ABI/DSP extension.
The latter is outside this proposal's no-ABI-change boundary.

### 15.2 The 13 patch fixtures exist, but the current engine-c path does not render them

The exact branch contains 13 JSON files under `patches/`, including
`13-init.json`.

- `tools/build_patches.js` parses the JSON records and validates them with
  `web/model.js` `M55MODEL.validate()`, then generates
  `web/patches.js` and `docs/PATCH_LIBRARY.md`.
- `tests/patches.test.js` asserts 13 unique IDs, validates each patch,
  renders each patch through the JavaScript `M55.Engine`, checks audibility
  and checks that displayed patch cables affect sound. It also has a
  JavaScript LFO-to-PW effect test.
- The native `engine-c` test suite does not parse these JSON files and does
  not run the 13 fixture set through the native C renderer.

Therefore the existing JS tests are useful library and WebPlayer evidence,
but do not satisfy G2's direct native fixture validation or native render
evidence. A deterministic bridge is still required: either generate
C-compatible fixture records from the validated JSON in a reproducible build
step, or define and test a narrow interchange format. Do not hand-copy
13 patches into a separate C array without an automated parity check.

### 15.3 The preflight wrapper does not run the broader suite

The exact `tools/m55_patch_preflight.sh` calls only
`engine-c/build_and_test.sh`. That script builds and executes:

1. `test_m55_dsp_regression`
2. `modules/test_m55_902_984.c`
3. `modules/test_m55_911.c`

It does not invoke `engine-c/run_sanitizers.sh`, the 13-patch JavaScript
suite, or the standalone 50,000-iteration thread test. The wrapper's cleanup
list contains filenames for several tests not built by the delegated script;
that cleanup list is not proof of test coverage.

The separate `tests/run_all.sh` includes the engine-c
`run_sanitizers.sh` invocation, which in turn builds/runs ASan+UBSan and
TSan tests, but `tools/m55_patch_preflight.sh` does not call
`tests/run_all.sh`. The current G3 name and description must therefore
remain scoped to the three tests actually invoked by the wrapper until the
wrapper is deliberately expanded and verified.

### 15.4 Existing SPSC thread test is not the required unique-identity test

`engine-c/test_spsc_threads.c` already defines
`ITERATIONS = 50000` and concurrently pushes 50,000 events and 50,000
patch snapshots while the renderer drains both queues. The separate
`engine-c/run_sanitizers.sh` compiles this file with
`-fsanitize=thread -pthread` and runs it.

However, the current test only alternates `master_gain` between two values
and counts successful producer operations. It does not encode 50,000 unique
patch identities, assert each identity exactly once, or verify strict FIFO
identity order. Its final checks are producer counts, not a consumer-side
sequence ledger.

Thus it is a useful existing concurrency smoke test, but it does not yet
satisfy the stronger H3 contract in this proposal. Extend the production-path
test with a lossless identity representation and consumer-side sequence
verification before claiming the 50,000-unique-snapshot gate. Also capture
the exact TSan toolchain, full output and exit status; merely finding the
script in the tree is not execution evidence.

### 15.5 Gate status after source inspection

No commands were run during this audit. No gate status changes:

- G1 PWM boundary: NOT VERIFIED (source mismatch identified).
- G2 13-patch native validation/render: NOT VERIFIED (JS coverage exists;
  native fixture bridge/render evidence absent).
- G3 patch preflight: NOT VERIFIED (scope discrepancy documented).
- H3 50,000 unique TSan snapshots: NOT VERIFIED (existing test lacks unique
  identity/FIFO assertions).
- H1/H2: NOT VERIFIED pending the exact raw validator build and runtime logs.
- T1 FM-1 lock-free check: NOT VERIFIED; no target toolchain/runtime command
  was run.

These findings are source-audit results only. They are not test results and
do not authorize ABI changes, queue changes, merge, flash or release.


## 16. Audit van het aangeleverde C11-header-skelet

**Datum:** 2027-01-02  
**Status:** CONTRACTREVIEW / SOURCEVERIFICATIE / GEEN IMPLEMENTATIE OF BUILD

### 16.1 Canonieke engine-include en patchvorm geverifieerd

De exacte baseline `d9aaad41b8e04cef414bef512988ea83ebb64688` is opnieuw rechtstreeks gecontroleerd in `engine-c/m55_dsp.h`.

- `M55_MAX_CABLES` is canoniek gedefinieerd als `12`; er is geen lokale fallback nodig of gewenst.
- `m55_patch_t` bevat `uint8_t cable_count` en `m55_cable_t cables[M55_MAX_CABLES]`.
- `m55_cable_t` bevat exact `uint8_t src`, `uint8_t dst`, `m55_sig_type_t sig_type`, `float amount` en `bool enabled`.
- De bron-, doel- en signaal-enums zijn `m55_src_t`, `m55_dst_t` en `m55_sig_type_t`; hun count-constanten zijn `M55_SRC_COUNT`, `M55_DST_COUNT` en `M55_SIG_COUNT`.

Daarom is `#include "m55_dsp.h"` correct wanneer de drie validatorbestanden in `engine-c/` staan en de build vanuit de repository-root `-Iengine-c` gebruikt. De voorgestelde `const m55_patch_t *approved_base`-vorm is voldoende om de goedgekeurde basisprefix en zijn count aan te leveren: de count komt uit `approved_base->cable_count`. Een tweede onafhankelijke `base_count`-parameter zou redundant zijn en kan inconsistent raken. Bij een lege basis mag `approved_base == NULL`; bij een niet-lege basis niet.

### 16.2 Technische compatibiliteit versus strikte semantiek

De exacte baseline-implementatie van `m55_cable_compatible()` is gecontroleerd in `engine-c/m55_dsp.c`.

De validator moet deze oracle eerst gebruiken om technische incompatibiliteit vast te stellen. Alleen daarna mag registry-/strict-modebeleid een technisch compatibele route semantisch afwijzen. De tests moeten dus afzonderlijk aantonen:

1. **Technisch incompatibel:** `m55_cable_compatible()` retourneert false; validator wijst af als ongeldige/incompatibele route.
2. **Technisch compatibel, semantisch niet toegestaan:** `m55_cable_compatible()` retourneert true, maar strict policy wijst bijvoorbeeld GATE/TRIGGER af met `M55_VAL_ERR_GATE_TRIGGER_DENIED`.

Een GATE/TRIGGER-fixture uit de tweede categorie mag niet als technische incompatibiliteit worden gelabeld. De baseline accepteert GATE en TRIGGER voor VCF cutoff, VCA gain en LFO rate wanneer de bron tot LFO, EG1 of TRIG1 behoort. Dat technische feit verleent op zichzelf geen rendererbewijs of strict-modegoedkeuring.

### 16.3 Bevindingen op het aangeleverde skelet

Het skelet is een bruikbaar startpunt, maar kan nog niet als bevroren headercontract gelden:

- **Error-enum drift:** de skeletnamen wijken af van de eerder vastgelegde minimumset (`NULL_ARG` tegenover `NULL`, `NON_FINITE` tegenover `INVALID_AMOUNT`, `ROUTE_LOOKUP` tegenover de afzonderlijke registry-fouten). Kies één definitieve enumset en gebruik die identiek in validator, formatter en tests.
- **Budgetweergave:** de statusregel toont steeds `M55_VAL_MAX_EXTRA_BUDGET`, terwijl `policy.max_extra_budget` een lagere effectieve limiet kan instellen. Leg vast of de statusregel de globale maximumcapaciteit of de effectieve policy-limiet toont. Voor operationele diagnose verdient de effectieve limiet de voorkeur; daarvoor moet de helper de policy ontvangen of moet het report de gebruikte limiet opslaan.
- **Null-reportweergave:** `ERR_NULL` als formatterliteral is aanvaardbaar, maar moet expliciet als formatterstatus worden gedocumenteerd en hoeft geen alias van een enumlid te zijn. Het gedrag moet exact getest worden.
- **Route-mask:** `EXT_DSP_DIFF` is in het voorstel als informatief aangeduid, maar de allowed-mask/consistentiesemantiek is nog niet door de eigenaar gekozen. Niet opnemen in de definitieve enum of `KNOWN_MASK` voordat is bepaald of informatieve verschillen überhaupt in `route_mask` thuishoren.
- **Evidence-ID:** `const char *evidence_id` heeft een onduidelijke levensduur en maakt callbackresultaten afhankelijk van geleende opslag. Voorkeur: vaste, begrensde char-array in de route-info, met verplichte NUL-terminatie en expliciete maximale lengte. Als pointervorm behouden blijft, moeten eigenaarschap en geldigheidsduur contractueel worden vastgelegd.
- **Report-consistency:** `extra_remaining = 9` blijft uitsluitend een formatterfixture. Consistentie moet de budgetrelatie toetsen tegen de daadwerkelijk gebruikte limiet en de aantallen; commit-eligibility moet inconsistentie of elk niet-OK errorlid blokkeren.
- **Base-cable equality:** vergelijk uitsluitend de vijf semantische velden; geen `memcmp` over structpadding. Valideer eerst dat beide counts binnen 12 liggen en dat alle bedragen eindig zijn. Daarna numerieke floatgelijkheid; +0.0f en -0.0f gelden als gelijk.
- **Foutvoorrang:** structurele fouten vóór registrylookup; daarna lookup-/state-/flagfouten; daarna BLOCKED; daarna strict feedback; daarna strict GATE/TRIGGER; daarna experimental opt-in en evidence. Dit maakt de voorgestelde feedback-voor-GATE/TRIGGER-voorrang deterministisch, maar blijft een voorstel totdat de eigenaar deze volgorde bevestigt.
- **Formatterlinkage:** `static inline` statusregel die `m55_val_err_name()` aanroept is linkbaar als de functie in één C-module wordt gedefinieerd en extern gedeclareerd blijft. Definieer haar precies één keer in `m55_val_patch_validate.c` (of een expliciet gekozen formattermodule); plaats geen niet-`static` definitie in de header. De bestaande uitgebreide formatter mag niet als “ongewijzigd” worden beschouwd voordat zijn exacte baseline-locatie en signature zijn aangetoond.

### 16.4 Aanbevolen canonieke drie-bestandenindeling

Voor de eerstvolgende implementatiestap wordt voorgesteld alle drie bestanden in `engine-c/` te plaatsen:

- `engine-c/m55_val_report.h`
- `engine-c/m55_val_patch_validate.c`
- `engine-c/test_m55_val_validate.c`

De build wordt vanuit de repository-root uitgevoerd met `-Iengine-c`; test- en implementatiebron includen `"m55_val_report.h"`, en de header includet `"m55_dsp.h"`. De testlinkregel bevat zowel `test_m55_val_validate.c` als `m55_val_patch_validate.c`. Er wordt geen root-level kopie of alternatieve include-route onderhouden.

### 16.5 Status

Deze audit verifieert de genoemde baseline-structvelden en de compatibiliteitsoracle op broncode. Er zijn geen bestanden toegevoegd of gewijzigd door deze sectie, geen compiler- of runtimecommando's uitgevoerd en geen checkliststatussen aangepast. H1/H2 blijven NOT VERIFIED; G1–G3, H3 en T1 blijven eveneens NOT VERIFIED.


## 17. Eigenaarbeslissing — route-mask en contractvolgorde

**Beslissing ontvangen:** 2027-01-02 06:04 CET  
**Status:** CONTRACTBESLISSING VASTGELEGD / IMPLEMENTATIE EN TESTS NOG NIET UITGEVOERD

### 17.1 Betekenis van route_mask

De eigenaar heeft bevestigd dat `route_mask` uitsluitend een samenvatting van drie beleidsklassen is:

| Bit | Betekenis |
|---|---|
| `M55_VAL_ROUTE_EXPERIMENTAL` | Minstens één beoordeelde route valt onder experimental policy |
| `M55_VAL_ROUTE_FEEDBACK` | Minstens één beoordeelde route draagt feedback/cycle-risk |
| `M55_VAL_ROUTE_GATE_TRIGGER` | Minstens één beoordeelde route draagt GATE/TRIGGER-semantiek |

De exacte bitposities en namen moeten in de header éénmalig worden gedefinieerd; er mogen geen vierde beleidsbitten of kabel-/destination-bitmapbetekenissen worden toegevoegd. De toegestane maskerset is exact de OR van deze drie bits. Elk onbekend bit maakt het report inconsistent en blokkeert commitgeschiktheid.

EXT1/EXT2-afwijking tussen de renderer in `dsp-c` en `engine-c` staat buiten `route_mask`. Deze afwijking hoort in een afzonderlijk diagnostisch/metadata-veld (bijvoorbeeld renderer-difference flags), zodat informatieve cross-renderer metadata geen beleidsbit of routeklasse wordt. De precieze veldnaam en codering worden in het headercontract vastgelegd; het veld mag niet meetellen in `M55_VAL_ROUTE_MASK_ALLOWED`.

### 17.2 Report- en formatterinvarianten

- `m55_val_report_consistent()` toetst uitsluitend de formele reportinvarianten, waaronder bekende errorwaarden, bekende route-maskbits, geldige booleans en budget-/countrelaties.
- De formatter drukt de aangeleverde velden af en herberekent `extra_remaining` niet.
- Een bewust inconsistente fixture, waaronder `extra_remaining = 9`, is uitsluitend een formattertest. Zij mag niet als consistente reportfixture of commitbewijs worden gebruikt.
- Formattertests en consistentietests blijven afzonderlijke testgroepen. Een formatter moet inconsistente data veilig kunnen tonen zonder deze te repareren of stilzwijgend te normaliseren.

### 17.3 Registry- en evidencecontract

De registry gebruikt één vaste callback-signature die in de header wordt gedeclareerd en in implementatie en tests ongewijzigd wordt gebruikt. De callback is read-only, levert route-info via een expliciete outputparameter en gebruikt een expliciete contextpointer. De exacte typedef/parameterlijst wordt vóór het toevoegen van de drie C-bestanden als één canonieke API vastgelegd.

De evidence-ID is begrensd en levensduur-stabiel: geen pointer naar tijdelijke of geleende opslag. Gebruik een vaste char-array in de route-info, met verplichte NUL-terminatie en bounded validation. Een lege, te lange of niet-beëindigde ID is ongeldig waar renderer-verificatie vereist is.

Fail-closed geldt voor:
- ontbrekende callback;
- callback failure;
- onbekende registry-state;
- onbekende routeflags;
- ontbrekende/ongeldige evidence bij een route die renderer-verified moet zijn.

### 17.4 Deterministische foutprioriteit

De validator hanteert deze prioriteit, zodat gecombineerde fouten altijd dezelfde foutcode opleveren:

1. Structurele fouten: pointers, cable counts, base-prefix, disabled cables, enumranges, finite/bounded amounts en budget/capacity.
2. Registry/lookup: callback ontbreekt of faalt.
3. Ongeldige registry-state of routeflags.
4. `BLOCKED`.
5. Strict feedback-policy.
6. Strict GATE/TRIGGER-policy.
7. Experimental opt-in.
8. Evidence/verificatie-eis.

Als een route tegelijk feedback- en GATE/TRIGGER-risico draagt, geeft strict mode dus `M55_VAL_ERR_FEEDBACK_DENIED` terug. Een afwijzing retourneert nooit `false` met `M55_VAL_OK`; iedere false-return krijgt een specifieke niet-OK-foutcode.

### 17.5 Commitgrens

Commitgeschiktheid is uitsluitend waar wanneer:
- het report consistent is;
- `report.error == M55_VAL_OK`;
- de kandidaat via de bestaande `m55_engine_try_set_patch()` wordt aangeboden.

Er komt geen tweede SPSC-queue. Deze validator/commit-wrapper voert geen SAVE, flash of persistent-bank-write uit. Een succesvolle validatie is geen bewijs van queue-publicatie; queue-full blijft een afzonderlijke wrapper-uitkomst.

### 17.6 Statusregel en byte-exacte tests

De compacte statusregel blijft formatter-only en wordt byte-exact getest, inclusief:
- `cap == 0`;
- `cap == 1`;
- kleine/truncerende buffers;
- null report en null buffer;
- exact aantal geschreven/vereiste bytes en NUL-terminatie.

`m55_val_err_name()` krijgt precies één definitie in de C-implementatie en een veilige fallback voor onbekende enumwaarden. De statusregel gebruikt de vastgelegde formatterconventie en mag reportvelden niet herberekenen.

### 17.7 Bewijspoort en ongewijzigde onderdelen

De eigenaar heeft expliciet bepaald dat de drie checklists
`im_07cc0fa519881dba`, `im_60f61a26e958ae43` en
`im_7598ba05f5484275`, evenals `main` op
`d9aaad41b8e04cef414bef512988ea83ebb64688`, ongewijzigd blijven totdat
de ruwe ASan/UBSan- en afzonderlijke `-O2`-build/runlogs beschikbaar zijn.

Daarom geldt op dit moment:
- geen validator-C-bestanden toevoegen;
- geen checkliststatus aanpassen;
- geen wijziging aan `main`;
- geen gate als geslaagd markeren;
- ruwe stdout/stderr en exitcodes van beide build/runvarianten bewaren als bewijs.

De exacte callback-typedef, bitposities, renderer-difference-veldnaam/-codering en de definitieve report-layout moeten vóór de drie C-bestanden als één consistent headercontract worden bevroren. Deze resterende API-details zijn geen reden om de hierboven bevestigde beleidssemantiek opnieuw open te stellen.
