# M55 Patch Preflight Kit — audit and operating record

**Date:** 2027-01-02  
**Repository:** d5vnphr62h-lang/moog55  
**Base:** PR #225 head ea8fe1ad0325e2690a7ee3e1fc3b0bb347de6d1b  
**Working branch:** test/m55-patch-preflight-kit-2027-01-02

## Why this kit exists

The source inventory is now treated as an ongoing engineering gate, not a one-off handover. New patch authoring, firmware integration and physical FM-1 testing must preserve the distinctions between schema compatibility, renderer evidence, host regression and hardware acceptance.

## Files added

- tools/m55_patch_preflight.sh — portable host-side wrapper around the canonical engine-c regression suite.
- docs/M55_PATCH_HARDWARE_ACCEPTANCE_CHECKLIST_2027-01-02.md — repeatable manual device and patch-route checklist.

## Host preflight

Run from the repository root:

```sh
sh tools/m55_patch_preflight.sh
```

Optional compiler selection:

```sh
CC=clang sh tools/m55_patch_preflight.sh
```

The wrapper delegates to engine-c/build_and_test.sh. That suite includes the DSP regression, exhaustive typed cable compatibility matrix, patch editor tests, module tests, sanitizer runs, filter stability and voice-steal tests.

The wrapper removes the test executables produced by that suite on exit. It does not edit patch JSON, regenerate the factory bank, write firmware, access the FM-1, or write flash.

## Patch-authoring gate

For every new or modified patch:

1. Validate the canonical JSON using the repository's existing patch validator/build workflow. Run it in a clean worktree and inspect generated diffs because tools/build_patches.js also regenerates web/patches.js and docs/PATCH_LIBRARY.md.
2. Run sh tools/m55_patch_preflight.sh.
3. Record the exact source enum, destination enum, signal type and amount for each new cable.
4. Require exact-tuple renderer-effect evidence. m55_cable_compatible() alone is not sufficient.
5. Keep GATE and non-SYNC TRIGGER routes excluded unless a separate implementation and tests establish their semantics.
6. Enforce the approved four-extra-cable budget without assuming that M55_MAX_CABLES=12 has four free slots. The base/extra distinction and any capacity expansion remain an explicit owner decision.
7. Compare baseline and candidate rendering. Prove that the intended destination changes and unrelated destinations remain unaffected.
8. Keep any feedback route disabled until its delay semantics and stability have dedicated tests.
9. Complete the physical checklist before claiming FM-1 hardware acceptance.

## Hardware gate

The hardware checklist is manual by design. A host test cannot prove PI32v2 timing, physical audio behaviour, USB/BLE MIDI enumeration, screen rendering, persistence or firmware boot.

No flash, firmware deployment, persistent SAVE operation or PR merge was performed as part of this kit. Use volatile/RAM patch testing unless a separate owner-approved persistence test explicitly requires SAVE.

## Audit boundaries

The following remain read-only baselines:
- PR #216 design/control contract
- PR #218 Phase 1 read-only Matrix
- PR #220 route-safety audit
- PR #225 renderer coverage inventory
- PR #226 factory-bank expansion candidate
- PR #227 authoring/integration framework
- separate FM Tune project and its PRs/baselines

This kit is a separate branch based on the PR #225 audit head. It does not merge or modify those PRs.

## Known gaps deliberately not papered over

- No generic PatchNode/SongBlob/exec_order graph exists.
- No generic one-block feedback node exists.
- The four extra cable slots are not yet represented in the native data model.
- External MIDI Clock/PPQN sync remains outstanding.
- QUEUE_SECTION, HOLD, bus mutes and LiveTrim have no verified control allocation.
- No dedicated persistent song/arrangement flash object exists.
- No current exact-head PI32v2 runtime timing or physical acceptance result is claimed.

## Validation status

The script and checklist have been added to the working branch. The host test suite has **not** been run in this remote editing session; it must be executed in a local clone or CI. No hardware test has been performed.
