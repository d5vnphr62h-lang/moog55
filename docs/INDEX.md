# M55 Pocket documentation index

This index separates the current project instructions from technical references, audits and AI handoffs. Check the linked PR state before treating documents on feature branches as merged project policy.

## Project entry points

- [README](../README.md) — current webplayer status and how to run it.
- [Roadmap](../ROADMAP.md) — implementation sequence and acceptance gates.
- [Handover](../HANDOVER.md) — historical v0.5 handover; use the live README and PRs for current status.
- [AI contributor rules](../FEEDBACK_AAN_ALLE_AIS.md) — evidence, testing and collaboration requirements.
- [Copilot task list](../COPILOT_TAKEN.md) — bounded tasks and acceptance criteria.
- [Repository map](REPOSITORY_MAP.md) — directories, branches, PR dependencies and cleanup rules.
- [Licensing policy](LICENSING_POLICY.md) — MPL-2.0 decision and upstream reuse boundaries.

## System 55 architecture and fidelity

- [System 55 fidelity](SYSTEM55_FIDELITY.md) — current digital approximation and measurements.
- [System 55 gaps](SYSTEM55_GAP.md) — known differences and unimplemented modules.
- [References](REFERENCES.md) — external sources and historical references.
- [Reference archive](../reference/README.md) — canonical preserved original FM-1 player snapshot.
- [Fidelity measurements](fidelity_measurements.json) — machine-readable measurement data.
- [1974 module catalogue](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/SYSTEM55_1974_CATALOG.md) — source-checked original System 55 complement; PR #17.
- [Module graph runtime slice](https://github.com/d5vnphr62h-lang/moog55/blob/feature/module-graph-runtime-slice/docs/MODULE_GRAPH_RUNTIME_SLICE.md) — experimental graph implementation; PR #16.

## FM-1, RemoteFM1 and firmware

- [FM-1 vs M55 control mapping](FM1_VS_M55_MAPPING.md) — panel and control mapping.
- [Firmware feasibility](FIRMWARE_FEASIBILITY.md) — target and toolchain constraints.
- [Firmware roadmap](FIRMWARE_ROADMAP.md) — staged firmware work and safety gates.
- [RemoteFM1 reuse policy](REMOTEFM1_REUSE.md) — protocol and per-file licence boundaries.
- [Firmware platform decision](LICENSING_POLICY.md) — why fm1-base is the preferred candidate.
- [RemoteFM1 integration PR](https://github.com/d5vnphr62h-lang/moog55/pull/13) — host bridge and panel tests; still under review.

## Patches and preservation

- [Patch library](PATCH_LIBRARY.md) — the current 13-patch library.
- [Preset preservation requirement](https://github.com/d5vnphr62h-lang/moog55/blob/test/remotefm1-midi-worklet/docs/EXISTING_PRESET_PRESERVATION.md) — migration and round-trip requirements; PR #13.
- [UI screenshots index](screenshots/INDEX.md) — visual evidence; screenshots are not hardware-test evidence.

## Reviews and collaboration

- [Feedback protocol](../feedback/README.md) — where incoming reports and verified results belong.
- [Test matrix](../feedback/TEST_MATRIX.md) — device tests still awaiting owner execution.
- [Feedback inbox](../feedback/inbox/) — unverified reports; validate before adoption.
- [C-engine/licence audit](https://github.com/d5vnphr62h-lang/moog55/blob/review/claude-handover-audit/docs/LICENSING_AND_CODE_AUDIT_2026-12-17.md) — PR #15.
- [Earlier code/licence audit](https://github.com/d5vnphr62h-lang/moog55/blob/review/claude-handover-license-audit/docs/CODE_AND_LICENSE_AUDIT_2026-12-17.md) — PR #14.

## Gemini and Drive handoff

- [Gemini start guide](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/GEMINI_START_HERE.md) — project contract and mobile handoff instructions.
- [Single-file mobile handoff](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/GEMINI_MOBILE_HANDOFF.md) — static snapshot for Gemini on iPhone.
- [Recovered prior-chat ideas](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/PRIOR_CHAT_IDEAS_BACKLOG.md) — recorded earlier requirements and implementation priorities; shared chat transcripts still need direct review.
- [Drive folder guide](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/GEMINI_DRIVE_FOLDER_README.md) — proposed folder contents and iPhone upload route.

## Gemini on iPhone

- [Gemini start guide](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/GEMINI_START_HERE.md) — current collaboration contract and mobile upload route; PR #17.
- [Single-file mobile handoff](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/GEMINI_MOBILE_HANDOFF.md) — static Markdown snapshot to attach in Gemini from Files or Drive; PR #17.
- [Gemini handoff PR](https://github.com/d5vnphr62h-lang/moog55/pull/17).
- [Repository map/licence PR](https://github.com/d5vnphr62h-lang/moog55/pull/18).

## Evidence rule

Use the current GitHub branch and PR state for implementation decisions. Mark tests as executed only when they were actually run. A host CI pass does not prove iPhone, BLE, USB, GarageBand/AUv3 or physical FM-1 behaviour.
