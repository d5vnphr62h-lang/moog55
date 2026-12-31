# PR #194 HOME reconciliation record

**Date:** 31 December 2026  
**Branch:** `integration/m55-ui-seq-2026-12-31`  
**PR:** #194 (Draft)  
**Implementation HEAD:** `ea1b596013137b6013d6893034edf0f7fcea2a18`

## Starting point

The integration branch already contained a HOME topology renderer, but its interaction model differed from PR #186. The branch also contained a selected-module cable summary at the bottom of HOME. That existing presentation was retained rather than replaced with the #186 K1–K4 parameter strip.

## Implemented reconciliation

- Firmware startup now selects the HOME patch overview after loading the saved preset.
- HOME is an idempotent destination; pressing HOME while already there does not toggle into module detail.
- EDIT exits HOME into the selected module with EDIT enabled. A subsequent EDIT press locks editing, preserving the explicit EDIT ON/EDIT LOCK contract.
- HOME exits the sequencer editor and stops active sequencer playback; it also stops an active arpeggiator before displaying the overview.
- SELECT continues to advance the highlighted HOME module; ALGORITHM/SELECT navigation and the existing Cable View remain in place.
- HOME retains the integration branch's cable summary and patch topology rendering.
- HOME now shows CPU and xrun telemetry in the header, and the frame refresh path continues to update that telemetry while HOME is visible.
- FX is marked active in the module topology when drive, delay, or reverb is enabled.

## Deliberate non-port

PR #186 enabled K1–K4 parameter changes while HOME was visible. That behaviour was not copied: the established integration contract requires EDIT ON before changing sound parameters. HOME therefore remains an overview/navigation surface; parameter edits happen in module detail with EDIT enabled.

## Tests added or adjusted

`firmware/app/tests/basic.txt` now checks:
- HOME is the initial screen after boot.
- HOME is idempotent.
- EDIT enters module detail and enables editing; a second EDIT locks editing.
- HOME returns to the overview.
- HOME exits the sequencer editor.
- Existing HOME navigation tests use EDIT, rather than a second HOME press, to enter module detail.

## Evidence status

- Source edits and host-simulator test-script edits are committed on the PR #194 head.
- Exact implementation HEAD: `ea1b596013137b6013d6893034edf0f7fcea2a18`.
- GitHub Actions workflow-run queries for this exact SHA returned no runs for either push or pull_request events; the combined commit status returned no checks. Therefore **the host tests have not been demonstrated as passing**.
- PR #194 remains Draft. GitHub currently reports `mergeable=false`; this record does not infer whether that reflects conflicts or another mergeability state.
- No firmware package, physical flash, merge, or main-branch change is included.

## Next verification

Run the repository's existing host-simulator test workflow against the exact HEAD above. Inspect any failure before proceeding to the factory-bank port. Do not treat this implementation as accepted until the HOME tests and full existing host suite pass on the same commit.
