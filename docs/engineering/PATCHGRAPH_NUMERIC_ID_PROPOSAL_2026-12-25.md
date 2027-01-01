# PatchGraph numeric module/port ID proposal — v0.2

**Date:** 2026-12-25  
**Status:** proposal only; semantic registry owner-approved; numeric IDs NOT frozen  
**Owner direction:** preserve the complete `uint16_t` module-ID domain; module and port IDs are independent typed namespaces.  
**Related:** PATCHGRAPH_FIRST_SLICE_SEMANTIC_ENDPOINT_REGISTRY_2026-12-24.md and PATCHGRAPH_CONTRACT_V1_1.md

## 1. Scope

Candidate `uint16_t` identifiers for the approved first-slice inventory (eight modules, fourteen endpoints). No legacy `m55_src_t`/`m55_dst_t` values, signal enums, factory presets, renderer behavior or persisted patch formats are changed. This document proposes an initial mapping only; it does not freeze numeric identity or authorize implementation.

## 2. Identifier model

- `module_id` and `port_id` are separate, explicitly typed `uint16_t` fields and separate uniqueness namespaces.
- Both namespaces have the full nonzero range `0x0001..0xFFFF` available. In particular, module IDs are **not** restricted to 8 bits.
- A port definition carries its owning `module_id` explicitly. Ownership is never decoded from the numeric `port_id`.
- Numeric equality across namespaces is valid and has no identity implication: for example, module ID `0x0001` and port ID `0x0001` identify different typed objects.
- No bit packing, shifting, high-byte ownership convention or derivation of one ID from the other is used.
- IDs are not derived from array order, object iteration, labels, sorting or build-time layout.

This preserves the v1.1 contract: module IDs and port IDs are canonical unsigned 16-bit integers, while each port's `moduleId`/`module_id` field identifies its owning module.

## 3. Module IDs

The following values are the initial candidate assignments, not a limit on future module IDs.

| Module | Decimal | Hex |
|---|---:|---:|
| VCO1 | 1 | 0x0001 |
| VCO2 | 2 | 0x0002 |
| VCO3 | 3 | 0x0003 |
| NOISE | 4 | 0x0004 |
| MIX | 5 | 0x0005 |
| VCF | 6 | 0x0006 |
| VCA | 7 | 0x0007 |
| OUT | 8 | 0x0008 |

Future module IDs may use any unused value in the full `uint16_t` module namespace, subject to append-only/tombstone rules. They are not constrained to `0x00xx`.

## 4. Port IDs

Port IDs form their own independent `uint16_t` namespace. The owning module is specified by the separate Module column / `module_id` reference.

| Module | Endpoint | Direction | Scope | Port ID decimal | Port ID hex | Fan-in | Summing / aggregation |
|---|---|---|---|---:|---:|---:|---|
| VCO1 | AUDIO.OUT | OUT | PER_VOICE | 1 | 0x0001 | — | — |
| VCO2 | AUDIO.OUT | OUT | PER_VOICE | 2 | 0x0002 | — | — |
| VCO3 | AUDIO.OUT | OUT | PER_VOICE | 3 | 0x0003 | — | — |
| NOISE | AUDIO.OUT | OUT | GLOBAL | 4 | 0x0004 | — | — |
| MIX | IN1 | IN | PER_VOICE | 5 | 0x0005 | 1 | false / NONE |
| MIX | IN2 | IN | PER_VOICE | 6 | 0x0006 | 1 | false / NONE |
| MIX | IN3 | IN | PER_VOICE | 7 | 0x0007 | 1 | false / NONE |
| MIX | IN4 | IN | PER_VOICE | 8 | 0x0008 | 1 | false / NONE |
| MIX | AUDIO.OUT | OUT | PER_VOICE | 9 | 0x0009 | — | — |
| VCF | AUDIO.IN | IN | PER_VOICE | 10 | 0x000A | 1 | false / NONE |
| VCF | AUDIO.OUT | OUT | PER_VOICE | 11 | 0x000B | — | — |
| VCA | AUDIO.IN | IN | PER_VOICE | 12 | 0x000C | 1 | false / NONE |
| VCA | AUDIO.OUT | OUT | PER_VOICE | 13 | 0x000D | — | — |
| OUT | AUDIO.IN | IN | GLOBAL | 14 | 0x000E | 1 | false / VOICE_SUM |

All endpoints use AUDIO signal type. OUT.IN has one graph cable; VOICE_SUM describes aggregation of the per-voice stream, not multiple graph cables. The port IDs above are independent identifiers, not encodings of their module IDs.

## 5. Append-only rules

1. Never renumber or reuse a module ID within the module namespace.
2. Never renumber or reuse a port ID within the port namespace.
3. New modules receive an unused module ID from the full `uint16_t` module namespace; no 8-bit ceiling applies.
4. New ports receive an unused port ID from the full `uint16_t` port namespace. A port's owner is separately recorded in `module_id`.
5. Removed/deprecated IDs become tombstones in their own namespace and remain reserved.
6. A semantic change requires a new port ID and an explicit migration decision; changing module ownership also requires a new port identity and migration decision.
7. Numeric values may overlap between module and port namespaces; they must be unique within each namespace.
8. Never map these IDs onto legacy source/destination enums.
9. The global 12-cable patch limit is unchanged.

## 6. Required automated checks before freeze

- Exactly eight unique, nonzero `uint16_t` module IDs in the proposed first-slice inventory.
- Exactly fourteen unique, nonzero `uint16_t` port IDs in the proposed first-slice inventory.
- Module-ID uniqueness is checked only within the module namespace; port-ID uniqueness only within the port namespace.
- Every port references exactly one declared module through its explicit `module_id` field.
- No packed-ID/high-byte/low-byte relationship is assumed or tested.
- All endpoint names, directions, signal types, scopes and semantics match the approved registry exactly.
- Append-only compatibility snapshots independently prevent module-ID and port-ID reuse/reassignment.
- No legacy enum values, factory preset files or factory source-hash manifests change.
- C and JavaScript fixtures serialize and validate the same explicit module and port IDs.

## 7. Disposition

Candidate mapping only. The owner has directed preservation of the full `uint16_t` module-ID domain and independent typed module/port namespaces. This direction resolves the previous 8-bit truncation concern; it is **not** approval or freeze of the specific numeric assignments listed above.

After separate owner review of this v0.2 mapping, the exact values may be added to the canonical shared C/JS registry and fixtures with uniqueness and append-only tests. Until then production code must not depend on these candidate values.

No validator integration, renderer integration, merge, deployment or firmware activity is authorized by this proposal.
