# Issue #127 — legacy DSP diagnostics and v2 readiness gates

Date: 2026-12-22  
Repository: `d5vnphr62h-lang/moog55`  
Dedicated Draft PR: #128

## Scope and source identity

The issue's original evidence came from host-validation run #51028730697 on the System 55 Cabinet View branch. The relevant `dsp-c/` and `engine-c/` source files were compared on the current `main` and Cabinet View PR source. The implementations relevant to these three diagnostics are consistent across those refs.

The repository identifies:
- `dsp-c/` as the unchanged v0.3.1 reference implementation.
- `engine-c/` as the current C11 v2 firmware candidate, carrying the D1 filter and D2 voice-stealing corrections.

The fix is therefore enforced on `engine-c/`; the frozen `dsp-c/` reference is not silently rewritten.

## 1. Filter stability

The legacy sweep was changed from a count-only grep to full-line output. CI run #51065931040 reproduced exactly four saturated combinations, all at 22,050 Hz and 18,000 Hz cutoff:

| Sample rate | Cutoff | Resonance | Clamp hits | Maximum absolute state |
|---:|---:|---:|---:|---:|
| 22,050 Hz | 18,000 Hz | 0.00 | 380 / 800 | 2.000 |
| 22,050 Hz | 18,000 Hz | 0.50 | 800 / 800 | 2.000 |
| 22,050 Hz | 18,000 Hz | 0.90 | 800 / 800 | 2.000 |
| 22,050 Hz | 18,000 Hz | 0.96 | 800 / 800 | 2.000 |

No other legacy sweep combination reported saturation.

A separate gating test now runs the same 5 sample rates × 4 resonance values × 3 cutoff values against the calibrated default `engine-c/` path. It fails on any filter-state clamp hit or non-finite value and prints the exact rate, cutoff, resonance, and stage-hit count.

Result: **60 calibrated combinations passed with no saturation or non-finite state** in CI run #51065931040.

## 2. Voice ownership / stealing

The legacy diagnostic creates eight held notes (50–57), releases note 57, then sends note 90. The frozen `dsp-c/` allocator chooses the oldest voice without preferring the already-releasing voice:

- voice 0 becomes note 90 (gate 1, attack stage);
- voice 7 remains note 57 (gate 0, release stage).

That is inconsistent with the intended release-first contract. The v2 `engine-c/` allocator already implements:
1. first free/idle voice;
2. otherwise the oldest voice already in release;
3. otherwise the oldest held voice.

New gating tests assert both release-first behavior and the oldest-held fallback. CI result: **both ownership tests passed**.

No implementation change was needed in `engine-c/`; the missing part was an enforceable contract test. The legacy `dsp-c/` implementation remains unchanged as a historical reference.

## 3. C++ public-header boundary

The legacy `dsp-c/m55_dsp.h` includes C11 `<stdatomic.h>` in a C++ translation unit and fails under C++17 with `atomic_uint does not name a type`. This remains a legacy-only limitation.

The former v2 header tried to bridge this by substituting `std::atomic<unsigned>` for C `atomic_uint`. That compiles but does not establish a portable representation, alignment, or ABI equivalence between the C and C++ atomic types.

The v2 header now:
- exposes `m55_engine_t` as an incomplete/opaque type to C++;
- exposes the full engine layout only to C translation units, where C11 `atomic_uint` is used;
- retains the C-linkage API declarations.

The C++17 integration test compiles the engine and a static fixture in C, then compiles, links, and runs a C++ consumer that receives the C-owned handle and calls the C API. The C++ translation unit does not allocate, copy, inspect, or calculate the size/alignment of `m55_engine_t`.

Result: **C++17 C-API compile/link/run passed**. This validates C++ use of the C API through a C-owned object; it does not claim that C++ can instantiate the engine struct.

## Validation

CI run #51065931040 on PR #128 completed successfully:
- complete repository host test runner;
- legacy diagnostics printed for comparison;
- voice ownership assertions passed;
- 60-case calibrated filter stability assertions passed;
- C++17 C-owned opaque-handle compile/link/run passed;
- engine C regression tests passed;
- ASan/UBSan and ThreadSanitizer workflow passed;
- existing C/JavaScript parity checks passed.

## Remaining boundaries

- No changes to the frozen `dsp-c/` implementation.
- No firmware flash, deployment, stock mapping, factory preset, or license changes.
- No target FM-1 SDK compile or physical hardware validation is claimed.
- PR #128 remains Draft and unmerged.
