# Factory Preset Baseline Inventory — M55 Pocket

**Baseline source:** `main` at commit `1d26a9df839d86fc3f7d576098d504b62ca99c76`  
**Inventory date:** 2026-12-23  
**Status:** Source inventory recorded; CI render fingerprints generated in artifact `m55-protected-preset-baseline` on host validation run `51197764376` (PR head `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`); artifact contents have not yet been approved or pinned as the golden baseline.  
**Protection:** All 13 slots remain preserved and immutable during analysis and migration.

## 1. Library Decision

All 13 existing factory patches remain in the library. Any later choice to show six patches as favorites or quick selections is a presentation/selection decision in the UI only. The other seven remain accessible, keep their slot numbers and must not be deleted, renamed or overwritten.

## 2. Source Inventory

The SHA below is the Git blob SHA of the unchanged JSON file at the stated baseline commit. It identifies the exact source content.

| Slot | Preset | Provenance status | Modules | Stored cables | AUDIO type |
|---:|---|---|---:|---:|---:|
| 1 | LUCKY MAN | HISTORICAL | 9 | 0 | 0 |
| 2 | TOMITA CHOIR | HISTORICAL | 10 | 1 | 0 |
| 3 | FRANKEN SWOOSH | HISTORICAL | 9 | 1 | 0 |
| 4 | POP CORN | RECONSTRUCTION | 9 | 1 | 0 |
| 5 | ALIEN DRONE | INSPIRED | 12 | 2 | 1 |
| 6 | MONO GLIDE | INSPIRED | 10 | 1 | 0 |
| 7 | MODULAR FX | INSPIRED | 12 | 3 | 1 |
| 8 | ENGINE IN G | INSPIRED | 11 | 0 | 0 |
| 9 | LEAD SEQ | INSPIRED | 11 | 1 | 0 |
| 10 | EPIC BRASS | INSPIRED | 10 | 1 | 0 |
| 11 | KARN EVIL 9 SEQ | RECONSTRUCTION | 9 | 2 | 0 |
| 12 | TD SCHULZE SEQ | RECONSTRUCTION | 12 | 2 | 0 |
| 13 | M55 INIT | INSPIRED | 9 | 1 | 0 |

**Total:** 13 presets, 16 stored cables: 2 AUDIO-type oscillator-FM cables and 14 CV cables.

## 3. Critical Finding: This Is Not Yet a Freely Patchable Audio Path

The two cables with signal type AUDIO are:
- Slot 5: `VCO2.OUT -> VCO1.FM`;
- Slot 7: `VCO3.OUT -> VCO2.FM`.

These are oscillator-FM/modulation connections, not routes through the 984 mixer, 904A filter, 902 VCA and OUT. The current patch data contains no explicit AUDIO route between those main modules. The audible signal path is still largely determined by the existing internal engine order and parameter arrays (`mix[]`, `noiseMix`).

This is the baseline that the new architecture must change. Migration will add explicit audio cables; the original schema-1 files remain available as historical source fixtures.

## 4. Exact Source Identities

| Slot | File | Git blob SHA |
|---:|---|---|
| 1 | `patches/01-lucky-man.json` | `3dd1e1ada47c1fb8f388411f96636279381df538` |
| 2 | `patches/02-tomita-choir.json` | `f4314d158c022475e3dd9bc907602a0b3350b611` |
| 3 | `patches/03-frankenstein.json` | `0d22b3ef24ba6fca4d09f0e3932306af3ea485b3` |
| 4 | `patches/04-pop-corn.json` | `a94d03aa939ebba274d0f6e7ed755e0783c102e5` |
| 5 | `patches/05-jarre-alien-drone.json` | `b182c0c80880fda8f4669c11b7ee2ce5939351ba` |
| 6 | `patches/06-jarre-mono-glide.json` | `9a57557ea9061638dcc7a11667dea0c9c763b179` |
| 7 | `patches/07-jarre-modular-fx.json` | `2595f26387dfe3890d0a7f06246d065eded4be7a` |
| 8 | `patches/08-jarre-engine-g.json` | `087e44f4d705f7941eed18446fbac33a842eec8c` |
| 9 | `patches/09-jarre-lead-seq.json` | `3c98392191499c2157cef5768555ec12edf60390` |
| 10 | `patches/10-jarre-epic-brass.json` | `015d83f22f38b07074f23c9daab09cf3b1edb9d6` |
| 11 | `patches/11-karn-evil-9.json` | `f00fcd3a37a62c973e91e6213b324bec8c8daf04` |
| 12 | `patches/12-tangerine-schulze.json` | `44e9c5fe4db98bf87989638a2ff44bbabaf31517` |
| 13 | `patches/13-init.json` | `9cc05f8bc2fae7c09d126fd1aa444db3326251a8` |

## 5. Render Fingerprint — Reproducible Protocol

`tests/preset_baseline.js` renders every patch with the JS DSP engine and writes `tests/build/preset_baseline.json` as a CI artifact.

- 48 kHz, 3 seconds, blocks of 128 samples.
- Polyphonic patches: simultaneous notes 48, 55 and 64; monophonic patches: note 55; velocity 100.
- Note Off at frame 96,000 (2 seconds).
- External CV inputs fixed at 0.7 and 0.5.
- SHA-256 over the complete output as IEEE-754 float32 little-endian.
- RMS, peak, first 500 ms RMS, final 500 ms RMS, non-finite values and samples above absolute value 1.
- The fingerprint is the dry engine output before the separate FX/output chain. FX settings are included in the report.
- This is a software reference, not a recording from a physical FM-1.

The first successful CI run generated the artifact. The render hashes and source hashes still need review and explicit approval as the golden baseline; until then, the artifact is only a reproducible snapshot. A hash alone does not prove subjective sound equivalence; migration review must also compare sample traces/metrics and, where possible, listen to the reference.

## 6. Acceptance and Protection

1. Exactly 13 JSON files and unique preset IDs.
2. All 13 schema-1 patches validate.
3. All renders are finite; no NaN/Inf.
4. The original preset files remain byte-identical to the baseline blob SHAs.
5. New schema/migration fixtures are stored separately; no in-place changes.
6. Old and migrated renders are later compared using identical engine, event sequence and sample rate.
7. No merge, no change to `main`, and no firmware flash/deployment without explicit permission.

## 7. Automatic Source Integrity Check

The source identities in section 4 are recorded in `tests/reference/factory_preset_source_sha1.json`. The test `tests/factory_preset_integrity.test.js` checks:

- exactly the same 13 JSON filenames; adding, deleting or renaming a file fails;
- the Git blob SHA-1 of the exact raw file bytes, calculated using Git's `blob <length>\0<content>` format;
- the expected `id`, `index` (slot number) and `name` for each file.

The test runs as step 8a in `tests/run_all.sh`, before the render-fingerprint test. The source manifest is pinned to baseline commit `1d26a9df839d86fc3f7d576098d504b62ca99c76`; the test never updates the manifest automatically.

An intended change to a factory preset must therefore be reviewed explicitly first. The source manifest may be updated only with separate authorization. This check is distinct from the SHA-256 render fingerprints: source identity and audible engine output are two different regression contracts.
