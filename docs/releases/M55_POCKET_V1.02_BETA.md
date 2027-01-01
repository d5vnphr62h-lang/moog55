# M55 Pocket v1.02 BETA — firmware candidate

**Status:** validation candidate; not a stable release.  
**Source PR:** [#203](https://github.com/d5vnphr62h-lang/moog55/pull/203)  
**Branch:** `work/m55-controls-redraw-2026-12-31`

## What is new in this candidate

- The HOME footer visibly identifies the installed firmware as **v1.02**.
- The host acceptance contract exposes firmware version code `102`.
- Factory bank is 32 protected factory patches; INIT remains a separate RAM-only starting patch.
- Eight persistent user-patch slots are present in the current bank contract.
- The existing M55 HOME/module controls, preset navigation, sequencer, ARP, 952/911 DSP and storage migration work are carried forward from the PR #203 baseline.

## Validation gates

The exact commit and package identity must be recorded here after all jobs complete.

- [ ] M55 host validation
- [ ] FM-1 host validation
- [ ] User-patch persistence/migration harness
- [ ] FM-1 target package build
- [ ] FM1Kit static package/recovery audit
- [ ] SHA-256 verified against the downloaded `.fwsc` package
- [ ] Owner physical FM-1 acceptance

## Known limitations — do not mistake this candidate for feature-complete

- Full editable Patch Matrix and production PatchGraph are not complete.
- Cable View is still read-only in this implementation.
- The DISCO CIRCUIT patch's sequencer metadata and audio-envelope behaviour need reconciliation.
- Combined acceptance for dual-911, 952 DUO, S960, sequencer and persistence remains open.
- No physical hardware test is implied by host or target CI.

## Package identity

Pending successful target build and static audit.

- Tested commit: pending
- `m55pocket.fwsc` size: pending
- SHA-256: pending
- GitHub Actions artifact: pending

No PR merge, firmware flash or public release is authorized by this candidate record.
