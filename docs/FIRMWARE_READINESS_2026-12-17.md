# Firmware Readiness and License Review — Maintainer Review

**Date:** 2026-12-17  
**Source:** Claude branch `claude/firmware-readiness-licence-2026-12-17`, commit `b14882be6e13c38ce93eb5807d9dc238bb455330`  
**Status:** documentation review; no firmware build, target build or hardware test was performed as part of this review.

## 1. Summary

Claude supplied two documentation files on a separate branch. The findings are useful as a firmware-readiness inventory. They are now recorded as documentation on `main`; the original branch and open PRs were not changed.

Key conclusions:

- **MPL-2.0 remains the selected license for new, original M55 code**, consistent with the licensing direction proposed in PR #18.
- **The root `LICENSE` remains blocked.** The origin/rights of the original FM-1 web player and derived HTML/CSS have not been established sufficiently.
- **The firmware host simulator has not been built.** Claude's note explicitly says the build attempt was stopped by a safety check and was not retried by another route.
- **There is no FM-1 firmware artifact and no physical hardware validation.**
- **The first System 55 module integration was merged in PR #37**: the 984 summing module and 902 VCA are connected to the C render path; a separate 911 contour primitive now exists in C and JS. This is not yet a complete module graph: 911 is not connected to the voices, and EG-A/EG-B routing is missing.

## 2. Firmware Base and Contract — Source-Inspected, Not Built

Claude reports the following pinned upstream details:

- `charlesvestal/fm1-base`: HEAD `fd959f2795cdd5a65d9ea2f7b1838d7a1acc3810`.
- The BSP submodule is `hugelton/felucca-bsp`; the exact submodule SHA has not yet been established in the report.
- The reported app interface includes `app_init`, `app_render(int32_t *lr, uint32_t n, uint32_t master_q12)`, `app_panic`, UI hooks and input functions.
- The reported template uses `APP_BLOCK 256u`; output is described as 24-bit audio in `int32_t`.
- Host-simulator instructions were read in upstream documentation, but the command `tools/build.py template --host` and the subsequent simulator run were **not executed**.

These are therefore **source-inspection findings**, not build evidence. BSP SHA, toolchain version, build environment, memory margins, audio-ISR behavior and actual host-simulator output remain open verification items. The 256-frame claim must not be generalized to the official M-VAVE SDK; that is a separate firmware base with its own contract.

## 3. License — Decision and Boundaries

### Decision

**MPL-2.0** remains the selected project license for new original M55 code. This aligns with the policy direction recorded in PR #18 and the fm1-base terms for original application files as read in Claude's report.

### Reuse

- Treat fm1-base and the BSP as separate upstream components with their own license and notice obligations; pin the BSP submodule exactly before calling a build reproducible.
- Do not treat RemoteFM1 code as one uniformly licensed package. Only files that upstream license documentation explicitly places under MPL-2.0, at a suitable pinned commit, are candidates for MPL reuse.
- GPL-3.0-only RemoteFM1 files remain outside the MPL core.
- Ableton Link remains excluded from the selected MPL firmware route.
- The license-compatibility note about JieLi binary Bluetooth/Wi-Fi libraries is an important technical/legal reason not to assume GPL linking is permitted. This document does not provide an independent legal guarantee about those binaries; verify the exact distribution terms before integration.

### Root LICENSE and SPDX

Do **not** add a root `LICENSE` or SPDX headers while UI provenance remains unresolved. This does not reject MPL-2.0 as the project choice; it blocks claiming rights over code whose origin has not yet been established.

## 4. Decision on the Original UI Files

I will not fill in an authorship or permission declaration on the owner's behalf. The original reference is in the repository without an explicit license notice. Claude's note says `web/index.html` and `web/style.css` were derived literally from it.

**Chosen safe route: rewrite `web/index.html` and `web/style.css` independently.** Use only the functional and visual requirements as the specification: FM-1 landscape layout, 27 keys, controls, 240×240 display, existing DOM contracts and current M55 controls. Do not copy source code or distinctive expressive styling from the unlicensed original.

The original HTML in `reference/original/` remains a historical reference artifact and is not placed under MPL-2.0 or redistributed as part of the MPL core. The rewritten UI must be tested separately for preservation of all IDs/classes used by `web/*.js`, responsive behavior and the existing 13 patches. Only after the replacement files are independently written and checked can their own license/provenance be recorded. The root `LICENSE` remains deferred until then.

## 5. Corrections to Status Claims

Preserve the following distinctions in all project status reports:

| Topic | Correct status |
|---|---|
| fm1-base API and callback contract | Read in upstream source |
| `APP_BLOCK 256` | Read in template source; not confirmed by a build |
| fm1-base host simulator | Not built |
| Firmware artifact | Not built / not demonstrated |
| FM-1 hardware | Not tested |
| MPL-2.0 for original M55 code | Project choice; root LICENSE not yet added |
| UI provenance | Unresolved; rewrite selected |
| System 55 module-graph vertical slice | Not implemented |

## 6. Relationship to Existing PRs

- **PR #37 was merged into `main`** as commit `eb4a4ee69bcde05ec13d04092bf078d8e4eda178`. This consolidation contains the earlier PR #36 plus corrections to the 911 test, elapsed-time precision and error propagation in `tests/run_all.sh`.
- PR #36 was closed as a duplicate of integrated PR #37.
- Older standalone prototypes PR #26–#28 were closed as superseded. Their history remains available; their alternative APIs are not retained as a second competing implementation. The per-channel inversion/enable options from #27 are not yet in the patch model; the chain test from #28 remains a useful reference for a later EG-A/EG-B integration test.
- PR #41 and #42 were merged and provide MIDI safety, explicit USB/BLE port selection, MIDI OUT, stock/RemoteFM1 profiles and stock-V16 key-LED mirroring.
- PR #38 was then merged as a small follow-up in commit `dc410c21a74fced3dcdfbd163a9a785ea0651e5e`: stock MIDI-learn defaults to absolute CC; RemoteFM1 retains its own relative mode; stock V16 key-LED messages are blocked in the RemoteFM1 profile.
- **PR #44** contained additional MIDI output/reconnect hardening, but the branch is stale and PR CI failed the standalone-bundle consistency check; the full test suite was therefore skipped. Do not merge that branch directly.
- Selected PR #44 changes are being rebuilt on a fresh branch from current `main` as **PR #45**. The FM-1-only CC123 restriction remains; the stale standalone bundle is regenerated from source. See [FM-1 / M55 event routing contract](FM1_EVENT_ROUTING.md) for the proposed next architecture step.
- Host tests and standalone-bundle checks are green. USB/BLE, iOS browser behavior and physical FM-1 controls have not yet been validated on the device.
- PR #18 and #19 remain separate licensing/documentation proposals; their content is not automatically part of `main`. PR #30 remains the substantive task for the web-player vertical slice, but its old instruction to work only on a feature branch has been superseded by the owner's later explicit instruction to record selected safe documentation directly on `main`.

Integration PRs #37, #41, #42 and #38 were merged. No firmware was flashed.

## 7. Recommended Technical Order

1. Independently rewrite `web/index.html` and `web/style.css`, preserving the existing DOM/UI contract; then run browser regression tests.
2. Integrate the 911 primitive into production voices with two independent contour instances per voice: EG-A to VCF_CUTOFF and EG-B to VCA. Follow the compatibility and test plan in [911 EG-A/EG-B integration plan](911_EG_A_EG_B_INTEGRATION_PLAN.md). Keep old patches compatible by default; add a schema extension only after C/JS equivalence and patch migration have been tested. The current 911 is a linear, 911-inspired implementation, not a historical RC reproduction.
3. Build an end-to-end module-graph vertical slice in which patch JSON, render graph, LCD and visible cables share one source of truth; preserve the existing 13 patches.
4. Run the full repository test after integrating the test-runner fixes; record the exact environment and results. Only then run the fm1-base host-simulator build in an explicitly authorized, isolated build environment; record BSP SHA and toolchain.
5. Only after that, build an empty FM-1 app and then the M55 adapter; no flashing without separate authorization, stock backup and a proven recovery path.

**PR #37 was merged at the software level, but the fm1-base target build, firmware artifact, physical FM-1 test and listening validation were not performed.**

## 8. Host CI Status (2026-12-17)

A repository workflow now exists at `.github/workflows/ci.yml`. It runs `sh tests/run_all.sh` on pushes to `main` and pull requests targeting `main`.

- Main push run `50182021823` (Actions #114): **success** — standalone bundle rebuild/diff, full `sh tests/run_all.sh`, FM1LINK tests, C/JS parity, 911 tests, sanitizers and C++17 header check.
- PR #38 run `50181836277` (Actions #113): **success** on the final PR diff.
- GitHub Pages deployment run `50182021777` (deployment #33): **success**.
- Optional Playwright/Chromium UI smoke test was skipped because Playwright is not installed on the runner.

These are host-side C/JavaScript test results and a successful Pages build/deployment. They do not prove that the fm1-base target build works, that USB-C/BLE-MIDI has been validated with a physical FM-1, or that Web MIDI is available on iOS.
