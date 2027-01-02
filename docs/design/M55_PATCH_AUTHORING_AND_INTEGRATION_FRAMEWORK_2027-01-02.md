# M55 Patch Authoring and Cross-Platform Integration Framework

**Date:** 2027-01-02  
**Status:** Design proposal / Draft review  
**Scope:** Moog Modeler 55 patch library, WebPlayer and native FM-1 firmware  
**Non-goals:** Merge to main, firmware flash, release, deployment, DSP feature implementation or licence change.

## 1. Executive decision

Adopt one canonical, implementation-neutral M55 patch record and generate platform-specific representations from it. A patch is authored once. The WebPlayer and firmware remain independent products with independent DSP implementations, but consume the same stable patch identity and the same authored parameter, cable, sequencer, ARP, 960 and provenance data.

The shared record is the source of truth; generated JavaScript and C tables are build products and must never be edited by hand. Runtime support is determined by explicit platform capability registries, not by assuming that a field accepted by JSON Schema is implemented by every runtime.

The first delivery should be deliberately incremental: document and test the contract before changing existing generators or moving existing patch assets. Do not combine a patch-bank expansion, schema migration and DSP feature work into one change.

## 2. Repository findings and current split

The inspected work establishes these facts:

- `tools/build_patches.js` reads `patches/*.json`, calls `M55MODEL.validate()`, and generates `web/patches.js` plus `docs/PATCH_LIBRARY.md`.
- `web/model.js` derives both the DSP engine patch (`toEngine()`) and the LCD cable view (`connections()`) from patch data. Preserve this single-description principle: a displayed cable must correspond to behavior the renderer actually executes.
- PR #200 introduced `shared/contracts/` and `shared/patches/factory/` as an implementation-neutral contract/data layer. Its registries were explicitly proposals pending runtime review; they must not be treated as already frozen runtime truth.
- PR #221 adds three sequencer-only corrections in `shared/patches/factory/`.
- PR #222 extends that shared factory set to 35 records (indices 1–12 and 14–36; index 13 remains reserved for RAM-only INIT) and raises the shared JSON schema index ceiling to 36.
- PR #224 ports seven existing sequencer changes to a WebPlayer candidate, but deliberately does not port the three new factory records.
- The current WebPlayer generator does not read `shared/patches/factory/`. Therefore, shared factory records are not automatically present in `web/patches.js`.
- The firmware integration candidate PR #196 has a separate generator, `firmware/generate_factory_patches.py`, which reads numbered `patches/*.json`, generates `firmware/app/factory_patches.c` and `factory_aux.c`, and currently asserts exactly 32 persistent factory records plus a separate `13-init.json`. It also enforces a 12-cable firmware limit, FM-1 display-name length, supported endpoint mappings, 16 patterns, supported sequencer/ARP rates and bounded values.
- PR #196 records a 32-factory / 8-user-slot firmware bank with INIT as a RAM-only work buffer. Its host validation, persistence workflow and target package evidence are branch-specific; they do not prove that the 35-record shared directory has been integrated into that firmware candidate or physically accepted on an FM-1.

**Conclusion:** there are currently at least two patch authoring/consumption paths. This is the main source of duplicate work and false assumptions about integration. A schema-valid shared patch is not necessarily WebPlayer-ready, firmware-ready, bank-installable or physically validated.

## 3. Target architecture

### 3.1 One canonical source

After a controlled migration, use `shared/patches/factory/*.json` as the canonical factory source and a clearly separated shared user/import area for non-factory records. INIT remains a separate RAM-only template, not a factory record and not a persistent bank slot.

Do not immediately delete or repurpose `patches/*.json`. During migration, compare records by stable ID and parsed content, document every alias/index mapping, and make the old directory either:
1. a temporary compatibility input with an explicit deprecation date; or
2. generated output from the canonical shared source.

There must be only one place where a human edits a given patch. Never permit two independently editable copies.

### 3.2 Build pipeline

```text
shared patch JSON + versioned registries
                 |
                 v
        patch validator / compiler
        - structural schema
        - semantic parameter checks
        - cable/port compatibility
        - capability requirements
        - bank/index constraints
        - sequencer / ARP / 960 contracts
                 |
          +------+------+
          |             |
          v             v
   WebPlayer target   Firmware target
   JS patch data      generated C tables
   model/UI/DSP       DSP/app/storage
          |             |
          +------+------+
                 v
       integration manifest + report
       IDs, versions, support status,
       generated hashes, validation evidence
```

The two renderers remain independent. The shared layer defines data meaning and stable identity; it does not make the JavaScript engine a firmware dependency or the C engine a WebPlayer dependency.

### 3.3 Stable identity and bank location

Every record has an immutable `id`. Display name and numeric slot are mutable metadata and must not be used as identity.

Keep separate concepts:
- `id`: stable patch identity;
- `index`: factory ordering/legacy interchange location where needed;
- `bank_slot`: actual device storage location, assigned by a bank manifest;
- `aliases`: old display names or legacy IDs;
- INIT: a RAM work buffer, never a factory slot.

The bank manifest, not the patch record, decides which compatible factory IDs are installed in a particular firmware build. This allows a larger library than the physical bank without claiming that every library item is on-device.

## 4. Patch record contract

Retain the existing useful fields and provenance model, then add only fields needed to make cross-platform behavior explicit.

Required concepts:

| Area | Contract |
|---|---|
| Identity | schema version, stable ID, display name, aliases |
| Provenance | HISTORICAL / RECONSTRUCTION / INSPIRED, sources, stated facts, reconstruction decisions |
| Sound | typed parameters with canonical units |
| Graph | modules and typed cables with stable port IDs |
| Performance | sequencer, ARP and Moog 960 data |
| Effects | explicit effect parameters and effect requirements |
| Controls | macro parameter IDs; labels/default positions only after a versioned macro contract exists |
| Compatibility | required capabilities, not hand-maintained claims that a target is supported |
| Lifecycle | draft/reviewed/approved/deprecated metadata outside runtime-critical fields where possible |

Canonical units must be explicit and consistent: seconds, hertz, cents, normalized 0..1 values, MIDI note numbers, BPM and typed signal amounts. Conversion to display units or fixed-point firmware values happens in target adapters, not by changing the source record.

Unknown fields should fail validation unless a schema version explicitly permits them. Version migrations must be deterministic and tested with fixtures.

## 5. Capability matrix and support calculation

Maintain a machine-readable capability manifest per target, for example:

- `shared/capabilities/webplayer.json`
- `shared/capabilities/fm1-firmware.json`

Each declares supported parameter IDs, modules, port endpoints and typed route combinations, effects, sequencer modes, ARP modes, 960 features, maximum cable count, bank capacity and relevant name/storage constraints.

A patch declares its requirements. The validator computes target support:

- `SUPPORTED`: every required capability is present and all target limits pass;
- `UNSUPPORTED_FEATURE`: a required effect/module/behavior is absent;
- `UNSUPPORTED_LIMIT`: bank, cable, name, memory or storage limit fails;
- `NEEDS_REVIEW`: semantics or mapping are not yet proven;
- `INVALID`: structural or semantic contract fails.

Do not silently approximate unsupported chorus, tremolo, square-wave semantics, macro default values or other missing behavior. If an approximation is deliberately approved, record it as an explicit target mapping with its own test and user-visible qualification.

Current known examples from PR #222:
- Chorus requested by SHINE ON and CARS has no native processor in the current shared format/runtime.
- The current `macros` array contains parameter IDs; it does not encode macro labels plus default positions.
- Autobahn square-wave intent is currently mapped to a 50% pulse because the current model has no separate square enum.
These are real feature/mapping decisions, not fields that should be hidden by a permissive schema.

## 6. Patch authoring workflow

A new patch should follow this repeatable sequence:

1. **Create identity and brief.** Assign a unique ID, proposed display name, sound category, playing instructions and provenance status.
2. **Capture intent.** Record source facts separately from reconstruction choices. For song-inspired work, use original arrangement cues rather than note-for-note copyrighted transcriptions.
3. **Choose supported modules.** Select only modules and controls in the current canonical registry; list missing requirements explicitly.
4. **Build the sound.** Set oscillator, mixer, noise, filter, envelope, VCA, modulation, FX and cable data.
5. **Add performance data.** Add sequencer/ARP/960 content only where required. Keep all 16 pattern slots structurally valid where the contract requires a 16-pattern bank.
6. **Run one-patch validation.** Structural schema, ranges, unique IDs, cable route semantics, required capabilities and bank/name limits.
7. **Generate both targets.** Produce WebPlayer and firmware outputs from the same source record; never hand-copy `seq` or sound parameters between directories.
8. **Run targeted conformance.** Confirm the new patch loads and renders on every target marked SUPPORTED. Unsupported targets must report the reason and omit the patch from that target bank.
9. **Review audio.** Record a listening/owner acceptance result separately from numerical/schema validation.
10. **Promote.** Only reviewed and target-compatible records enter the relevant bank manifest. No automatic bank activation merely because a JSON file exists.

## 7. Minimal test strategy

The objective is to avoid repeating the full project regression suite for a data-only patch addition without weakening the engine's safety guarantees.

### Tier P — every patch change (fast)

- JSON parses and validates against the pinned schema.
- Stable ID is unique; index/slot assignments do not collide.
- Parameter IDs exist and values/units/ranges are valid.
- Module IDs and cable endpoints exist.
- Typed cable routes are allowed by the target route registry.
- Cable count, name length, bank capacity and persistent-memory constraints pass for each target.
- Sequencer: active pattern index, 16 pattern slots, 16 step records per pattern, valid note/gate/accent ranges, BPM/rate/gate/swing.
- ARP and 960 structures and ranges are valid.
- Required capabilities are supported or an explicit unsupported status is emitted.
- A patch diff report identifies exactly which semantic sections changed.

### Tier I — every target integration change (fast/medium)

- Generate target outputs deterministically from the source record.
- Verify generated files are up to date (no hand-edited generated output).
- Load/instantiate the changed patch in the WebPlayer model and firmware factory harness where supported.
- Render a bounded deterministic note/sequence fixture and assert finite output, non-silence where expected, bounded peak/RMS and no invalid engine state.
- Verify displayed WebPlayer graph connections are derived from the same effective connections used by the engine.
- Compare source and generated target identity, parameter mapping and sequencer data using stable IDs.

### Tier R — only when engine, schema, registry, generator or shared runtime semantics change

Run the existing full WebPlayer, C engine, JS/C parity, sanitizers, MIDI, transport, storage/persistence, simulator, target-build and release-gate suites appropriate to the changed layer.

A patch-only edit must not trigger unrelated DSP/MIDI/transport regression suites unless its requirements exercise a behavior not covered by the Tier P/I harness. Changes to a shared contract or generator always trigger broader conformance because they can affect every patch.

### Evidence rule

A green test means only what it actually ran. Schema validity is not proof of sound quality, firmware target support, persistent bank capacity, device enumeration, BLE/MIDI behavior or physical FM-1 acceptance. Reports must list exact commit SHA, changed patch IDs, target, test command and outcome.

## 8. Required generator/compiler behavior

Introduce a single command-line entry point, proposed interface:

```sh
node tools/m55-patch.js validate --all
node tools/m55-patch.js validate --id shine-on-you-crazy-diamond
node tools/m55-patch.js build --target webplayer
node tools/m55-patch.js build --target firmware
node tools/m55-patch.js report --all
```

The command should:
- load canonical records and versioned registries;
- perform structural and semantic validation;
- compute target support from capability manifests;
- generate target artifacts deterministically;
- emit a machine-readable JSON report plus a human-readable Markdown summary;
- include source record hashes and generated artifact hashes;
- fail closed on missing mappings, unsupported required features or stale generated artifacts.

The existing `tools/build_patches.js` and `firmware/generate_factory_patches.py` should initially become thin compatibility wrappers around the shared compiler or remain as target adapters invoked by it. Avoid two validators with subtly different rules.

## 9. Bank capacity and migration gate

Do not conflate library size with installed factory-bank size.

Known baselines:
- Older WebPlayer/firmware bank work established protected factory slots, user slots and a separate INIT work buffer.
- PR #196's firmware integration candidate describes 32 factory patches and 8 user slots, with INIT RAM-only.
- PR #222's shared directory contains 35 factory records, with indices 1–12 and 14–36; index 13 is reserved for INIT and is not one of those records.

Before installing all 35 in firmware, prove:
1. `M55_FACTORY_PATCH_COUNT` and every dependent table/loop/index are updated coherently.
2. `factory_patches.c` and `factory_aux.c` are generated for exactly the selected bank manifest.
3. Patch names fit the FM-1 display and all cable/parameter mappings are implemented.
4. Persistent factory/user storage layout and settings-bank migration remain safe.
5. RAM/flash budget and target build pass.
6. Factory render harness covers every installed patch.
7. Preset enumeration, save/restore, INIT isolation and corruption recovery pass.
8. The package SHA-256 is recorded and independently verified.
9. Physical FM-1 acceptance is performed separately after explicit owner authorization.

A 35-record shared JSON directory or schema maximum of 36 is not evidence that the physical bank can store or enumerate 35 factory patches.

## 10. Sequencer-specific authoring contract

The current 16-step song work demonstrates why a reusable contract is valuable. For each changed pattern, record and test:
- BPM, rate, gate and swing;
- active pattern index;
- pattern length;
- all 16 note values;
- all 16 gate values;
- all 16 accent values;
- total pattern-bank size and preservation of untouched pattern slots.

When only a sequencer is being corrected, assert that the parsed non-`seq` portion of the patch is unchanged. This protects oscillator, filter, envelope, FX, macros, ARP, cables and 960 data without requiring the author to manually review every field.

Do not add a new factory record just to test a sequencer idea; use a candidate/user record until its identity, bank index and target compatibility are approved.

## 11. Proposed implementation phases

| Phase | Deliverable | Acceptance gate |
|---|---|---|
| 0. Inventory | Reconcile `patches/*.json`, `shared/patches/factory/*.json`, WebPlayer candidates and firmware bank | One record per stable ID; no unreviewed content loss |
| 1. Contract freeze | Versioned schema, parameter/port/effect/capability registries | WebPlayer and firmware owners review semantic meanings |
| 2. Validator | Structural + semantic + capability validator and per-patch report | Existing 32/35 records classified without silently changing data |
| 3. Single-source generators | WebPlayer JS and firmware C generation from canonical records | Deterministic outputs and exact identity parity |
| 4. Targeted CI | Tier P/I on patch-only changes; Tier R on contract/runtime changes | Demonstrated reduction in unrelated test execution, with fail-closed checks |
| 5. Bank reconciliation | Explicit factory manifest and user-slot/INIT mapping | 35-patch capacity proven or smaller compatible bank selected |
| 6. Controlled migration | Remove duplicate authoring paths; keep generated compatibility artifacts only | No drift, no duplicate IDs, rollback documented |

## 12. Immediate blockers and next actions

1. Reconcile PR #200 shared records with PR #196's firmware-first `patches/*.json` generator and bank model. They are separate branches and currently describe different integration boundaries.
2. Resolve the 32-versus-35 factory capacity decision. Keep INIT RAM-only; do not reuse index 13.
3. Port the new 34–36 records through the firmware generator only after the target bank/capacity and all unsupported feature decisions are resolved.
4. Bring the WebPlayer generator onto the canonical shared records; PR #224 currently ports seven existing sequencer changes but not the three new patches.
5. Add machine-readable WebPlayer and firmware capability manifests, with source-backed route and parameter coverage.
6. Add the one-patch validator and deterministic per-target generation before asking for new patch briefs.

## 13. Owner and release boundaries

This document is a design proposal. It does not merge PRs, change the default branch, deploy Pages, alter licensing, build or flash a firmware release, or declare physical hardware acceptance. Keep implementation in reviewable Draft PRs. Any firmware flash, merge to main or release requires separate owner approval.
