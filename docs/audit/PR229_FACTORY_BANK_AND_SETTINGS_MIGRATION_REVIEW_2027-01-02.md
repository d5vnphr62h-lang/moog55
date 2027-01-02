# Control Room audit addendum — PR #229 bank migration source review

**Date:** 2027-01-02  
**Repository:** `d5vnphr62h-lang/moog55`  
**Reviewed head:** `b90826b2ea8fb7547352fb0fba5857e6b8c4c46c` (PR #229)

## 1. What source review confirms

PR #229 is not merely a patch-name table change. The reviewed branch contains:
- 35 factory patch entries in `firmware/app/factory_patches.h`;
- INIT at C index 35 and total built-in entries 36;
- eight user slots, with selectable settings indices 36–43;
- bank-v3 settings flags and migration code in `firmware/app/settings.c`;
- a factory bank harness that checks all 35 entries are named, retrievable and produce finite nonzero output;
- song-pattern fixtures for ten entries, including BPM, rate, gate, swing, 16-step note/gate/accent arrays;
- a dedicated settings migration harness for v1 current-size, v2, v3 and legacy 8-byte records.

The settings migration code maps:
- v1: 14 factory + INIT index 14 + four user slots 15–18;
- v2: 32 factory + INIT index 32 + eight user slots 33–40;
- v3: 35 factory + INIT index 35 + eight user slots 36–43.

The v1 migration applies the v1-to-v2 shift and then the v2-to-v3 shift. Existing factory indices below the former INIT remain stable. The v2-to-v3 path shifts INIT and user slots by three.

## 2. Workflow execution is source-confirmed

The PR #229 branch's `.github/workflows/m55-fm1-host.yml` explicitly compiles and runs:
- `firmware/app/tests/factory_bank_harness.c`;
- `firmware/app/tests/settings_migration_harness.c`;
- `node tools/build_patches.js`;
- canonical C engine tests;
- JavaScript AudioWorklet tests and dual-911 parity;
- 960 scheduler test;
- full firmware app host acceptance script;
- USB host audio routing;
- `scripts/check_release_gate.sh`.

The target workflow builds the FM-1 package, checks the loader's dual-JEDEC gate, verifies a `.fwsc` package exists, writes a SHA-256 manifest and uploads the package. A dependent FM1Kit static package/recovery audit is defined.

The exact PR #229 head `b90826b2ea8fb7547352fb0fba5857e6b8c4c46c` currently returns five completed successful checks: host, persistence, target, fm1-base-storage and FM1Kit static package/recovery audit.

This is strong exact-head CI evidence for the PR #229 candidate. It does not mean PR #229 is merged, approved for flashing, or physically accepted on the user's FM-1.

## 3. Migration-test gaps to retain

The settings harness is materially more complete than the earlier baseline assumed. It directly covers:
- legacy 8-byte record migration;
- v1 current-size record migration;
- v2 current-size record migration;
- v3 valid record;
- invalid preset indices and invalid flag combinations.

However, the harness does not visibly assert every possible safety property:
- no direct test shown for an unknown/short/oversized raw record length;
- no explicit non-zero `m55_s960_config_t` field-by-field round-trip assertion;
- no direct persistence write/read cycle proving that `needs_store` causes a durable v3 rewrite.

The decoder itself returns false for unsupported record lengths, but the boundary deserves a fixture. The harness should also prove that all sequencer/960 settings survive migration, not merely the 960 override flag.

These are audit recommendations, not claims that the decoder is broken.

## 4. Musical/runtime mapping limitations

The factory expansion document records several intentional approximations:
- Autobahn square wave is represented using a 50% pulse because no separate square enum exists.
- Shine On and Cars request chorus, but the current firmware runtime has no native chorus processor; chorus is not emulated.
- Macro slots are parameter IDs only, without active labels/default values. Some chorus-intent macro targets use filter resonance as a nearest-supported placeholder.
- Autobahn's delay macro targets delay time; wet mix remains separate.

These limitations must remain visible in product documentation and patch review. A patch name or source reconstruction note must not imply unsupported DSP is implemented.

## 5. Integration boundary against PR #194

PR #229 is based on `feature/m55-patch-matrix-phase1-2027-01-02`; PR #194 is based on the #192 corrective audit branch. They are separate development lines. Do not assume the bank-v3 settings migration or 35-patch factory bank is included in #194.

Before a future integration:
1. Compare PR #229's settings migration and generated bank against the settings and bank contract on the intended integration base.
2. Preserve INIT as RAM-only and the agreed persistent/user slot indexing.
3. Re-run generator validation, factory render harness, settings migration harness, persistence tests, target build and FM1Kit audit on one exact final commit.
4. Verify the generated `.fwsc` SHA-256 independently and record it with the exact source SHA.
5. Keep physical FM-1 enumeration, MIDI, audio, storage and recovery tests separate.

## 6. Audit disposition

**PR #229: strong candidate evidence; not merged/released.** The previous open question about whether its settings migration harness is executed is now answered: the host workflow explicitly compiles and runs it. Remaining work is focused on the smaller coverage gaps above and on reconciliation with the #194/#195/#224/#230 lines. No firmware flash or merge was performed.
