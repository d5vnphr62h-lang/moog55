# PatchGraph numeric module/port ID proposal — v0.1

**Date:** 2026-12-25  
**Status:** proposal only; semantic registry owner-approved; numeric IDs NOT frozen  
**Related:** PATCHGRAPH_FIRST_SLICE_SEMANTIC_ENDPOINT_REGISTRY_2026-12-24.md

## 1. Scope

Candidate uint16 identifiers for the approved first-slice inventory (eight modules, fourteen endpoints). No legacy m55_src_t/m55_dst_t values, signal enums, factory presets, renderer behavior or persisted patch formats are changed. Numeric mapping requires separate owner approval.

## 2. Encoding

- Module IDs: 0x0001..0x0008.
- Port IDs: (module_id << 8) | local_port_ordinal.
- High byte identifies the owning module; low byte is a module-local ordinal.
- Local ordinals start at 0x01, are never reused or renumbered.
- All IDs are nonzero uint16. Module IDs and port IDs are distinct typed namespaces.

## 3. Module IDs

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

## 4. Port IDs

| Module | Endpoint | Direction | Scope | Decimal | Hex | Fan-in | Summing / aggregation |
|---|---|---|---|---:|---:|---:|---|
| VCO1 | AUDIO.OUT | OUT | PER_VOICE | 257 | 0x0101 | — | — |
| VCO2 | AUDIO.OUT | OUT | PER_VOICE | 513 | 0x0201 | — | — |
| VCO3 | AUDIO.OUT | OUT | PER_VOICE | 769 | 0x0301 | — | — |
| NOISE | AUDIO.OUT | OUT | GLOBAL | 1025 | 0x0401 | — | — |
| MIX | IN1 | IN | PER_VOICE | 1281 | 0x0501 | 1 | false / NONE |
| MIX | IN2 | IN | PER_VOICE | 1282 | 0x0502 | 1 | false / NONE |
| MIX | IN3 | IN | PER_VOICE | 1283 | 0x0503 | 1 | false / NONE |
| MIX | IN4 | IN | PER_VOICE | 1284 | 0x0504 | 1 | false / NONE |
| MIX | AUDIO.OUT | OUT | PER_VOICE | 1285 | 0x0505 | — | — |
| VCF | AUDIO.IN | IN | PER_VOICE | 1537 | 0x0601 | 1 | false / NONE |
| VCF | AUDIO.OUT | OUT | PER_VOICE | 1538 | 0x0602 | — | — |
| VCA | AUDIO.IN | IN | PER_VOICE | 1793 | 0x0701 | 1 | false / NONE |
| VCA | AUDIO.OUT | OUT | PER_VOICE | 1794 | 0x0702 | — | — |
| OUT | AUDIO.IN | IN | GLOBAL | 2049 | 0x0801 | 1 | false / VOICE_SUM |

All endpoints use AUDIO signal type. OUT.IN has one graph cable; VOICE_SUM describes aggregation of the per-voice stream, not multiple graph cables.

## 5. Append-only rules

1. Never renumber or reuse a module or port ID.
2. New modules receive the next unused module ID.
3. New ports receive the next unused local ordinal within their module.
4. Removed/deprecated IDs become tombstones and remain reserved.
5. A semantic change requires a new endpoint ID and an explicit migration decision.
6. Never derive IDs from array order, object iteration, labels or build-time sorting.
7. Never map these IDs onto legacy source/destination enums.
8. The global 12-cable patch limit is unchanged.

## 6. Required automated checks before freeze

- Exactly eight unique, nonzero uint16 module IDs.
- Exactly fourteen unique, nonzero uint16 port IDs.
- Every port references one declared module.
- Each port ID high byte equals its module ID; low byte is a nonzero ordinal.
- No duplicate local ordinal within a module.
- All endpoint names and semantics match the approved registry exactly.
- No legacy enum values, factory preset files or factory source-hash manifests change.
- A compatibility snapshot prevents accidental ID reuse or reassignment.

## 7. Disposition

Candidate mapping only. After owner review, the exact mapping may be added to the canonical shared C/JS registry and fixtures with uniqueness and append-only tests. Until then production code must not depend on these candidate values.

No validator integration, renderer integration, merge, deployment or firmware activity is authorized by this proposal.
