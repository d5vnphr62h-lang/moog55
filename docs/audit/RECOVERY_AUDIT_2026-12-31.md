# Recovery audit — Moog Modeler 55 / FM-1
**Date:** 2026-12-31  
**Status:** Investigation in progress; no merge, flash, deployment or release authorised.

## Executive finding

The wrong package was supplied to the user by the assistant. The ZIP returned by the user was not the final GPT-7 integration artifact: it is GitHub Actions artifact **18274255200**, built by the PR #190 workflow from temporary merge commit **7e6045f5523f4b6fdb38c6d00e74b64715d22ed9**. The user did not cause this artifact-selection error.

## Verified artifact identities

| Artifact | Source checkpoint | ZIP SHA-256 | Firmware SHA-256 | Interpretation |
|---|---|---|---|---|
| 18274255200 | PR #190 merge build | `edc31d15f0ffeb8695c9e0ca78a9f21419ac37aa4488dc65a81f6bfde7d2f9d2` | `5696331b62c0693fc831c231eef39593031b8c56342003d264e110cd3e500a1d` | The ZIP mistakenly supplied to the user; older bank (14 factory patches, 4 user slots). |
| 18330864403 | `ea85010a9719e9b42205611020f99b3037f3cd28` | `010f830cde6d8c7dccf36ed1e2adeb87bee343efed97d4f79f20ab30b7fc2328` | `80a8e7cf12ec477b2d7769d2b7d8f7c8fa31d5e58aa8152c7a5db12cc69cefe7` | Pre-GPT-7 integration checkpoint; best available recovery baseline. |
| 18332207068 | `121b2345ca6dae9ea6c8334f94c3c45e90955963` | `f9e76138edf148bb0fd1ae7e4af308e585427a6860a4759c23ba7285f1996f1b` | `03d9133ff5ebeb49f2e1a8c427b8513a690a8bc0e5647f6b96f9b6ecda6a569f` | Final GPT-7 target artifact; later reported not to work as expected on physical FM-1. |

All three ZIP and embedded firmware hashes above were independently checked against the package manifests. Hash identity establishes artifact identity, not physical correctness.

## What went wrong

1. **Assistant-side artifact selection error (confirmed).** The assistant provided the PR #190 artifact (18274255200) instead of the intended later integration artifact. The user's returned ZIP matched that older artifact exactly.
2. **Release-gate overclaim (confirmed).** The assistant treated `GATE: PASS` as stronger evidence than it was. The gate checks four commit ancestors and six text markers in `firmware/app/app.c`; it does not prove complete implementation, test execution, factory-bank contents, settings migration, or physical FM-1 behaviour.
3. **Static checks did not establish hardware correctness (confirmed).** GPT-7 checkpoint `121b2345...` had passing host and target workflow results and a passing FM1Kit static package/recovery audit, yet the user reported incorrect physical behaviour after flashing. Those checks must not be represented as physical validation.
4. **Earlier integration process deviation (confirmed and later corrected).** The earlier #194 attempt did not follow the prescribed merge sequence and manually reconstructed HOME behaviour. Claude's comment `8252345910` recorded missing required work and a failing gate. The later #196 branch corrected the required merge ancestry; this earlier deviation must not be conflated with the separate wrong-artifact delivery.
5. **GPT-7 change surface isolated (confirmed).** Comparing `ea85010...` to `121b2345...` gives 14 commits and changes in only three files: `firmware/app/app.c`, `firmware/app/tests/basic.txt`, and `firmware/app/tests/panic_ownership_harness.c`. The app change is +290/-15 lines and the harness adds 309 lines. Commit-by-commit review remains in progress.

## GPT-7 code review — confirmed findings so far

The reviewed commits show that GPT-7 primarily introduced HOME cursor navigation and module OFF/ON behaviour:

- `7397086`: introduced HOME cursor state, 12 module cursor entries, module/page mapping and per-module snapshots.
- `7cc180d`: routed ALGORITHM/SELECT encoder turns to HOME navigation and added NOISE editing.
- `ecc61dd`: corrected signed clamping for reverse encoder turns. The earlier implementation called a clamp helper whose return type/behaviour did not preserve the intended signed negative turn value.
- `f146188`: corrected the reverse-navigation loop increment; the earlier loop decremented a negative turn count and could move in the wrong direction or fail to terminate as intended.
- `8dd1037`: restored the legacy Cable View page index after inserting the NOISE page; the page enum, labels and node mapping had otherwise shifted.
- `e7f307c` and `121b2345`: changed K1 from a toggle to explicit directional semantics (left OFF, right ON) and updated the harness assertions accordingly.

These are real defects in intermediate GPT-7 commits, and later commits contain targeted corrections. They are not yet evidence of the physical preset-selection symptom. The complete 14-commit history review is not finished.

## Preset startup and migration — source-level findings

The baseline `ea85010` and GPT-7 `121b2345` have identical blobs for `firmware/app/settings.c` and `firmware/app/settings.h`. Therefore GPT-7 did **not** change the settings decoder or migration constants.

At GPT-7 `121b2345`:

- `settings_load()` accepts a decoded settings record and assigns `preset_index = settings.preset`.
- If decoding fails or no valid record is loaded, it sets `preset_index = 0`.
- `app_init()` then calls `select_preset(preset_index, 1)`.
- `select_preset()` uses the index directly: factory indices below `M55_FACTORY_PATCH_COUNT` are loaded from the factory table; the displayed status line is taken from `PRESET_NAMES[preset_index]`.
- Current-format records with `M55_SETTINGS_FLAG_BANK_V2` already set are accepted with their preset index unchanged, provided it is below the new preset-count limit.
- Only old-format records without BANK_V2 are remapped: indices at or above old INIT index 14 are shifted by 18. The 8-byte legacy record path applies the same remap.

This narrows the symptom investigation: there is no GPT-7 settings decoder change to explain the new selection. A stored, already-BANK_V2 index of 2 would select factory index 2; an invalid/unreadable record would default to index 0. However, the actual bytes returned by the physical FM-1 storage API at boot were not captured, so the cause of the user's FRANKEN SWOOSH observation remains **unproven**. We must inspect the exact older #168 firmware's factory ordering and compare its persistent settings semantics before concluding whether this is a bank-order mismatch, retained settings state, or another startup issue.

## Recovery baseline

A separate branch, `audit/m55-recovery-from-ea85010-2026-12-31`, was created from exact checkpoint `ea85010a9719e9b42205611020f99b3037f3cd28`. This preserves existing branches and avoids destructive reset. The checkpoint had reported passing host, persistence, fm1-base storage, target package and FM1Kit static audit checks on the exact commit, plus release-gate PASS. Its package is a candidate baseline only; it has not been physically validated on the user's FM-1.

## Unresolved physical symptom

The user reports that their previously working firmware from the #168 work always presented LUCKY MAN first, while after installing the mistakenly supplied package FRANKEN SWOOSH appeared automatically. The old package's disassembly shows factory index 0 as LUCKY MAN and index 2 as FRANKEN SWOOSH, and startup loads a stored preset index from settings. This does **not** establish why index 2 was selected. No cause is asserted yet.

## Required next steps

- Complete the commit-by-commit audit of all 14 commits between `ea85010...` and `121b2345...`, including exact diffs and tests.
- Retrieve and inspect the exact #168 firmware source/build to compare factory-patch ordering and settings storage behaviour with the PR #190 package.
- Establish why the physical device selected FRANKEN SWOOSH; do not infer a cause from disassembly alone.
- Rebuild only changes shown to be necessary, on the recovery branch, preserving 32 factory patches, 8 user slots, settings migration and all six approved sequencer patterns.
- Strengthen release validation so the exact tested commit, built package, artifact and SHA-256 are linked. Static audits must be labelled as static, never hardware validation.
- Do not merge, flash, deploy or release until the evidence is complete and the user explicitly authorises the next action.

## Evidence boundary

This document records confirmed artifact identities and workflow/repository findings available on 2026-12-31. The root cause of the physical preset-selection symptom is unresolved. The physical FM-1 has not been validated by this audit.
