# M55 patch preflight scope reconciliation proposal — 2027-01-02

Status: proposal remains open; wrapper copied to candidate branch and executed; coverage discrepancy remains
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
- tools/m55_patch_preflight.sh was absent at the initial candidate-branch inspection. The exact wrapper from main was added as executable mode 100755 and invoked by the Tier P workflow.
- engine-c/build_and_test.sh is the same blob 77a12380a4bd437ed67454f75b421618fe27a4a5 as main.

### Actual delegated suite

The current engine-c/build_and_test.sh builds and executes four targets:
- test_m55_dsp_regression
- test_m55_902_984
- test_m55_911
- test_m55_960_cv_routes (added during this work to prove exact EXT1/EXT2 CV-to-VCO pitch renderer effects)

It does not invoke:
- engine-c/run_sanitizers.sh
- typed cable compatibility matrix
- patch editor bounds tests
- filter stability sweep
- voice-steal tests
- the broader tests/run_all.sh suite

The main branch tests/run_all.sh does contain a wider host validation sequence, including legacy dsp-c tests, C filter stability, voice stealing, JavaScript engine tests, transport and FM1 link tests, engine-c sanitizers, C++ header checks, parity checks and performance tests. However, tools/m55_patch_preflight.sh does not call tests/run_all.sh.

## Consequence

The current preflight wrapper does not demonstrably cover all the tests described in the owner-approved procedure. In addition, the wrapper is absent from the candidate branch containing the 33 shared song candidates. The required command has now been run against the exact candidate branch commit and passed. The native suite was extended with exact 960 CV renderer-effect tests, but its actual coverage remains narrower than the owner procedure describes. The preflight pass must not be interpreted as evidence for the still-missing test categories.

The Tier P candidate validation is separate and has passed:
- Candidate branch commit 035ca5511c59eb11c7bb94147a45cc752fe06b56
- GitHub Actions run 53249189834
- 33 candidates valid; 0 invalid; 33 candidate regression checks passed

That Tier P result does not substitute for the native preflight.

## Actual candidate-branch preflight run\n\n- Candidate branch commit: dcbb9b6fe8d81de373941ddeaa30dce201a76d4d\n- GitHub Actions run: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53249556043 (run #70)\n- Command: sh tools/m55_patch_preflight.sh\n- Compiler: cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0\n- Result: command passed; log explicitly reports PASS for M55 DSP regression tests and 911 contour tests. The 902/984 module test also ran from engine-c/build_and_test.sh but produced no separate pass line.\n- The Tier P candidate validator and all 33 regression checks also passed in the same workflow.\n\nThis confirms the wrapper executes successfully on the candidate branch. It does not resolve the coverage mismatch: the delegated script still invokes only three engine-c targets.\n\n## Latest run after 960 CV renderer tests\n\n- Candidate branch commit: 2e34027c75a639bb4e1eb99a61e87605540c38c3\n- GitHub Actions run: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53250415811 (run #80)\n- Command: sh tools/m55_patch_preflight.sh\n- Compiler: cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0\n- Result: PASS. The log reports DSP regression, 911 contour and both 960 external-CV renderer route tests; the 902/984 module test also ran without a separate pass line.\n- EXT1 CV -> VCO2 1V/oct: 442.0 Hz baseline, 624.0 Hz at CV 0.5, 442.0 Hz after cable removal.\n- EXT2 CV -> VCO3 1V/oct: same result. Combined routes produced 523.3 Hz and 622.3 Hz simultaneously, peak 0.332, no clipping.\n- WebPlayer transport regression: 9 tests passed, including 960 row outputs, SKIP/STOP, row-3 timing and 962 24-stage chain.\n- Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_80_2027-01-02.txt.\n\nThe wrapper help text was corrected to describe the actual four-target suite and explicitly state that the broader cable matrix, patch editor, sanitizer, filter-stability and voice-steal tests are not run by this wrapper.\n\n## Proposed resolution options

### Preferred: make the wrapper match the documented gate

Create a deterministic, host-only preflight sequence that invokes the required native tests and emits the compiler, commit and complete output. It should include the documented typed cable, patch editor, module, sanitizer, filter stability and voice-steal coverage. Keep the existing tests/run_all.sh as a broader integration suite if it includes unrelated UI, MIDI or bundle steps.

Then place the same wrapper and its exact dependencies on the patch-development branch and run it there. Do not copy enum assumptions or renderer conclusions across branches; only integrate the test harness after checking its dependencies and source compatibility.

### Alternative: narrow the procedure to the current delegated suite

If the intended gate is only the three targets currently in engine-c/build_and_test.sh, revise the procedure so it does not claim cable-matrix, patch-editor, sanitizer, filter-stability or voice-steal coverage. This is less protective than the current written procedure.

## Recommendation

Use the preferred option. The procedure should remain the stronger acceptance gate; the implementation should be brought up to it, not the documentation weakened to match an incomplete script.

## Work deliberately not performed

- The exact tools/m55_patch_preflight.sh wrapper was copied from main to the candidate branch; its implementation was not altered.
- engine-c/build_and_test.sh was not changed.
- No enum, ABI, renderer or firmware assumptions were copied from main into the candidate branch.
- A preflight pass is recorded above, with the limited actual test coverage stated explicitly.
- No PR was merged, no factory bank was changed, no persistent storage was written and no firmware was flashed.

Once the preflight contract is reconciled, rerun it on the exact candidate branch commit and record the compiler, full output and SHA as required by the owner procedure.
 

## Subsequent run after song-source correction

Run 73 on commit 96d0184772a497e124e39629b7a301fc85d99632 also passed:
- Candidate validation: 33 valid, 0 invalid.
- Regression tests: 33 candidate checks passed.
- sh tools/m55_patch_preflight.sh: PASS.
- Compiler: cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0.
- Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_73_2027-01-02.txt.

The scope discrepancy is unchanged: the wrapper still delegates to a three-target engine-c/build_and_test.sh, not the broader test set described by the owner procedure.


## Run 83 after arrangement metadata updates

Run 83 on commit 4754d54ba7d46a1690e8d1efde865c8f87cf6045 passed:
- Candidate validation: 33 valid, 0 invalid.
- Candidate regression checks: 33 passed.
- WebPlayer transport: 9 tests passed.
- Native preflight: PASS with cc 15.2.0.
- Both individual 960 CV renderer routes and combined simultaneous pitch test passed.
- Full output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_83_2027-01-02.txt.

The wrapper coverage discrepancy is unchanged: the broader cable matrix, patch editor bounds, sanitizers, filter stability and voice-steal tests remain outside the wrapper.


## Run 85 after full arrangement map integration

Run 85 on commit 33f56a3b1a64c19101ee665e1e5a2d912be00862 passed:
- 33 candidates valid; 0 invalid.
- 33 candidate regression checks passed.
- 9 WebPlayer transport tests passed.
- Native host preflight and 960 CV renderer tests passed.
- Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_85_2027-01-02.txt.

The owner-defined preflight scope gap remains open.
