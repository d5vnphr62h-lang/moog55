# M55 Patchgraph Contract v1.1

**Date:** 2026-12-23  
**Status:** Owner-approved architecture contract; implementation in progress  
**Scope:** `web/m55-graph.js` and the strict C11 planner in `engine-c/m55_graph.c`  
**Parent design:** `docs/architecture/PATCHABLE_AUDIO_PATH_DESIGN.md`

This document translates the owner-approved v1.1 decisions G-01 through G-07 into the shared JavaScript/C11 contract. It defines graph validation and topology planning only. It does not implement the DSP render graph.

## 1. Fixed limits and identifiers

- `M55_MAX_CABLES = 12`. This is frozen to the current engine-c baseline.
- `maxCables` is mandatory at every public validation call and must be an integer in the inclusive range `0..12`.
- The cable limit applies to the complete patch cable array, shared across all eight voices. The implementation treats disabled records as occupying a saved cable-array slot; they are excluded from active topology but do not bypass the patch storage limit.
- Port IDs and module IDs are canonical unsigned 16-bit integers (`uint16_t`).
- Module labels are presentation metadata only. They are never used for graph identity or ordering.
- Signal values are AUDIO=0, CV=1, GATE=2, TRIGGER=3.
- Scope values are PER_VOICE=0 and GLOBAL=1.

## 2. Canonical port registry

Each port definition contains:

| Field | Contract |
|---|---|
| `id` / `port_id` | Unique uint16 endpoint ID |
| `moduleId` / `module_id` | Canonical uint16 module ID |
| `direction` | `in` or `out` |
| `signalType` / `signal_type` | AUDIO, CV, GATE or TRIGGER |
| `scope` | PER_VOICE or GLOBAL |
| `allowSumming` / `allow_summing` | Defaults to false |
| `maxFanIn` / `max_fan_in` | Defaults to 1; valid range 1..255 |
| `aggregation` | Optional; currently only VOICE_SUM on an input port |

An input with `allowSumming=false` accepts at most one active incoming cable. An input with `allowSumming=true` accepts up to `maxFanIn` active incoming cables. A registry that sets `maxFanIn > 1` while summing is disabled is invalid.

## 3. Cable records and planned edges

The source patch cable array remains authoritative for all DSP parameters.

- A cable with `enabled === false` is omitted from the executable topology. It does not participate in fan-in or cycle detection.
- `amount === 0` or `gain === 0` does not remove a cable from topology. The runtime reads the original source patch and applies the zero value.
- Every planned edge contains exactly:
  - `cableIndex`: original zero-based index in the source cable array;
  - `srcPortId`;
  - `dstPortId`;
  - `signalType`.
- The planner does not copy, interpret, normalize or mutate `amount`, `gain`, `enabled`, or other DSP parameters. Runtime code reads them from the original patch using `cableIndex`.

### Cable index and permutation clarification

`cableIndex` is a source-array position, not a persistent cable identity. Reordering the source array necessarily changes that index. Therefore permutation tests compare identical semantic edges (`srcPortId`, `dstPortId`, `signalType`) and identical `moduleOrder`; each returned `cableIndex` must resolve to the matching cable in that particular source array. Requiring the numeric `cableIndex` itself to remain unchanged across permutations would contradict its definition as an original-array index.

## 4. Scope and VOICE_SUM

Allowed source-to-destination scope transitions:

| Source | Destination | Result |
|---|---|---|
| PER_VOICE | PER_VOICE | Allowed; remains within the same voice |
| GLOBAL | GLOBAL | Allowed |
| GLOBAL | PER_VOICE | Allowed; read-only broadcast |
| PER_VOICE | GLOBAL | Rejected with `ERR_SCOPE_MISMATCH`, except for a destination explicitly declared `VOICE_SUM` |

`OUT.IN` is explicitly declared as a `VOICE_SUM` destination. The planner contains no hidden OUT special case: it accepts the transition because the canonical destination-port registry declares the aggregation property. The DSP runtime performs voice summation only at ports declared `VOICE_SUM`.

## 5. Validation API and errors

### JavaScript

`validateAndPlan(registry, cables, options)` requires an options object with a valid `maxCables`.

- `options === null`, `undefined`, a non-object, an array, a missing `maxCables`, or an out-of-range/non-integer value returns exactly:
  `{ ok: false, error: 'ERR_INVALID_OPTIONS' }`.
- Public validation must not leak a `TypeError` for invalid options.
- Successful results contain `ok: true`, `edges`, and `moduleOrder`.
- Failed validation returns `ok: false` and a stable error string; cable-specific errors may include the source `cableIndex`.

### C11

The C API requires a non-NULL `m55_graph_options_t`; NULL options return `M55_GRAPH_ERR_INVALID_OPTIONS`. The C error-name mapping uses the same `ERR_...` strings as JavaScript. All planning scratch storage is supplied through `m55_graph_workspace_t`; the planner performs no heap allocation.

Shared validation errors include invalid options/registry/cable, unknown source/destination, direction, signal type, duplicate cable, same-module connection, cycle, capacity, fan-in limit and scope mismatch. C additionally reports null pointers and insufficient caller workspace.

## 6. Deterministic topological order

Kahn's algorithm uses only canonical numeric `moduleId` ordering:

- At each step, select the un-emitted zero-indegree module with the lowest uint16 module ID.
- No string sorting, locale-sensitive comparison or `strcmp` is used.
- Parallel port-level edges between the same pair of modules count as one module dependency for indegree calculation.
- Planned edges are returned in a stable numeric order: source module ID, destination module ID, source port ID, destination port ID. `cableIndex` remains the source-array reference carried by each edge.
- Cycle detection remains module-level and therefore conservative for v1; port-level internal dependency modeling is outside this validator version.

## 7. Shared test contract

The source of truth is `tests/fixtures/patchgraph_v1_1.json`. JavaScript tests consume it directly. The C fixture header is generated from that same JSON file by `tests/generate_patchgraph_fixtures.js`; it is not maintained independently.

Required validator coverage:

1. Fan-in rejected by default and accepted only with explicit summing and a sufficient maximum.
2. Fan-out from one output to three distinct inputs.
3. Capacity zero, exact capacity and capacity plus one.
4. Null/undefined options in JavaScript and NULL options in C; no TypeError.
5. Disabled cables omitted; zero-amount cables retained; original cable indices preserved.
6. Global broadcast, ordinary PER_VOICE-to-GLOBAL rejection, and explicit VOICE_SUM acceptance.
7. Parallel edges from one source module to distinct destination ports accepted.
8. Deterministic module order and semantic edge identity under cable-array permutation, with each cableIndex resolving against its own source array.

The next DSP integration phase separately requires:

9. Empty graph: zero cable connections produce an exact `0.0f` output.
10. Bypass: `VCO1.OUT → VCA.IN → OUT.IN` produces the same output whether or not MIX/VCF modules are present in the registry.

Tests 9 and 10 are not validator tests and are not claimed as implemented by this contract/planner change.

## 8. Implementation boundaries

- JavaScript validator: `web/m55-graph.js`.
- C11 validator/planner: `engine-c/m55_graph.h` and `engine-c/m55_graph.c`.
- C11 scratch storage is caller-owned; no `malloc`, `calloc`, `realloc` or free in the planner.
- `dsp-c/` remains frozen.
- This planner is not yet connected to the JS AudioWorklet or C DSP render path.
- No factory patch migration, DSP render-path change, firmware flash or hardware claim is part of this phase.
- PR #134 remains Draft and unmerged; `main` and all 13 protected factory patches remain unchanged.
