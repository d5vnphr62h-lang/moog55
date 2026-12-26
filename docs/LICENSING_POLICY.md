# M55 Pocket licensing decision and upstream policy

Decision date: 2026-12-17  
Scope: M55 Pocket source, RemoteFM1 interoperability and the future FM-1 firmware target.

This is an engineering policy based on the source licence files inspected for this project, not a legal opinion.

## 1. Project licence decision

**Use MPL-2.0 for M55-authored project code and the M55 core.**

Why:
- It is an established open-source licence with file-level copyleft: modifications to MPL-covered files remain available under MPL-2.0.
- It allows the larger project to combine separately licensed components without automatically relicensing every file under GPL.
- It matches the explicitly MPL-2.0 RemoteFM1 portable components that we may reuse and the preferred `fm1-base` firmware platform.
- It leaves the M55 application and patch formats open while preserving upstream file-level obligations.

The full MPL-2.0 text belongs in the repository root `LICENSE`. PR #13 currently carries that root licence on its branch; `main` did not contain a root `LICENSE` at this audit. Keep the licence addition in the PR and merge it only with the reviewed integration change. Do not silently add a second, conflicting root licence.

For new M55-authored source files, use:

```text
SPDX-License-Identifier: MPL-2.0
```

For documentation, patch data, screenshots and other non-code assets, record the chosen licence and provenance separately where appropriate. Do not assume a source-code licence automatically clears third-party artwork, trademarks, historical Moog documentation, screenshots or sound recordings.

### Provenance blocker: original FM-1 webplayer UI

The preserved source file `reference/original/fm1-system55-webplayer.original.html` has no explicit copyright or licence notice. The repository's `review/ORIGINAL_PLAYER_AUDIT.md` records that the HTML/CSS were reused verbatim in `web/index.html` and `web/style.css`. The original file was supplied to the project, but supply alone does not establish authorship or redistribution rights.

**Do not treat the verbatim-derived portions of `web/index.html` and `web/style.css` as M55-authored MPL-2.0 code until provenance is confirmed.** Before merging the root MPL-2.0 `LICENSE` or publishing a release, either:
1. confirm that the owner authored/owns the original player and has the right to license those portions under MPL-2.0; or
2. identify and comply with the actual upstream licence/permission; or
3. replace the verbatim-derived HTML/CSS with a clean, independently authored FM-1 interface while retaining the hardware layout requirements.

This is a distribution/licensing gate, not a reason to stop independent DSP, module-graph or firmware-platform work.

## 2. RemoteFM1: file-level reuse only

RemoteFM1 is **not** uniformly GPL. Its own `LICENSING.md` identifies a defined set of MPL-2.0 files (including `proto/rfm1.h`, `firmware/`, selected portable host-core files and selected web MIDI-map files) and a larger set of GPL-3.0-only files. The source audit for this project also records that older revisions of some portable files were GPL-3.0-only.

Policy:
1. Reuse only a file explicitly listed as MPL-2.0 in the upstream licensing manifest, from a pinned commit at or after the stated MPL licensing boundary.
2. Preserve its copyright, SPDX and licence notices unchanged.
3. Record upstream repository, exact commit SHA, original path, local path and licence in a third-party manifest.
4. Check the file's imports/includes and generated dependencies; do not assume an MPL file makes a GPL dependency safe.
5. Do not copy GPL-3.0-only RemoteFM1 site, remote host or documentation code into the MPL M55 core.
6. Protocol facts may be implemented independently. Do not copy protected implementation code or documentation prose under the guise of implementing the protocol.

The existing M55 RemoteFM1 bridge identifies itself as independently authored against the protocol and MPL-2.0. Keep that provenance clear; do not replace it with a copied GPL implementation.

## 3. Preferred FM-1 firmware foundation: fm1-base

**Preferred candidate: `charlesvestal/fm1-base` (MPL-2.0), rather than making M-VAVE's GPL SDK app the foundation.**

Reasons:
- It is explicitly designed as a firmware base/template for the FM-1.
- It provides a platform layer, host simulator, browser emulator, installer/build tools and the panel/audio/MIDI integration that M55 would otherwise need to recreate.
- Its app can use its own licence; the platform files remain MPL-2.0.
- It supports an FM-1 firmware application without requiring us to copy GPL-only RemoteFM1 site code.
- Its documented own Bluetooth stack can avoid linking JieLi's binary Bluetooth/Wi-Fi libraries when configured accordingly.

Important constraints:
- `fm1-base` is beta; its platform interface and settings may change before 1.0. Pin an exact commit and its `felucca-bsp` submodule commit before integration.
- Do not enable Ableton Link in an MPL build. The optional Link component is GPL-3.0-only and changes the firmware's distribution licence to GPL-3.0-only.
- Prefer `ble_stack = "own"` if Bluetooth is required and the own-stack build is validated; this avoids the JieLi binary Bluetooth library. Do not enable Wi-Fi or other optional parts without reviewing their dependencies.
- The build/package process still expects specified JieLi SDK package files at build time. Their licence and distribution conditions must be retained; do not commit SDK binaries or toolchains into this repository.
- The upstream build environment is Linux x86-64 or macOS through a container. We can use CI to build from source, but that does not prove installation from iPhone or hardware operation.
- Keep the FM-1 internal-memory-only requirement: do not enable the optional SD-card code or make M55 depend on an SD-card modification.

Do not import the whole fm1-base repository into M55 as copied files. First create a small firmware app in a dedicated `firmware/` area and pin the upstream base as a submodule or documented build dependency. Only bring in the minimum code that is actually needed.

## 4. Why not use M-VAVE fm1_open as the main base?

The official `m-vave/fm1_open` repository has a GPLv3 app licence with a specific FM1 SDK linking exception. The proprietary/binary engine SDK has separate device-specific terms. That exception is not a general permission to relicense the app or distribute the binary engine for unrelated hardware.

Use `fm1_open` as a reference for hardware interfaces, package formats and official updater compatibility. Do not copy its GPL app code into the MPL M55 core. If a future firmware adapter must use its GPL app source or SDK headers, isolate that adapter as a separate GPL-3.0-only WITH GPL-3.0-linking-exception component and preserve all applicable notices and source obligations.

The Firmware Hub identifies official V15 as an unchanged Apache-2.0 fallback package, while official V16 is not published there as an open-source package. Treat official stock firmware as a rollback/reference binary, not as code to incorporate into M55.

## 5. Other firmware bases reviewed

| Project | Licence / status | Decision |
|---|---|---|
| `charlesvestal/fm1-base` | MPL-2.0; beta; platform + host/browser simulator | Preferred candidate; pin and prototype before adoption. |
| `hugelton/felucca-bsp` | MPL-2.0 board-support layer | Use via fm1-base's pinned submodule; do not fork old Felucca app code. |
| `hugelton/Felucca` | GPL-3.0-only; complete instrument firmware | Do not use as the M55 base if retaining MPL for M55 core is a goal. |
| `m-vave/fm1_open` | GPLv3 app with FM1 SDK linking exception; separate binary SDK terms | Reference only; isolate any necessary SDK adapter. |
| `fm1-rust` | MIT for the repository/crate; optional audio module ports an MPL-2.0 driver. Minimal bare-metal Rust BSP with no allocator and three examples. | Worth a later feasibility review, but not the first implementation base: M55's active engine is C, and `fm1-base` supplies a fuller C platform, host simulator, browser emulator, audio and MIDI integration. |
| `w0ts/optimist` | GPL-3.0-only OR MPL-2.0 on selected files; complex provenance | Do not copy without file-by-file audit. |

## 6. Required third-party manifest

Before importing or building against an upstream project, add a row to `reference/THIRD_PARTY_COMPONENTS.md` with:

| Field | Required value |
|---|---|
| Component | Exact name and purpose |
| Upstream | Canonical repository URL |
| Pinned revision | Full commit SHA or release tag |
| Upstream path | Original file or submodule path |
| Local path | M55 path or build-time dependency |
| Licence | Exact SPDX expression; include exceptions |
| Copyright | Original notice retained |
| Modifications | None / list of changes |
| Dependencies | Direct and transitive dependencies |
| Distribution | Source/binary obligations and notices |
| Verification | Reviewer, date and source files checked |

No dependency is “open source” merely because it appears on the Firmware Hub. Check the actual repository, commit and licence before use.

## 7. Release gate

Before a public M55 release:
- root `LICENSE` is MPL-2.0 and matches M55-authored source headers;
- provenance/redistribution rights for the original FM-1 webplayer UI have been confirmed or the verbatim-derived HTML/CSS have been replaced;
- every reused RemoteFM1 file is pinned and in its MPL-licensed path/revision;
- GPL-3.0-only code is excluded from the MPL core or separately isolated under its actual licence;
- all third-party notices and binary SDK conditions are included;
- patch JSON, screenshots, logos, fonts and other assets have explicit provenance;
- source and build instructions accompany firmware binaries;
- no proprietary SDK binary or stock firmware is redistributed without the applicable permission.

This decision selects MPL-2.0 for the M55 core and fm1-base as the preferred firmware platform candidate. It does **not** claim that a firmware build, iPhone installer or physical FM-1 test has already succeeded.
