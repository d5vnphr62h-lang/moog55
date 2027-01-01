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

- [x] FM-1 host validation — [run 53207152773](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53207152773), `GATE: PASS`
- [x] User-patch persistence/migration harness — [run 53207152810](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53207152810)
- [x] FM-1 target package build — [run 53207152922](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53207152922)
- [x] SHA-256 verified against downloaded `.fwsc` package — running
- [ ] FM1Kit static package/recovery audit
- [ ] Owner physical FM-1 acceptance
- [ ] Owner physical FM-1 acceptance

## Known limitations — do not mistake this candidate for feature-complete

- Full editable Patch Matrix and production PatchGraph are not complete.
- Cable View is still read-only in this implementation.
- The DISCO CIRCUIT patch's sequencer metadata and audio-envelope behaviour need reconciliation.
- Combined acceptance for dual-911, 952 DUO, S960, sequencer and persistence remains open.
- No physical hardware test is implied by host or target CI.

## Package identity

Pending successful target build and static audit.

- Tested code commit: `7ee3151d8dce818ffe4d0814ed962c2e66821c37`
- `m55pocket.fwsc` size: 617,092 bytes
- SHA-256: `1975d3eae1372976b46745abd31b92923cc73b83516ec48aaa6105e965322c09`
- GitHub Actions artifact: [18428009321](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53207152922/artifacts/18428009321)
- Downloaded package was extracted and re-hashed locally; the computed hash matches the build manifest exactly.
- M55 host validation run 53207152787 was cancelled after the DSP regression stage; the separate FM-1 host validation reached `GATE: PASS`.

No PR merge, firmware flash or public release is authorized by this candidate record.
