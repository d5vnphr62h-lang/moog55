# PR #190 sequencer and patch-test source audit
Date: 2027-01-02
Repository: `d5vnphr62h-lang/moog55`
Exact PR head: `3a6ff7f4351adb51dded67cd0a9f823b373584b6`
Control Room branch: `audit/control-room-baseline-2027-01-02`

## Scope

Read-only inspection of the exact #190 source tree, patch directory, patch generator, JavaScript patch test and M55 host/target workflows. No code was changed.

## Finding 1 — patch-count assertion is stale and inconsistent with the exact tree

At #190 head, GitHub's `patches/` directory contains 15 JSON files:

- 14 numbered factory patches: `01`–`12`, `14`, `15`;
- `13-init.json`, the separate INIT patch.

The generator `firmware/generate_factory_patches.py` explicitly excludes `13-init.json` and asserts exactly 14 factory paths. This matches the established bank contract of 14 factory patches plus RAM-only INIT.

However, `tests/patches.test.js` at the same exact head loads every `.json` file in `patches/` and asserts `patches.length === 13`. With the observed 15 files, that assertion is inconsistent with the exact tree and would fail if this test is executed unchanged.

The same 13-count assertion is also present in #188's version of `tests/patches.test.js`; it appears to be stale from the earlier 12-factory-plus-INIT baseline. This is a test defect/coverage mismatch, not evidence that the generator's 14-factory bank count is wrong.

### Why the successful PR #190 CI does not disprove this finding

The #190 `.github/workflows/m55-fm1-host.yml` workflow runs the engine C suite, JavaScript AudioWorklet engine regressions, parity checks, app harnesses, scheduler and firmware acceptance. It does not invoke `node tests/patches.test.js` or `tests/run_all.sh`.

The #190 target workflow builds the native firmware and runs its package/recovery audit; it does not execute this JavaScript patch-library test either.

The repository's separate `tests/run_all.sh` does invoke `node patches.test.js`, but that script is not called by the inspected #190 host workflow. Therefore successful exact-head host/target CI cannot be cited as proof that the stale patch-count assertion passed.

**Required repair before relying on this test:** update the expected total to the intended tree contract (15 JSON entries including INIT), or filter INIT and assert 14 factory entries explicitly; then run the test in CI and confirm the generated factory count separately. Do not silently change the contract to 13.

## Finding 2 — KARN EVIL 9 and TD SCHULZE descriptive text conflicts with sequencer mode

At #190 exact head:

- `patches/11-karn-evil-9.json` has `seq.kind = "pattern"` and BPM 136, and #190's test explicitly asserts pattern mode. But its `play` description still describes a “960-style sequencer”, row 1/row 2 CV, and 960 stage controls.
- `patches/12-tangerine-schulze.json` has `seq.kind = "pattern"` and BPM 118, and the test asserts pattern mode. But its `play` description still describes a “962-style” two-row chain, stage modes and live chain editing.

The PR #190 description says both patches are intentionally switched from the legacy 960 mode to the standard 16-step pattern sequencer while their stored 960 configuration is retained but inactive. The structured `seq.kind` and test expectations agree with that description; the human-readable `play` fields do not.

This creates a user-facing instruction mismatch: the displayed usage text may tell the musician to operate a sequencer that is inactive for the patch. The text should be corrected or clearly label the 960 material as historical/inactive, while preserving the separately stored instrument-level 960 configuration.

## Finding 3 — #188 and #190 patch data are not blob-identical

The six song-pattern JSON files have different blob SHAs between #188 and #190. For example:

| Patch | #188 blob | #190 blob |
|---|---|---|
| LUCKY MAN | `36499e56c19894dc9dff73302f55af8647879b3e` | `b7c0472cc0c5725c9d396c4145064a669b8b20c6` |
| TOMITA CHOIR | `0a5c0e11a1e029e72c1c8220090e6db0290acfa6` | `b24430cb6f6783b2ceb26cc84bfc95a8ce8146b4` |
| FRANKEN SWOOSH | `2291e3f694b71d6b47874d7ccfb777ec560cea98` | `5e96c4b5090b366c999ee33731b8e40f77f5ac07` |
| POP CORN | `3b1550a4984e6701f23f478ed4198efa4313fb1e` | `ea0286aee9be65ef393385f6f6a585a28ed3421c` |
| KARN EVIL 9 SEQ | `158ed3df224cad1cdb4954869a6e7c8105234f16` | `02c7fe8c2fdd016c11c8ad7d1d5ef7cbecb3328a` |
| TD SCHULZE SEQ | `2a1932feba5b84dc74cd4322002769a2450a5917` | `9d2434d0bad59140e1cb953764e7346c3050c8b0` |

This is consistent with the independently diverged histories already recorded in the branch-divergence audit. It reinforces that the two branches must be reconciled semantically, not treated as identical ports.

## Required follow-up

1. Correct the patch-count assertion and add `tests/patches.test.js` to an actual CI workflow or an explicitly required validation command.
2. Correct KARN EVIL 9 and TD SCHULZE SEQ `play` descriptions to match the active pattern sequencer, while retaining inactive 960 data only as documented settings/state.
3. Compare all six 16-step tuples across #188 and #190 against the owner's canonical supplied pattern document, not only against each branch's own expected array.
4. Verify factory generator output and native factory table count on one exact candidate HEAD.
5. Rerun the affected JS patch test, factory generator, host suite, target package and static package audit on the same resulting commit.

## Evidence boundary

These findings are source-level static observations. The stale test assertion has not been executed in this audit; its failure follows from the observed 15-file directory and the test's 13-file assertion. No product code or PR was modified, no PR was merged and no firmware was flashed.
