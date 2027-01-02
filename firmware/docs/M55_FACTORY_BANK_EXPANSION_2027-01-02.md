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

The native factory-bank harness checks all ten patterns for BPM, 16-step length, note, gate and quantized accent values. Accent values are converted by the existing generator to 7-bit velocity (round(value × 127)).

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
- Host validation run [#53242987592](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53242987592) passed on exact branch head `1f350f29a009401f3a3238c7a973be6459298215`. It includes the full native firmware acceptance script, all 35 factory patch render checks, all ten pattern checks, settings v1/v2-to-v3 migration, C engine regressions, dual-911 parity, and 960 scheduler tests.
- User-patch persistence harness run [#53242987546](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53242987546) passed on the same head.
- Target package run [#53242987552](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53242987552) has successfully built the FM-1 target, passed the loader dual-JEDEC gate, verified package output, written the SHA-256 manifest and uploaded the package. The separate FM1Kit static package/recovery audit is still in progress.
- Uploaded artifact: `M55-Pocket-FM1-dev-package`, artifact ID `18443695932`, size 841,723 bytes; GitHub artifact archive SHA-256 digest `fed3e0a3a631179c2e2a4dffd83b8a116d1003cadb4a36ee40f3f30879c05632`. This digest is the archive digest, not a separately verified hash of an extracted .fwsc file.

## Release boundary
- No merge, firmware flash, deployment or release was performed.
- Physical FM-1 testing, MIDI enumeration, BLE behaviour and real device storage remain separate acceptance checks.
