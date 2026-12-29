# Dual-JEDEC guard in the SPL-started update loader — 2026-12-29

## Scope

This change selectively ports the loader patch from PR #170 onto the current PR #172 integration baseline. It does not import the older PR #170 branch wholesale.

The build remains pinned to `tidelands/fm1-base` commit `e635cda7a27e30d6d20876a5ae2eefac511e4705`. The M55 build applies the version-controlled patch `firmware/patches/fm1-base-loader-dual-jedec.patch` to the pinned `bsp` submodule after applying and checking the existing main diagnostic-buffer patch.

## Guard behaviour

- The SPL-started update loader independently reads the flash JEDEC identity after BSS initialization.
- It retries the JEDEC read up to three times.
- The shared `FM1B_FLASH_JEDEC_OK` allowlist remains the authority for supported parts.
- When the part is not accepted, the loader displays `UNSUPPORTED / NO FLASH WRITES`.
- Erase, program, erase-begin and erase-end paths are guarded; an OTA request is ignored on an unsupported part.
- The patch does not change the app-side flash gate or the shared allowlist.

The reason for an independent loader-side check is that the app's `flash_ok` state does not survive reset into the SPL-started loader. A stale update record must not authorize writes to an unsupported flash part.

## Integration and validation

Source ported from PR #170, exact source head `1aad321bb9c343398f04f8d6e1345e8bf0db9494`. Its earlier target workflow run `52389557776` completed the target build and the explicit loader-gate grep checks successfully; its FM1Kit audit job was cancelled, so that run is not evidence of a completed static package/recovery audit.

The current integration branch must independently pass:
- host validation;
- PI32v2 target package build;
- explicit loader-gate source checks;
- FM1Kit static package/recovery audit on the exact generated package;
- user-patch persistence harness.

No result from PR #170's older base substitutes for these exact-head checks.

## Evidence boundary

This is source/build integration only. CI does not prove physical loader execution, JEDEC behaviour on either flash-chip variant, safe rejection on an unsupported part, mask-ROM UBOOT recovery on hardware, or successful installation/boot. Those remain HARDWARE-PENDING.

This change does not authorize flashing, merging, or changing the repository licence.
