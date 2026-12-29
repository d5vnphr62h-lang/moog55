# Draft audit — M55 17-preset bundle (schema 1, mono v1)

**Status:** DESIGN / SOURCE REVIEW DRAFT — not accepted as a firmware patch bank  
**Date:** 2026-12-29  
**Input:** owner-supplied `m55_17_presets_bundle.md` (435,025 UTF-8 characters; 26,367 lines)  
**Reviewed base:** `claude/m55-base-2026-12-28`, roadmap issue #168 records the current checked code head as `440a947d42e776f10116b230745e0513a9c5450a`.  
**Scope:** documentation and static audit only. No patch JSON, generated bundle, production code, test runner, storage layout, license, firmware or hardware state is changed.

## 1. Executive finding

The supplied Markdown contains **17 syntactically valid JSON preset objects**. All 17 have the expected top-level fields, unique IDs, names and indices 16–32. Each has four macro target strings, sixteen sequencer pattern objects, a 3×8 S960-shaped data structure and mono mode (`params.poly=false`).

That is a successful **JSON parse and structural inventory**, not proof that the presets pass the repository's patch validator, load into the current engine, render correctly, or are suitable for FM-1 storage.

**HOLD — do not import these as factory slots or write them to FM-1 storage.** The current repository's documented canonical persistent bank is 16 entries (factory 1–12 + user 1–4), with INIT in RAM only. The bundle indices 16–32 are outside that documented bank and must not be reinterpreted as storage object numbers or user slots. The existing `docs/M55_PRESET_BANK_DECISION_PR105_PR106.md` is the controlling storage contract until explicitly superseded by an owner decision.

A second material correction: every one of the 17 bundle entries has `origin.status = INSPIRED`. The bundle does **not** encode 14 HISTORICAL/RECONSTRUCTION entries plus 3 historical additions. Its origin records consistently describe new settings inspired by named sounds, and state that no original preset data or melody was copied. The heading/description “14 known + 3 historical” therefore does not match the actual JSON metadata.

## 2. Bundle parse and inventory

| Bundle index | Preset ID | Name | Cables | Macro targets | Patterns | Filter res |
|---:|---|---|---:|---:|---:|---:|
| 16 | `m55-velvet-lead` | VELVET LEAD | 1 | 4 | 16 | 0.25 |
| 17 | `m55-sweep-bass` | SWEEP BASS | 1 | 4 | 16 | 0.68 |
| 18 | `m55-brass-stab` | BRASS STAB | 1 | 4 | 16 | 0.22 |
| 19 | `m55-bright-pulse` | BRIGHT PULSE | 1 | 4 | 16 | 0.18 |
| 20 | `m55-punch-brass` | PUNCH BRASS | 1 | 4 | 16 | 0.34 |
| 21 | `m55-oct-pulse` | OCT PULSE | 1 | 4 | 16 | 0.30 |
| 22 | `m55-seq-noise` | SEQ NOISE | 2 | 4 | 16 | 0.58 |
| 23 | `m55-airy-arp` | AIRY ARP | 2 | 4 | 16 | 0.44 |
| 24 | `m55-acid-drive` | ACID DRIVE | 1 | 4 | 16 | 0.76 |
| 25 | `m55-motor-bass` | MOTOR BASS | 1 | 4 | 16 | 0.15 |
| 26 | `m55-baroque-plk` | BAROQUE PLK | 1 | 4 | 16 | 0.28 |
| 27 | `m55-nasal-lead` | NASAL LEAD | 1 | 4 | 16 | 0.42 |
| 28 | `m55-storm-noise` | STORM NOISE | 1 | 4 | 16 | 0.62 |
| 29 | `m55-dark-drone` | DARK DRONE | 1 | 4 | 16 | 0.48 |
| 30 | `m55-snh-bleeps` | SNH BLEEPS | 1 | 4 | 16 | 0.55 |
| 31 | `m55-filter-ping` | FILTER PING | 1 | 4 | 16 | 0.92 |
| 32 | `m55-rotor-pulse` | ROTOR PULSE | 1 | 4 | 16 | 0.45 |

Static checks performed against the supplied file:
- 17 JSON code blocks; all 17 parse successfully.
- IDs, names and indices are unique; indices are contiguous 16–32.
- All entries declare `schema: 1`, `params.poly: false`, four macro targets and sixteen patterns.
- Each pattern has sixteen step records. Pattern `len` values observed are 4, 8 or 16; the 16-step storage shape is consistent, but active playback semantics still need validator/runtime tests.
- Cable count is 1 for 15 presets and 2 for SEQ NOISE and AIRY ARP. No entry exceeds the engine's declared maximum of 12 cables.
- The S960-shaped object is present in all 17 entries; all three 8-stage rows and the eight stage values are zero in every entry. These are currently empty/default S960 data, not populated three-row sequences.
- No placeholder `replace_with_...` hashes occur in the full bundle. The separately pasted schema-1 test-vector example nevertheless contains placeholder hash strings and is not executable evidence.

## 3. Source-verified compatibility boundaries

The inspected C engine header `engine-c/m55_dsp.h` defines:
- `M55_MAX_CABLES = 12`;
- three VCOs, mono/poly engine mode, LFO, EG, VCF, VCA, noise and FX parameter structures;
- explicit source/destination/signal enums and `m55_cable_compatible()`;
- FX fields for drive, delay and reverb.

The inspected `engine-c/m55_dsp.c` sanitizes core values, including:
- oscillator base frequency 1–10,000 Hz; fine tuning −100..+100 cents; pulse width 0.05..0.95; FM index 0..16;
- LFO rate 0.01–30 Hz; pitch/amp modulation 0..2;
- ADSR times 0.0005–10 seconds (attack), 0.001–10 seconds (decay/release); sustain 0..1;
- cutoff 20–18,000 Hz; resonance 0..0.96;
- VCA gain 0..2; noise mix and oscillator mix 0..2;
- cable amount −1..+1 and filtering through the explicit cable compatibility function.

The bundle's observed core values appear within these C sanitization ranges, including the highest filter resonance (0.92), LFO rate (14.5 Hz), LFO pitch depth (0.45), noise mix (1.4) and oscillator mix values. This is only a numerical range comparison. It does not prove that the JSON loader maps every field correctly or that the Web model and C engine interpret all values identically.

The C cable API does **not** use the bundle's string endpoint format directly: the JSON endpoints must be resolved through the repository's model/loader mapping before `m55_cable_compatible()` can validate them. In particular, do not infer cable validity merely because the bundle contains one or two cable objects.

## 4. Important compatibility gaps and risks

### 4.1 Storage/index contract — BLOCKING

The repository's `docs/M55_PRESET_BANK_DECISION_PR105_PR106.md` specifies:
- exactly 16 persistent patches: factory 1–12 and user 1–4;
- INIT is a separate RAM-only working buffer;
- UI selection positions are 1–12 factory, 13 INIT, 14–17 user 1–4;
- the four user storage object bases remain fixed.

The supplied indices 16–32 do not fit that bank. The file names these as a “Factory Library Expansion”, but the bundle does not provide an approved bank migration, new storage map, or separate external-library contract. **Treat indices 16–32 as bundle-local identifiers only** until the owner selects an explicit destination architecture. Do not write them into factory/user storage.

The repository's generated patch library and bank decision documents also show historical patch-library state that should not be silently overwritten. A future import must reconcile the current factory inventory against the exact target HEAD, rather than assuming that a list of 17 entries can be appended.

### 4.2 Origin/provenance mismatch

All 17 JSON objects declare `INSPIRED`. Their origin metadata describes reconstructed parameters/cables/macros/sequence/arp/fx/S960 fields and says no original preset data or melody was copied. This is internally consistent with an inspired-original-patch classification, but inconsistent with describing the set as “14 known + 3 historical”. Preserve the per-entry metadata; correct the bundle-level description or provide source-backed provenance for any different classification. Do not relabel an entry HISTORICAL based only on a sound title.

### 4.3 Macros

Each preset contains four macro target strings. The inspected C patch structure has no four-macro table or macro target binding API. The supplied notes themselves classify macro display/binding as metadata or incomplete. Therefore macro count is **structurally present**, but macro execution and FM-1 control binding are **not source-proven** by this audit. Each target must be resolved against the actual UI/model parameter registry and then tested end-to-end before a macro is called implemented.

### 4.4 Sequencer and ARP

Sixteen patterns are present per preset and each contains sixteen step records. The bundle's notes state that sequencer and arpeggiator operation is routed through transport. This audit has not established that the schema-1 JSON loader consumes all sixteen patterns, that pattern selection `seq.pat` is correctly mapped, or that the complete sequencer/ARP state is represented in the C firmware path. The current System 55 gap document explicitly distinguishes the FM-1 16-pattern sequencer from the real Moog 960. Keep these separate.

The all-pattern step count is structurally regular, but a full test must validate note, gate and accent domains, rests, pattern lengths, swing, transport start/stop, clock changes, pattern switching and deterministic state reset. Do not call this 960 parity.

### 4.5 S960-shaped data

All entries carry `s960` with three rows of eight zero values, eight zero stage modes, ranges `[4,4,4]`, chain enabled, and per-patch clock/gate/root fields. Since the row and stage arrays are all zero, the data currently represents a default/empty 960-shaped record, not meaningful programmed S960 content. The repository's existing S960 implementation has documented limitations (including row/chain behaviour); a populated data structure is not proof of full 960 hardware semantics.

### 4.6 Historical modules and patch graph

The supplied notes explicitly classify the 914 bank, 904B high-pass, full 960 row-3 timing/962 chain, real S-trigger 911 contour, and macro bindings as metadata or incomplete. The repository's `docs/SYSTEM55_GAP.md` also distinguishes implemented digital approximations and FM-1 extensions from historical hardware fidelity. No preset should be advertised as implementing these historical modules simply because their labels or fields appear in JSON.

The current engine header exposes a constrained cable source/destination set; the project gap document says the PatchGraph is not yet a fully free production audio graph. Therefore the bundle's module lists are descriptive metadata unless each module and connection is demonstrated in the production renderer.

### 4.7 Filter Ping high-resonance case

FILTER PING sets resonance to 0.92, close to the engine clamp of 0.96. This is within the numerical clamp, but the supplied note correctly identifies it as requiring local saturation/stability testing. Existing repository filter-stability tests are not evidence that this exact preset, with its exact input level, cutoff, envelope and modulation, has been exercised. Add a dedicated render test for this preset and record finite output, bounded internal state, peak/RMS and recovery behaviour at supported sample rates. No stability claim is made here.

### 4.8 FX and playback

The C engine defines drive, delay and reverb parameters, but the presence of an `fx` object is not proof that every effect subfield is consumed by the target firmware path. The schema loader, engine queue update and renderer must be traced and tested together. Likewise, the `play` string is user guidance, not a reproducible sound-quality or musical-performance result.

## 5. Schema-1 test-vector fragment

The example vector uses:
- `schemaVersion: 1`, `model: "m55-mock-light"`;
- `patternsCount: 16`;
- four normalized macros;
- `patchHash: "sha256:replace_with_fixture_hash"`;
- `stateHash: "sha256:replace_with_expected_state_hash"`;
- `slot: "patch_01"`.

The two hash values are literal placeholders, so the vector cannot be used as a known-answer test. The model identifier is a mock-light model, not an asserted FM-1 firmware identity. The example slot name also does not correspond to bundle indices 16–32. Before implementation, define a canonical fixture identity and hash algorithm (canonical JSON serialization, field ordering, number formatting and excluded volatile fields), define the state serialization, and specify whether the test is for the mock model, browser model, C host engine or firmware build. A schema declaration alone does not establish compatibility.

## 6. Required next validation steps

1. **Resolve destination first (owner decision).** Keep the bundle external/preview-only for now, or define a separate library namespace. Do not map indices 16–32 into the existing 16-entry persistent bank.
2. **Run the repository's actual schema validator** against the 17 objects using the exact target HEAD. Record each validation error, not just a combined pass count. The current build script `tools/build_patches.js` validates `patches/*.json` with `web/model.js`; the supplied Markdown bundle is not automatically included in that input set.
3. **Validate semantic domains** for every parameter, cable endpoint/type/amount, FX field, macro target, sequencer step, ARP field and S960 field. Report clamping or dropped fields as incompatibilities, not silent success.
4. **Trace loader-to-engine mapping** for all fields and compare browser model and C engine behaviour. Explicitly identify fields that are metadata-only or have no firmware representation.
5. **Add known-answer tests** with real fixture and state hashes, plus malformed/missing/unknown field tests and stable round-trip tests.
6. **Run all 17 presets through deterministic render tests** at the supported sample rates and test mono note ownership, sequencer/ARP transport, FX, reset and state persistence. Add a dedicated FILTER PING 0.92 stability test.
7. **Hardware validation remains separate** and requires an identified firmware build, full backup/rollback plan, and actual FM-1 testing. No host result substitutes for this.

## 7. Evidence ledger

| Claim | Status | Basis / remaining work |
|---|---|---|
| 17 JSON objects parse | SOURCE-VERIFIED (bundle) | Static parse of all 17 fenced JSON blocks |
| IDs, names, indices unique and contiguous 16–32 | SOURCE-VERIFIED (bundle) | Static inventory |
| 4 macro targets per entry | SOURCE-VERIFIED (bundle) | Presence only; binding unproven |
| 16 patterns × 16 steps per entry | SOURCE-VERIFIED (bundle) | Shape only; playback semantics unproven |
| 1/2 cable counts within max 12 | SOURCE-VERIFIED (bundle + C header) | Endpoint compatibility still requires loader mapping and validation |
| Core numeric values within inspected C clamp ranges | SOURCE-VERIFIED (bundle + C source) | Does not prove schema mapping or sound parity |
| Presets pass `web/model.js` validator | UNVERIFIED | Run exact-head validator |
| All cables resolve to valid engine endpoints | UNVERIFIED | Trace mapping and run validator |
| Macros work on UI/FM-1 controls | NOT IMPLEMENTED / UNVERIFIED | Binding implementation and end-to-end tests required |
| 16-pattern playback parity in C firmware | UNVERIFIED | Trace transport/loader path and test |
| Real 960 three-row behaviour | NOT PROVEN | Current rows are zero/default; implementation has documented limitations |
| Historical 914/904B/real 911 behaviour | NOT IMPLEMENTED per supplied notes | Metadata is not implementation |
| FILTER PING stable at resonance 0.92 | UNVERIFIED | Dedicated preset render/stability test required |
| FM-1 storage compatibility | BLOCKED | Bundle indices conflict with canonical bank contract |
| Physical FM-1 operation | HARDWARE-PENDING | No physical run performed |

## 8. Change boundary

This document is a draft audit only. It does not:
- add or replace any file under `patches/`;
- regenerate `web/patches.js` or `docs/PATCH_LIBRARY.md`;
- change the 16-patch persistent storage contract or object IDs;
- implement macros, S960, historical modules, FX or new patch-loader behaviour;
- change licenses, merge a PR, flash firmware or claim hardware validation.

Related documents:
- `docs/M55_PRESET_BANK_DECISION_PR105_PR106.md` — canonical bank/storage decision.
- `docs/SYSTEM55_GAP.md` — historical module and implementation boundary.
- `docs/PATCH_LIBRARY.md` — generated current patch inventory; do not hand-edit.
- `docs/drafts/904a-ladder-reference-validation.md` — separate 904A reference-validation draft.
