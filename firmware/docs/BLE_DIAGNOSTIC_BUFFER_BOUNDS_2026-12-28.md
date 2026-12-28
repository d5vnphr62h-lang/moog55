# M55 firmware: BLE diagnostic buffer bounds (2026-12-28)

## Scope

Project-specific firmware dependency finding for M55 Pocket. This note does not change the interop protocol, BLE transport semantics, firmware release state, or hardware-validation checklist.

## Finding A — upstream own-BLE diagnostic formatting

The M55 firmware build previously pinned fm1-base at `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`. The next relevant upstream fix is `e635cda7a27e30d6d20876a5ae2eefac511e4705` (upstream commit #131, “bt_own: the diagnostic lines stop at their buffer's end”). It introduces bounded decimal/character append helpers and uses them in `own_diag_line()` and the second line of `own_cal_log()`.

The defect description in that upstream commit reports that the 40-byte `own_diag_line()` buffer could be exceeded after the counters grew during sustained BLE traffic. This is a source-level finding, not proof of a reproduction on the M55 device.

## Finding B — independent `log_frame()` buffer capacity

At the pinned upstream revision, `device/main_fm1.c` still formats the optional `BT ll` readout into `char b[48]`. The line contains eight uint32 decimal counters and seven separators after the six-character prefix. With each counter at ten digits, the upper bound is 93 payload characters plus NUL (94 bytes). The 48-byte local array is therefore insufficient. The same 48-byte scratch buffer is used for other readout lines; increasing it to 96 bytes covers the calculated current maximum while retaining the existing 48-byte SysEx line transmission cap in `log_line_send()`.

The M55 build applies the small patch in `patches/fm1-base-main-log-buffer.patch` after checking out the exact upstream pin. It does not modify the external repository.

## Build-time regression guard

`tests/check_fm1_base_patch.sh` checks:
- exact fm1-base commit identity;
- presence of the 96-byte `log_frame()` buffer;
- presence of the upstream bounded formatter.

This guard verifies pin and patch application. It is not a dynamic stress test of BLE counters or a sanitizer run.

## Evidence status

- **SOURCE-VERIFIED:** upstream commit diff and source at the pinned revision show the bounded `own_diag_line()` / `own_cal_log()` formatter and the independent `log_frame()` buffer.
- **IMPLEMENTED IN DRAFT:** dependency pin, local source patch, and build-time guard are included in this branch.
- **CI-PROVEN — host validation:** GitHub Actions run [#1116](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52336666782), on branch commit `d8e3e86286014c6cd0efbed84499902fec5fc5e4`, completed successfully on 2026-12-28. Its log confirms checkout of fm1-base `e635cda7a27e30d6d20876a5ae2eefac511e4705`, recursive BSP checkout `e8258822aea502324422b74e9984f8bfce76ac35`, and output `fm1-base pin and M55 bounded-log patch: OK`. The workflow also completed the host simulator build, canonical engine C regression suite, app-level queue/CC characterization, host benchmark, and M55 firmware acceptance script. This is host CI evidence only; it is not target-build or hardware evidence.
- **CI-PROVEN — PI32v2 target package build:** GitHub Actions run [#279](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52339758164), on commit `c34bc3a9574aeda7fa826898dac6ed3a1d7c1c96`, completed its target job successfully on 2026-12-28. Logs confirm the fm1-base pin and local patch guard, package identity `FM-1_1200`, package size 616,895 bytes, image size 181,204 bytes, RAM `.data+.bss` 40,204 / 98,304 bytes, RAM code 3,752 / 32,768 bytes, and pool 227,672 / 344,064 bytes. The generated package SHA-256 is `3639a2703831460f8e986587f7fdb9f142329aca0aebdbfcbc3020df0ef00391`. This is a successful compile/package result, not a physical flash or runtime test.
- **CI-PROVEN — FM1Kit static package/recovery audit:** the second job in run [#279](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52339758164) completed successfully. It downloaded the target artifact and verified its SHA-256 against the package hash above. FM1Kit 0.8.0 (`80c27b9a53ca604917bc93eb23d53c7edc01c666`) reported `passes: true`, `worst: note`, and pass findings for identity (`FM-1_1200`), chip key `0x980F` and app checksum, both FM-1 flash chip variants, saved-data region separation, install compatibility, and recovery image bounds. One non-failing note states that after installation, onward installation of other firmware depends on that firmware's fixed Felucca update check. Audit report artifact: [M55-Pocket-FM1-package-audit](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52339758164/artifacts/18068442165). This is a static package/recovery audit, not a physical installation or device test.
- **CI-PROVEN — host validation rerun:** GitHub Actions run [#1128](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52341526022) completed successfully. The host benchmark and M55 firmware acceptance script both passed. This remains host validation and does not replace the exact-HEAD PI32v2 target package plus FM1Kit audit.
- **CURRENT BRANCH HEAD:** documentation/workflow-only commit `399ee4fc5a329493a59a8159d3c809f3c4b6679a` adds this diagnostic document to the target workflow path filters so evidence updates can trigger the target workflow. The target build and audit described above apply to the package-producing commit recorded in run #279. A fresh exact-HEAD target run is still required after this documentation update.
- **COMMIT-IDENTITY LIMITATION:** run #279's target and audit jobs checked commit `c34bc3a9574aeda7fa826898dac6ed3a1d7c1c96`; the PR head at the time of that note was `970cf2fba4be8d08d47e94e4eaa207fb320050d6`. Later changes were documentation/workflow-trigger changes, not firmware source or build-script changes. Nevertheless, strict exact-HEAD target evidence is not yet established; rerun the target workflow on the final PR head before treating that gate as closed.
- **HARDWARE-PENDING:** no physical FM-1 BLE stress test, 30,000+ packet run, long-duration run, or reconnect/crash test has been performed here.
- No firmware was flashed; no PR was merged; no license or product configuration was changed.

## FM1Kit report detail — extracted audit result (2026-12-28)

The JSON report from artifact [18068442165](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52339758164/artifacts/18068442165) was inspected, not inferred from the workflow's green status alone.

- Overall result: `passes: true`; `worst: note`.
- **10 checks passed; 1 non-failing note.**
- Package identity: `FM-1_1200`.
- Chip-key identity: `0x980F`; application checksum validated.
- Application image: 581,564 bytes. Package size: 616,895 bytes. The target job's package manifest SHA-256 is `3639a2703831460f8e986587f7fdb9f142329aca0aebdbfcbc3020df0ef00391`.
- Both known FM-1 flash-chip variants were checked.
- VM, BTIF and USR saved-data regions were checked as separate from the firmware image.
- Install compatibility was checked for the documented Felucca update variants and V15, V16 and m-bootloader install paths.
- Recovery bound: the image ends before `0x93000`, preserving the documented Transporter recovery route.

The single note is:

> Once installed, it installs other firmwares with Felucca's fixed update check.

Interpretation: this package's updated Felucca update-check path can install subsequent firmware packages that use the fixed update check. A later package that still relies on the original, unfixed check may fail to install. This is a compatibility caveat for onward updates, not a failed audit check.

### Evidence classification

| Evidence class | Status | What is established |
|---|---|---|
| Source/build integrity | CI-PROVEN | Pinned dependency, local patch guard and host validation |
| PI32v2 target compilation | CI-PROVEN | Target build produced the package |
| Package integrity | CI-PROVEN | Identity, app checksum and package SHA-256 checked |
| Static hardware compatibility | CI-PROVEN | FM-1_1200 identity, chip key and both flash-chip variants |
| Static saved-data separation | CI-PROVEN | VM / BTIF / USR regions lie outside the firmware image |
| Static install/recovery layout | CI-PROVEN | Documented updater paths and image end before 0x93000 |
| Physical installation / boot | HARDWARE-PENDING | No physical FM-1 installation or boot test |
| BLE stress / reconnect | HARDWARE-PENDING | No device-side sustained traffic or reconnect test |
| Audio / MIDI / runtime | HARDWARE-PENDING | No physical runtime or performance test |

The package/recovery audit is stronger evidence than a successful compiler invocation: FM1Kit processed the exact generated artifact and produced a positive report. It remains a **static** audit and must not be described as proof of physical device behaviour.

## Review and follow-up

1. Re-run the PI32v2 target package build and FM1Kit package/recovery audit on the final PR HEAD, so the exact-commit evidence gate is satisfied.
2. Keep the PR Draft / HOLD for review; do not merge or flash.
3. Before hardware acceptance, run sustained BLE MIDI traffic long enough to advance the diagnostic counters, verify stable MASTER/parameter state, confirm clean reconnect and no reset/crash, and record the exact firmware identity and test duration.
