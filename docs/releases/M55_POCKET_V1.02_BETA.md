# M55 Pocket v1.03 BETA — firmware candidate

**Status:** validation candidate; not a stable release.  
**Source PR:** [#203](https://github.com/d5vnphr62h-lang/moog55/pull/203)  
**Branch:** `work/m55-controls-redraw-2026-12-31`

## Changes since v1.02

- Firmware identity is now **v1.03** (host expectation code `103`).
- Empty-pattern PLAY releases sequencer-owned notes through the normal owner and outbound MIDI Note Off paths.
- No-op parameter detents and clamped/idempotent edits no longer mark a patch dirty.
- DISCO CIRCUIT now matches its documented eight-step, 1/16, 126 BPM template; all eight steps remain rests until the owner supplies the bassline.
- CHARIOTS FIRE remains a live-played patch; its stored pattern contains no active gates.

## Validation gates

- [ ] FM-1 host validation for exact v1.03 code commit
- [ ] M55 host validation for exact v1.03 code commit
- [ ] User-patch persistence/migration harness for exact v1.03 code commit
- [ ] FM-1 target package build for exact v1.03 code commit
- [ ] FM1Kit static package/recovery audit for exact v1.03 package
- [ ] Downloaded package SHA-256 independently verified against embedded manifest
- [ ] Owner physical FM-1 acceptance

## Scope and limitations

- Full editable Patch Matrix and production PatchGraph are not complete.
- Cable View remains read-only.
- No bassline notes have been invented for DISCO CIRCUIT.
- Host and static package checks do not constitute physical-device acceptance.

## Package identity

Pending exact-head CI and package audit. Do not flash a package from an earlier code commit as v1.03.
