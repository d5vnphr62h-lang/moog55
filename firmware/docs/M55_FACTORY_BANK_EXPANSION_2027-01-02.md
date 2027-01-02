# FM-1 factory bank v3 expansion — 2027-01-02

## Branch and dependency
- Branch: `feat/m55-factory-bank-35-2027-01-02`.
- Base: PR #218 head `feature/m55-patch-matrix-phase1-2027-01-02`.
- This is a draft follow-up stacked on the firmware patch-matrix PR. It is not merged and is not a firmware release.

## Factory bank
- 35 persistent factory patches, JSON indices 1–12 and 14–36.
- Index 13 remains RAM-only INIT and is excluded from the persistent factory count.
- Firmware array layout: 35 factory entries at C indices 0–34, INIT auxiliary entry at C index 35, total built-in entries 36.
- Eight user slots remain after built-in entries: selectable indices 36–43.
- The generator now requires 35 factory JSON files plus the separate 13-init JSON and emits the native C patch and auxiliary tables.

## Song patterns ported to firmware data
The seven previously existing song-inspired patterns have their BPM and pattern 0 copied from the shared patch records; all other fields in those seven firmware JSON records were preserved:
- ALIEN DRONE — Riders on the Storm, 104 BPM.
- MONO GLIDE — Oxygène Part IV, 118 BPM.
- ENGINE IN G — Da Funk, 111 BPM.
- PULSE VAR — Blue Monday, 130 BPM.
- RAINGLASS GTR — The Wind Cries Mary, 91 BPM.
- DISCO CIRCUIT — I Feel Love, 126 BPM.
- CHARIOTS FIRE — Chariots of Fire, 120 BPM.

Three new factory records are included:
- SHINE ON — Shine On You Crazy Diamond, 68 BPM.
- AUTOBAHN — 160 BPM.
- CARS — 129 BPM.

The native factory-bank harness checks all ten patterns for BPM, rate, gate percentage, swing percentage, 16-step length, note, gate and quantized accent values. Accent values are converted by the existing generator to 7-bit velocity (round(value × 127)).

## Cross-runtime parity audit
A direct comparison was made between the ten song-related records in the WebPlayer shared factory bank (PR #224 branch) and the firmware root patch bank (this branch), comparing id, name, index, params, FX, macros, cables and the complete sequencer object. The first comparison found only three sequencer metadata mismatches: RAINGLASS GTR, DISCO CIRCUIT and CHARIOTS FIRE had stale rate/gate/swing values in the firmware source. Those fields were corrected to match the WebPlayer contract. A repeat comparison found **zero mismatches across all ten records**. The C harness now asserts rate/gate/swing as well as BPM and all step data.

## Firmware bank and persistence changes
- `M55_FACTORY_PATCH_COUNT`: 32 -> 35.
- `M55_INIT_PATCH_INDEX`: 32 -> 35.
- `M55_TOTAL_BUILTIN_PATCHES`: 33 -> 36.
- `M55_FACTORY_AUX_COUNT`: 33 -> 36.
- The firmware preset-name table includes SHINE ON, AUTOBAHN and CARS before M55 INIT.
- Settings schema is now bank v3 with 44 selectable entries: 35 factory + INIT + 8 user slots.
- Migration paths:
  - v1: 14 factory + INIT index 14 + four user slots 15–18.
  - v2: 32 factory + INIT index 32 + eight user slots 33–40.
  - v3: 35 factory + INIT index 35 + eight user slots 36–43.
  - v1 is migrated sequentially through v2 and then v3; v2 INIT/user indices shift by three. Factory indices below the previous INIT are unchanged.
- The current-size settings record layout is unchanged; the bank version is identified in its flags byte.

## Runtime representation limits
- Autobahn's square oscillator is represented as a 50% pulse waveform because the current engine has no separate square enum.
- Shine On and Cars request chorus, but the current firmware patch format/runtime has no native chorus processor. Chorus is explicitly not emulated.
- The Cars third macro slot is mapped to VCF resonance as a limited placeholder, not a chorus effect. Shine On also uses resonance as the nearest supported target for its chorus-intent slot.
- The macro array stores parameter IDs only, not macro labels or per-macro default values. Supplied macro labels/default values remain in reconstruction metadata and are not active macro default positions.
- Autobahn's Delay macro targets delay time; wet mix remains separate.

## Validation plan and status
- `firmware/build.sh` runs `firmware/generate_factory_patches.py` before compiling the native tables; generated C data is derived from the JSON bank.
- `factory_bank_harness.c` checks all 35 factory patches are named, retrievable and audible, and checks all ten song patterns.
- `settings_migration_harness.c` covers v1 -> v3, v2 -> v3, v3 validation, legacy 8-byte records and invalid indices/flags.
- Host validation run [#53243260141](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53243260141) passed on exact branch head `842d0aae5eac2db008deb8207b188de6b56ffa7b`. It includes the full native firmware acceptance script, all 35 factory patch render checks, all ten pattern checks including rate/gate/swing, settings v1/v2-to-v3 migration, C engine regressions, dual-911 parity, 960 scheduler tests, USB host routing and the exact-head release gate.
- User-patch persistence harness run [#53243260082](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53243260082) passed on the same head.
- Target package run [#53243249349](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53243249349) successfully built the FM-1 target, passed the loader dual-JEDEC gate, verified package output, wrote the SHA-256 manifest and uploaded the package on code head `47e4550c343fd0702d5a42222bfcb9912c38f738`. The FM1Kit static package/recovery audit is still in progress; the latest target run #597 on head `842d0aae5eac2db008deb8207b188de6b56ffa7b` is queued.
- Latest uploaded artifact: `M55-Pocket-FM1-dev-package`, artifact ID `18444010377`, size 841,744 bytes; GitHub artifact archive SHA-256 digest `7a37f3640ad68dc90ab2ce6306261d2625e40fe9e9d292e0b354d77b1a4eebd6`.
- The artifact ZIP was downloaded and inspected. Its `M55-Pocket-SHA256SUMS.txt` contains `db6bd7b5f4a602e5c577649ce71677df318cb356106818d53665afd0704e1a28  m55pocket.fwsc`; an independent SHA-256 calculation over the extracted `m55pocket.fwsc` produced the same digest. This verifies the actual firmware file against its embedded manifest.
- Package size metadata: flash 224,096 bytes; RAM 42,684 bytes; pool 273,860 bytes; RAM text 3,752 bytes; app slot 581,564 bytes. The separate FM1Kit static package/recovery audit is still queued.

## Release boundary
- No merge, firmware flash, deployment or release was performed.
- Physical FM-1 testing, MIDI enumeration, BLE behaviour and real device storage remain separate acceptance checks.

## Follow-up audit from Issue #168 — 2027-01-02

### Patch description and regression-test reconciliation
- Corrected the `play` descriptions in `patches/11-karn-evil-9.json` and `patches/12-tangerine-schulze.json` to distinguish the stored 16-step FM-1 pattern from separate saved Moog 960 row data. The DISCO CIRCUIT and CHARIOTS FIRE descriptions and reconstruction notes were also corrected to match their active 16-step patterns. No note, gate, accent, pattern or S960 row data was changed.
- Re-enabled the full `tests/run_all.sh` workflow on the factory-bank branch. The `push` filter now includes `feat/m55-factory-bank-35-2027-01-02`; the `pull_request` base filter includes `feature/m55-patch-matrix-phase1-2027-01-02`.
- First full-suite run [#53257190536](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257190536) reached `tests/patches.test.js` and exposed a stale count (expected 33 source JSON files, actual 36). The assertion was updated to 35 factory patches + RAM-only INIT (36 source records).
- The next full-suite run [#53257252739](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257252739) passed the updated count and the six song-pattern checks, then exposed two more stale legacy assertions: DISCO CIRCUIT was still described as an 8-step rest template, and CHARIOTS FIRE as a live-play patch with no active gates. Both source records now contain approved active 16-step patterns. The tests have been updated to assert the exact BPM, rate, gate, swing, all 16 notes, gates and accents from the current JSON. No patch pattern data was changed in this test correction.
- Exact-head complete host suite [#53257717628](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257717628) passed on `a5e3acb0d0ecee3b439c69a9c029cf1a81ce6cec`, including all 36 source patch validations, exact 16-step DISCO CIRCUIT/CHARIOTS FIRE assertions, patch render/cable checks and the full `tests/run_all.sh` suite. FM-1 host validation [#53257720072](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257720072) and user-patch persistence [#53257719966](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257719966) also passed on that exact head. Target package run [#53257719910](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257719910) built the package successfully; its FM1Kit static package/recovery audit was still running when this note was updated.

### EXT CV route test diagnosis
- PR #236's first red host run was a test-fixture error: the cable was assigned to the baseline patch object rather than the routed patch object. The fixture was corrected without weakening the assertions.
- Exact-head host run [#53257121408](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257121408) passed on PR #236 head `786f38c95835e58704d8e7e46fd1e593a40fc0f7`; the log reports no legal route without measurable effect for the tested EXT1/EXT2 → VCO1/2/3 pitch/PWM cases.
- PR #236 remains a separate test-only draft. Its tests have not yet been ported into the firmware candidate branch.


## Exact-head validation and branch ancestry refresh — 2027-01-02 06:10 UTC

### Current PR #229 head
- PR #229 branch: `feat/m55-factory-bank-35-2027-01-02`.
- Exact current head: `90f213c2be31434c4c985792b1a4289a3b6e8ce5`.
- Current base ref: `feature/m55-patch-matrix-phase1-2027-01-02`, base SHA `d486be09f8c4175ca8187901fc26bea29941cacf`.
- All four exact-head PR workflows completed successfully on this SHA:
  - M55 host validation: [#53257946182](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257946182) — success.
  - M55 FM-1 host validation: [#53257946247](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257946247) — success.
  - User-patch persistence harness: [#53257946159](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257946159) — success.
  - FM-1 target package and FM1Kit static package/recovery audit: [#53257946184](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257946184) — success for both jobs.
- The target build log records `m55pocket.fwsc` SHA-256 `db6bd7b5f4a602e5c577649ce71677df318cb356106818d53665afd0704e1a28`. The FM1Kit audit independently reports the same package SHA and `passes=true`; it confirms FM-1_1200 identity, chip-key encryption/checksums, both flash-chip support, saved-data region separation and recovery/install properties. This is static package evidence, not physical hardware acceptance.
- Artifact `M55-Pocket-FM1-dev-package`, ID `18449228803`, size 841,744 bytes; artifact archive SHA-256 `10c0caad6995507cddb5b97355fd2fc168bae2ae07c011b0e8d179b9be6007b7`. The FWSC itself is 617,092 bytes (as independently reported by the earlier verified package manifest; latest run log confirms its FWSC hash).

### Ancestry comparison: PR #196, #229, #223 and #231
- PR #196 head: `0999e0b237d13ad830b0a8010e521c76c5210896`; base branch `integration/m55-audit-pr191-2026-12-30`.
- PR #229 head: `90f213c2be31434c4c985792b1a4289a3b6e8ce5`; its merge-base with PR #196 head is exactly the PR #196 head. GitHub compare reports #229 is 82 commits ahead and 0 behind #196. Therefore #229 already descends from the exact #196 head; it is not an unrelated line despite its different PR base branch.
- PR #223 head: `a1cec6a5f23fd774b2dc05acdf769a632f12ed42`; base is PR #196 head `0999e0b237d13ad830b0a8010e521c76c5210896`. Comparing #229 head to #223 head reports divergence: merge-base is #196 head; #229 is 82 commits ahead of that base, while #223 is 5 commits ahead. Thus #223's BLE work is not included in #229 and must be selectively integrated/rebased after reviewing conflicts; do not treat a simple fast-forward as possible.
- PR #231 head: `26355ef2b67a8f3a35705b1614891b7c4de286d5`; base is PR #223 head. It therefore belongs to the #223 BLE branch line, not the #229 bank branch. Any BPM UX implementation from #231 also requires a deliberate selective integration and its own validation.
- This ancestry evidence resolves the earlier concern: #229 already contains #196's integration history, while #223/#231 remain separate descendants of #196. No merge or rebase was performed as part of this audit.

### Remaining integration and acceptance boundaries
- Before proposing a unified v1.05 candidate, inspect and selectively integrate #223 BLE pairing work (and decide separately whether #231 BPM UX belongs in this candidate), then rerun all exact-head workflows and regenerate/verify the final package SHA-256.
- Confirm the firmware version identity in source/package metadata; this branch's build metadata still needs an explicit version-label audit before it can be called v1.05.
- Preserve the user's physical acceptance gate: MIDI device enumeration, USB/BLE MIDI operation, patch bank display and persistence, audio stability, and device recovery must be tested on the actual FM-1 after explicit flash authorization. No physical flash, merge, deployment or release was performed.
