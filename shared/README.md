# Shared M55 contracts and data — draft v1

This branch is based directly on repository `main` commit `57f751e243279c70ab8019894f67b6fb1c527db6`, not on PR #196 or any firmware feature branch.

## Ownership boundary

This directory contains declarative data and interchange contracts only. It must not import or depend on WebPlayer runtime code (`web/model.js`, `web/m55-worklet.js`, `web/ui.js`), firmware/native implementation (`firmware/`, `engine-c/`, `dsp-c/`), or either project's branch, build system or release workflow.

WebPlayer and FM-1 firmware each own their implementation-specific validators, parameter descriptors, DSP, storage and tests. Both may validate against these shared files.

## Patch data snapshot

`patches/factory/` contains 35 persistent factory records: the 32 audited records from PR #195 plus three song-inspired records at indices 34–36. Indices 1–12 and 14–36 are persistent factory slots; index 13 remains reserved for `patches/working/13-init.json`, the RAM-only INIT working patch. The schema maximum index is 36. This is a shared-data contract update, not proof of firmware storage, enumeration or WebPlayer import.

The records must be copied without normalizing patch payloads or changing names, IDs, cables, parameter values or sequencer contents. WebPlayer-only sound variants and display metadata must be preserved exactly.

## Contract status

- `contracts/patch.schema.json`: structural JSON Schema for patch interchange.
- `contracts/module-ids.json`: known stable module IDs observed in the WebPlayer model and patch records. Presence does not assert runtime implementation.
- `contracts/parameter-ids.json`: initial parameter-ID inventory.
- `contracts/parameter-registry.json`: WebPlayer-proposed parameter types, units, ranges and enum values; firmware review is pending and these values are not yet normative across runtimes.
- `contracts/port-registry.json`: WebPlayer-observed source/destination IDs and signal compatibility; cross-runtime mapping is pending. WebPlayer currently allows 12 patch cables, which must not be reduced to match another runtime without an explicit decision.
- `contracts/preset-aliases.json`: explicit WebPlayer display aliases and candidate firmware names; candidate names are not identity equivalence.
- `contracts/sequencer-pattern.schema.json` and `contracts/moog-960.schema.json`: separate Pattern Seq and Moog 960 data models.
- `contracts/patch-transfer.schema.json`: versioned import/export envelope.

## Required next contract work before v1 freeze

1. Confirm every module and port ID against both runtime projects.
2. Add normative parameter type, unit, min/max/default, enum values, quantization and migration rules. Do not copy ranges blindly from one runtime.
3. Define typed audio/CV/gate/trigger port compatibility, fan-in/fan-out and graph-cycle semantics.
4. Define Pattern Seq and Moog 960 field ranges, timing semantics and persistence independently.
5. Define patch import/export envelope, migration and unknown-field policy.
6. Add independent schema/conformance tests in WebPlayer and firmware workflows.

The JSON Schema is intentionally structural at this stage. It does not claim that all historical modules or ports are implemented in either product.
