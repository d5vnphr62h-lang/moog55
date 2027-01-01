# Independent Audit — M55 Option 2 Audit Package

**Date:** 2026-12-23  
**Repository:** `d5vnphr62h-lang/moog55`  
**PR:** [#134](https://github.com/d5vnphr62h-lang/moog55/pull/134)  
**Audited branch head:** `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`  
**Base:** `main` at `1d26a9df839d86fc3f7d576098d504b62ca99c76`  
**Source package:** User-uploaded `M55_Option2_Gemini_Audit(1).zip`

## 1. Executive Verdict

**Provisional verdict: useful design and prototype package; not yet suitable as the implementation contract for the actual audio render graph.**

The ZIP is structurally intact. The three included code files are byte-identical to the corresponding files on the audited PR head (Git blob SHAs below). All nine graph tests pass locally. GitHub host validation on the same PR head also succeeded.

The core decision — the user creates the audio cables and those cables define the actual audio path, with no hidden default or normalization path — is clearly described. However, the current code does not implement that audio path. It only validates and sorts an abstract module graph.

**No merge, change to main, firmware flash or hardware deployment was performed.** Only this audit documentation and factual status corrections are being recorded on the existing Draft branch.

## 2. Integrity and Repository Consistency

ZIP integrity test: PASS.

The following files from the ZIP exactly match the PR head; the calculated Git blob SHA matches GitHub:

| ZIP file | Git blob SHA | Result |
|---|---|---|
| `src/web/m55-graph.js` | `124fdc26a25f8b6196482fdfb46743eb562cbefe` | Exact match |
| `src/tests/graph.test.js` | `9ce9a10f07c6e7d06d48cbd17c5e2b24b417defd` | Exact match |
| `src/tests/preset_baseline.js` | `ee8f34b43ca4fad4990f5a095eacbd3b937226b9` | Exact match |

### Package Error — Slot 7 Preset Source Hash

The ZIP lists the following for slot 7 / Modular FX:

`2595f26387dfe3890d0a7f06246d065eded4be7a`

The repository baseline contains:

`2595f26387dfe3890d7a06246d065eded4be7a`

The ZIP value was therefore copied incorrectly. Use the repository value as the reference. This is a documentation error in the supplied package; the source file in the PR baseline was not changed.

## 3. Checks Performed

### 3.1 Graph Validator

Command:

`node src/tests/graph.test.js`

Result: **9/9 tests passed**.

The tests cover:
- explicit AUDIO route and deterministic module order;
- independent CV and GATE edges;
- unknown source/destination;
- invalid direction;
- incorrect signal type;
- duplicate cable and same-module loop;
- directed cycle;
- configured capacity;
- invalid/duplicate port registration.

Additional manual probes reproduced the shortcomings in section 4.

### 3.2 GitHub Actions

For exact PR head `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`:

- Host validation run `51197764376`: **SUCCESS**.
- Job `C / JavaScript host tests`: all steps succeeded, including standalone bundle rebuild/verification and the full host test suite.
- Artifact `m55-protected-preset-baseline` was created.
- Pages run `51197764370`: build succeeded; deployment was skipped because the run came from a pull request.

This is host/CI evidence. It is not evidence of a physical FM-1 target build or real-time operation.

## 4. Findings — Graph Validator

### G-01 — Fan-in/Summing Is Not Validated

**Severity: high — blocker before use as a patch contract.**

The design documentation says that multiple cables to one audio input are allowed only when the port definition explicitly permits summing. The current port registry contains only `id`, `module`, `direction` and `signalType`. There is no `maxFanIn`, `allowSumming` or equivalent port rule.

A reproduction with two different AUDIO sources connected to the same MIX input returns `ok: true`. The validator therefore accepts fan-in without destination authorization.

**Required follow-up:** add explicit fan-in/summing metadata to the canonical port contract and validate it per destination. Add positive and negative tests, including mixer channels.

### G-02 — Capacity Defaults to Unlimited

**Severity: high — blocker before runtime integration.**

`maxCables` defaults to `Infinity`. A caller that forgets the option therefore gets no cable-capacity check. A probe with 40 unique, valid cables was accepted without `maxCables`.

The current capacity test does not prove correct behavior at the boundary: it sets `maxCables: 24` with only one cable. There is no test with exactly 24 and 25 unique cables.

**Required follow-up:** require the caller to provide capacity once the final patch contract is known; test 0, the exact maximum and maximum + 1. Define whether the limit is global, per voice or per patch. Do not choose a limit without RAM/CPU budget evidence.

### G-03 — Planner Output Drops Cable Metadata

**Severity: high if the result is used as an execution plan.**

For each cable, the function returns only `src`, `dst` and `signalType`. Fields such as `amount`/gain, enabled status and any cable identity are discarded.

That is acceptable only if the result is strictly a topological dependency list. It is unsafe if a later implementation step uses the object as the complete cable set or render instruction.

**Required follow-up:** explicitly document the result as a topology-only plan, or preserve a stable reference/index to the original cable data. The DSP runtime must retain gain/amount and any enabled semantics from the original patch data.

### G-04 — Voice/Module Scope Is Missing from the Registry Contract

**Severity: high for the planned per-voice architecture.**

The design requires explicit scope (per voice or global), but the current registry has no scope field. The planner therefore cannot prove that a connection stays within the intended voice/global boundaries.

**Required follow-up:** add scope to the canonical port/module definition and specify how a global module is planned across multiple voice graphs. Test cross-scope connections and voice isolation.

### G-05 — Invalid Options Can Throw an Exception

**Severity: low/medium.**

`validateAndPlan(registry, cables, null)` causes a `TypeError` when reading `options.maxCables`. Other API error cases return a structured error object.

**Required follow-up:** validate that options is an object or normalize null to an empty options object; add a test.

### G-06 — Deterministic Sorting Is Not Yet a C/JS Contract

**Severity: medium.**

JavaScript `.sort()` uses string ordering; a future C implementation will likely use `strcmp` or numeric module IDs. This may happen to match for current ASCII module names, but contractual equivalence is not defined.

**Required follow-up:** preferably use canonical numeric module IDs/order, or constrain and document module IDs as ASCII and define byte-wise sorting for both languages. Add a cross-language fixture.

### G-07 — Graph Test Matrix Is Incomplete

**Severity: medium.**

The nine tests are useful, but do not yet test:
- allowed versus forbidden fan-in;
- fan-out policy;
- exact maximum and maximum + 1 cables;
- null/invalid options;
- cable amount/gain and disabled/zero-amount semantics;
- scope (per voice/global);
- an empty graph with explicit proof that the future DSP output remains silent;
- a real bypass route (for example VCO → VCA → OUT without MIX/VCF).

The last two ultimately require DSP integration tests; the current validator cannot prove them.

## 5. Findings — Factory Preset Baseline

### P-01 — CI Artifact Is a Snapshot, Not Yet a Golden Regression Gate

**Severity: high for later preset migration.**

`tests/preset_baseline.js` creates hashes and metrics and uploads the JSON report as an artifact. The script:
- checks that there are 13 JSON files;
- validates each patch separately;
- renders the current patches and records source/render hashes;
- stops on non-finite output.

However, it does not compare source hashes against the 13 approved Git blob SHAs and does not compare render hashes against a previously approved golden baseline. It therefore creates a reproducible snapshot, but does not independently detect whether a factory patch has changed since the approved baseline.

Existing `tests/patches.test.js` checks, among other things, 13 patches and unique IDs, but does not replace comparison with the recorded source hashes.

**Required follow-up:** retain the successful run's artifact output for review. After explicit approval, pin the 13 source hashes and selected render baseline; add a test that blocks every unexpected change. Keep migration fixtures separate from the original factory JSON files.

### P-02 — Baseline Is Intentionally Dry DSP, Not the Full Output Chain

**Severity: informational; preserve the scope.**

The runner renders engine output before the separate FX/output chain. FX configuration is reported but not validated as complete post-FX audio output. The documentation correctly states this.

Use these hashes only as a dry-DSP reference. Preset preservation will later also require post-FX/output and, where possible, listening/hardware validation.

### P-03 — Repository Documentation Status Was Outdated

The baseline documentation said render fingerprints were still awaiting the CI run. The relevant host run has since succeeded and the artifact was created. This audit commit corrected the status to "artifact generated; contents not yet approved as the golden baseline."

## 6. Findings — Architecture and Implementation Status

1. The choice of fully explicit audio connections is consistently described: no hidden default route, no automatic normalization, and an unpatched input means no signal.
2. The 13 factory slots remain protected; favorites are UI quick selections only.
3. The two existing AUDIO-type cables in preset data are oscillator-FM modulation, not the main audio path.
4. Current `web/m55-graph.js` is only a control-thread validator/planner. It is not connected to the AudioWorklet or C engine.
5. This PR contains no C graph validator, C/JS parity, dynamic audio render graph or preset migration.
6. The FM-1 performance appendix is a test plan. There is no SDK target build, linker map or physical FM-1 real-time measurement.

**Correct status:** design decision recorded + JS graph prototype + successful host CI; actual freely patchable audio path not implemented; hardware capacity unknown.

## 7. Prioritized Follow-up Actions

1. Define the canonical port/module contract: numeric IDs, signal type, direction, per-voice/global scope, fan-in/summing, fan-out and capacities.
2. Revise the JS validator for G-01 through G-06; keep its output explicitly as a topology plan or preserve original cable metadata.
3. Extend tests with the missing cases in G-07.
4. Then implement a strict C11 validator/planner in `engine-c/` with caller-owned workspace; do not modify the frozen `dsp-c/` reference.
5. Run identical C/JS fixtures and compare error codes and exact module order.
6. Only then build the real C and JS audio graph; test empty patch = silence and bypass routes.
7. Pin the factory baseline after review and migrate the 13 presets only through separate fixtures and trace comparison.
8. Then run the FM-1 SDK build and physical target benchmark.

## 8. Governance and Scope

This audit consists of documentation and source inspection/test execution on the existing Draft branch. No engine code, factory preset, `main`, PR #125/#128/#129, license or hardware state was changed. PR #134 remains Draft and unmerged. `dsp-c/` remains frozen as the v0.3.1 reference.

## 9. Owner Decision and Implementation Follow-up — Contract v1.1

On 2026-12-23, the owner approved the normative contract in `docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`. This closes the architectural decision gaps G-01 through G-07. It does not retroactively change the findings about the earlier prototype revision.

| Finding | Owner-approved resolution |
|---|---|
| G-01 fan-in | Per-input `maxFanIn` (default 1) and `allowSumming` (default false); reject with `ERR_FANIN_LIMIT`. |
| G-02 capacity | Mandatory integer `maxCables` in 0..12; fixed `M55_MAX_CABLES = 12`, per patch across all voices. |
| G-03 metadata | Topology-only edge with original `cableIndex`; disabled omitted, zero amount/gain retained. |
| G-04 scope | Explicit PER_VOICE/GLOBAL scope; PER_VOICE→GLOBAL only at a registry-declared VOICE_SUM input. |
| G-05 options | Invalid/null/undefined JS options return `ERR_INVALID_OPTIONS`; C NULL options map to the same error. |
| G-06 ordering | Numeric uint16 `moduleId` min-selection in Kahn's algorithm; no string comparator. |
| G-07 tests | Shared JSON fixture source for JS and C11; empty-output and bypass are separate DSP integration gates. |

Implementation work is on this Draft PR branch. The current patchgraph code and tests must be evaluated against the exact PR head and CI run before any PASS claim. DSP integration tests, the actual render graph, factory-preset migration and hardware validation remain outside the scope of this validator implementation.
