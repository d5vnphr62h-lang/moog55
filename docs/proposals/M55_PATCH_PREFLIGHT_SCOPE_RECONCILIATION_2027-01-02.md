# M55 patch preflight scope reconciliation proposal — 2027-01-02

Status: proposal only; no preflight implementation changed
Scope: reconcile the owner-approved M55 Patch Development and Hardware Acceptance procedure with the exact repository branches

## Why this proposal exists

The owner-provided procedure requires the exact command:

```sh
sh tools/m55_patch_preflight.sh
```

It also states that this wrapper delegates to engine-c/build_and_test.sh and covers DSP regression, typed cable compatibility, patch editor bounds, module tests, sanitizers, filter stability and voice-steal tests.

An exact source inspection found a mismatch between that stated scope and the current files.

## Source facts checked

### main

- Branch: main
- Commit: d9aaad41b8e04cef414bef512988ea83ebb64688
- tools/m55_patch_preflight.sh exists at blob d7e989eecfab6dd78c5c9f566ba9ee5d2afe6a45.
- The wrapper invokes only engine-c/build_and_test.sh.
- engine-c/build_and_test.sh is blob 77a12380a4bd437ed67454f75b421618fe27a4a5.

### Patch-framework candidate branch

- Branch: feat/m55-patch-framework-tier-p-2027-01-02
- Commit: 035ca5511c59eb11c7bb94147a45cc752fe06b56
- tools/m55_patch_preflight.sh is absent on this branch.
- engine-c/build_and_test.sh is the same blob 77a12380a4bd437ed67454f75b421618fe27a4a5 as main.

### Actual delegated suite

The current engine-c/build_and_test.sh builds and executes only:
- test_m55_dsp_regression
- test_m55_902_984
- test_m55_911

It does not invoke:
- engine-c/run_sanitizers.sh
- typed cable compatibility matrix
- patch editor bounds tests
- filter stability sweep
- voice-steal tests
- the broader tests/run_all.sh suite

The main branch tests/run_all.sh does contain a wider host validation sequence, including legacy dsp-c tests, C filter stability, voice stealing, JavaScript engine tests, transport and FM1 link tests, engine-c sanitizers, C++ header checks, parity checks and performance tests. However, tools/m55_patch_preflight.sh does not call tests/run_all.sh.

## Consequence

The current preflight wrapper does not demonstrably cover all the tests described in the owner-approved procedure. In addition, the wrapper is absent from the candidate branch containing the 33 shared song candidates. Therefore I cannot truthfully record a successful run of the required preflight command against the exact candidate commit.

The Tier P candidate validation is separate and has passed:
- Candidate branch commit 035ca5511c59eb11c7bb94147a45cc752fe06b56
- GitHub Actions run 53249189834
- 33 candidates valid; 0 invalid; 33 candidate regression checks passed

That Tier P result does not substitute for the native preflight.

## Proposed resolution options

### Preferred: make the wrapper match the documented gate

Create a deterministic, host-only preflight sequence that invokes the required native tests and emits the compiler, commit and complete output. It should include the documented typed cable, patch editor, module, sanitizer, filter stability and voice-steal coverage. Keep the existing tests/run_all.sh as a broader integration suite if it includes unrelated UI, MIDI or bundle steps.

Then place the same wrapper and its exact dependencies on the patch-development branch and run it there. Do not copy enum assumptions or renderer conclusions across branches; only integrate the test harness after checking its dependencies and source compatibility.

### Alternative: narrow the procedure to the current delegated suite

If the intended gate is only the three targets currently in engine-c/build_and_test.sh, revise the procedure so it does not claim cable-matrix, patch-editor, sanitizer, filter-stability or voice-steal coverage. This is less protective than the current written procedure.

## Recommendation

Use the preferred option. The procedure should remain the stronger acceptance gate; the implementation should be brought up to it, not the documentation weakened to match an incomplete script.

## Work deliberately not performed

- No changes were made to tools/m55_patch_preflight.sh or engine-c/build_and_test.sh.
- No enum, ABI, renderer or firmware assumptions were copied from main into the candidate branch.
- No preflight pass is claimed.
- No PR was merged, no factory bank was changed, no persistent storage was written and no firmware was flashed.

Once the preflight contract is reconciled, rerun it on the exact candidate branch commit and record the compiler, full output and SHA as required by the owner procedure.
