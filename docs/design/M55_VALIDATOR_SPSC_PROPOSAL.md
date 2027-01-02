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
assert(line[sizeof(line) - 1u] == '\\0' || strlen(line) < sizeof(line));
printf("UI: %s\\n", line);

/* Truncation: return the full required length, not cap - 1. */
char tiny[12];
int t = m55_val_report_status_line(&rep, tiny, sizeof(tiny));
assert(t >= (int)sizeof(tiny));
assert(tiny[sizeof(tiny) - 1u] == '\\0');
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
