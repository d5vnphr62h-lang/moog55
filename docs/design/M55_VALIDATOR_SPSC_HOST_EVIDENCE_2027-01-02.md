# M55 Validator / SPSC — Host Test Evidence Addendum

Date: 2027-01-02
Repository: d5vnphr62h-lang/moog55

## Scope and protected state

This addendum records isolated host evidence only. It does not change the
proposal branch, main, release checklists, firmware, or persistent patch bank.

Protected main baseline remains:
`d9aaad41b8e04cef414bef512988ea83ebb64688`

The three checklists remain unchanged:
- `im_07cc0fa519881dba`
- `im_60f61a26e958ae43`
- `im_7598ba05f5484275`

G1, G2, G3, H1, H2, H3, and T1 remain NOT VERIFIED pending owner review of
the full acceptance evidence. In particular, H3 is not promoted by this
addendum.

## Functional policy Run 3

Branch: `test/m55-validator-policy-2027-01-02`
Test commit: `6226fa59808d28896f220b7b29e7fb7f1f8672fd`
Run: `53258471974`
Artifact: `18449921638`
Artifact ZIP SHA-256:
`b46f8654220749f7b4f7b0826b7f9e1ea8a303606790118f0d35a811064ec99f`

Artifact contents were downloaded and inspected. Results:
- O2 build exit: 0
- O2 run exit: 0
- O2 output: ALL M55 VALIDATOR POLICY TESTS PASSED
- ASan/UBSan build exit: 0
- ASan/UBSan run exit: 0
- ASan/UBSan output: ALL M55 VALIDATOR POLICY TESTS PASSED

Runner: Ubuntu 26.04.1 x86_64, GCC 15.2.0.

This confirms the corrected queue-full UI sentinel assertion for this
functional policy test set. It does not prove TSan, target atomic lock-free
behaviour, or audio callback real-time constraints.

## Separate TSan Run 1

Branch: `test/m55-validator-spsc-tsan-2027-01-02`
Initial workflow commit: `604ba89c365aa6bde8ed3fc7ef4ceaf13f060dbb`
Run: `53259019867`
Job: `164933509035`
Artifact: `18450440597`
Artifact ZIP SHA-256:
`499852a497b13dc536b6c454104888843ce2af03ac7f4db47ed22e2bd2877f8e`

Runner: Ubuntu 26.04.1 x86_64, GCC 15.2.0.
Both programs were built with ThreadSanitizer and executed under an external
120-second timeout.

Validator/SPSC wrapper:
- Build exit: 0
- Run exit: 0
- Output: TSAN SPSC OK accepted=50000 consumed=50000 retries=19322 head=0 tail=0

Baseline `engine-c/test_spsc_threads.c`:
- Build exit: 0
- Run exit: 0
- Output: PASS: SPSC producer/renderer stress test (50000 events + 50000 patches)

No TSan race report appeared in either run log. The wrapper build did emit
one compiler warning:
`test_m55_val_tsan.c:88:5: warning: this ‘if’ clause does not guard...`
(`-Wmisleading-indentation`) caused by two if-statements on one line.

## Warning correction and rerun status

The warning was corrected by splitting the two if-statements onto separate
lines:
- Commit: `09c5b8b078d9e67b3ac6cd0f4796bea6115dd908`
- New source blob: `9088afb1ca278663da5e0f194ff6bdb2691dd788`

The TSan workflow was tightened with `-Werror` for both builds:
- Commit: `41f117aab2af020f77e8329f41d5972bc1e12768`

An offline GCC source-bundle packaging step was added to the isolated TSan
workflow:
- Commit: `a86abc7ba28ec35d53ed47f2cc1636f0b2fee7d2`

At the time of this addendum, no subsequent completed Actions run has been
confirmed for these follow-up commits. Therefore:
- The first TSan run is successful execution evidence, with the warning noted.
- The warning-free, `-Werror` TSan rerun is still pending.
- The offline source bundle artifact is not yet confirmed.
- H3 remains NOT VERIFIED pending the warning-free rerun and owner review.

## Next actions

1. Confirm a TSan workflow run on the warning-fix / `-Werror` commit.
2. Inspect its raw artifact, including both summary logs and run logs.
3. Confirm the nine-file offline source archive and both Git blob SHA and
   SHA-256 values in its manifest.
4. Keep target atomic lock-free and audio callback evidence separate.
5. Do not modify main or the three protected checklists until acceptance
   evidence has been reviewed and the owner explicitly approves promotion.


## Warning-free TSan Run 6 and verified offline source bundle

Workflow commit: `0b00704e6f06ad994671b632d2babff4d7cda917`
Run: `53260622063`
Job: `164938568954`
Artifact: `18451015757`
Artifact ZIP SHA-256:
`13680f12efe12057abe2db560088f5c91525522cffb55497471be51a9e803c1b`

The wrapper source warning was corrected and both TSan compiler commands now
include `-Werror`. The complete workflow succeeded.

Runner: Ubuntu 26.04.1 x86_64, GCC 15.2.0, timeout 0.10.0.

Validator/SPSC wrapper:
- Strict TSan build with `-Werror`: BUILD_EXIT=0
- External 120-second timeout run: RUN_EXIT=0
- Output: `TSAN SPSC OK accepted=50000 consumed=50000 retries=2039 head=0 tail=0`
- Build log is empty (no compiler warnings).

Baseline `engine-c/test_spsc_threads.c`:
- Strict TSan build with `-Werror`: BUILD_EXIT=0
- External 120-second timeout run: RUN_EXIT=0
- Output: `PASS: SPSC producer/renderer stress test (50000 events + 50000 patches)`
- Build log is empty (no compiler warnings).

No TSan race report appeared in either run log.

### Offline source bundle

The workflow produced `m55-offline-gcc-source.tar.gz` containing the nine
specified source files and `SOURCE_MANIFEST.txt`.

Source commit:
`0b00704e6f06ad994671b632d2babff4d7cda917`

Branch:
`test/m55-validator-spsc-tsan-2027-01-02`

Tarball SHA-256:
`503194bbd5b4b521c19f800058392b861050f6db09ced8ee3de08f1b33081248`

Independent local inspection confirmed:
- all nine source files are present;
- all nine Git blob SHA-1 values match the extracted files;
- all nine SHA-256 values match the extracted files;
- the tarball checksum file validates successfully;
- the manifest contains the actual branch name and exact source commit.

The artifact is a verified source-transfer bundle. It is not evidence that the
offline GCC 14.2.0 host has executed the bundle; that local execution remains
pending.

### Gate boundary

The clean TSan host evidence closes the previously open warning-free TSan
rerun task. It does not by itself establish target-specific atomic lock-free
behaviour, firmware integration, or real-time audio callback suitability.
The offline GCC 14.2.0 run has not yet been performed.

Do not change the protected checklists or promote any release gate on the
basis of this host evidence alone. H3 remains NOT VERIFIED pending review
against its complete acceptance criteria and any required target evidence.
