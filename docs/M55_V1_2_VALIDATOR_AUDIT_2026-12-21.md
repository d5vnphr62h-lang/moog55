# M55 v1.2 Validator: Re-Audit After A2-1…A2-4 (2026-12-21)

Author: Claude. Base: branch `claude/m55-v1-2-a2-corrections-2026-12-21` (on top of #118 `80d80f7`). Script: `web/m55-v1-2/a2/audit_probe_2026-12-21.mjs` (🟢 executed, Node v22, exit 0). Probe outcomes are factual; the "assessment" column is my judgment.

## Confirmed Rejections (🟢)

String `schemaVersion`, unknown port, GATE↔TRIGGER mismatch, duplicate route (same or different ID), audio cycle (including across two modules), `amount` as a string, more than 24 modules, more than 64 routes, and modules/routes not being arrays.

## Remaining Gaps (🟢 behavior measured; assessment is my judgment)

| # | Probe | Current behavior | Assessment |
|---|---|---|---|
| V1 | CV warning "cycle/bounded modulation not fully modelled" | Appears on every patch with at least one CV route; no current registry module has both CV-in and CV-out, so a CV cycle cannot currently exist | Misleading warning; actual cycle detection is needed only once a module has both CV-in and CV-out |
| V2 | Parameters: unknown name (`cutoff` on 911_EG), text value, value outside physical range (`attack:-5`, `decay:1e9`), nested objects (including NaN), `__proto__` key | All accepted | Registry has no parameter schema; requires a decision on per-module parameter ranges (source: manuals, ❓) |
| V3 | SWITCH_ROUTE with `switchId: 42` (number) | Accepted | String type check is inexpensive; validation against real switches must wait for switch registry |
| V4 | `amount` on AUDIO route (0.5) | Accepted | Semantics undefined (VCA-like level?); decide whether amount applies only to CV |
| V5 | Fan-out: one CV output to two inputs without 994 Dual Multiples | Accepted | ❓ Whether System 55 permits this without a multiple has not been checked against a source |
| V6 | Module ID `__proto__`, ID with leading spaces/100+ characters, `patch.id` of 5,000 characters | Accepted | `__proto__` is currently safe (Map/Set) but may break elsewhere (simulator UI, JSON storage using ordinary objects); define ID format, e.g. `^[a-z][a-z0-9_]{0,31}$` |
| V7 | Patch without OUT_BUS, empty patch, unconnected module | Accepted, no warning | A "no audible output" warning is inexpensive and useful |
| V8 | Unknown fields on patch/module/route | Silently ignored | Decide reject versus warn (prevents typos such as `coupleing`) |
| V9 | 65 routes on one input | 61 identical error lines | Deduplicate/truncate error messages |
| V10 | Registry | Not deeply frozen (`ports` on modules are mutable); three `planned` ports on the `implemented` 921B (intentional; strict mode catches them) | `deepFreeze` is inexpensive |

Registry consistency (🟢 checked): all signals, directions, couplings and `aggregation.inputPorts` reference existing items; `driverFor` exists; no coupling on outputs except 921A (planned).

## Not Measured

Two of my initial probes were invalid (CV cycle without routes, strict mode with incorrect parameters) and are not counted. Simulator UI behavior was not tested. No hardware testing.

## Proposed Order (for the Owner)

1. V6 (ID format) and V3 (type of `switchId`): small changes, no historical source needed.
2. V1, V7, V9, V10: warnings and error format; no sources needed.
3. V2, V4, V5, V8: first decide whether the registry receives a parameter/signal schema.
