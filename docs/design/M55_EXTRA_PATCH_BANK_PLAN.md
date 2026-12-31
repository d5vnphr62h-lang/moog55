# M55 extra patch bank expansion — implementation plan

**Status:** owner-authorised implementation work, 31 December 2026  
**Target branch:** `integration/m55-ui-seq-2026-12-31`  
**Scope:** bring the additional original sound patches into the FM-1 firmware bank without changing the six owner-approved sequencer patterns.

## Important distinction

Display-name changes are not a copyright workaround. The patches must remain independently authored; no copied melody, recording, arrangement, or distinctive protected expression may be introduced. Keep accurate provenance in source metadata and internal documentation. A neutral title does not cure copied musical content.

## Candidate inventory

| Source title / identifier | Proposed FM-1 display name | Source |
|---|---|---|
| ATOMIC PULSE | REACTOR PULSE | `patches/candidates/atomic-main-pulse.json` |
| ATOMIC BASS | REACTOR BASS | `patches/candidates/atomic-pulse-bass.json` |
| ATOMIC TWANG | CHROME PLUCK | `patches/candidates/atomic-twang-lead.json` |
| ATOMIC SWELL | AFTERGLOW PAD | `patches/candidates/atomic-pad-swell.json` |
| CHILD IN TIME BASS | LONG ARC BASS | `patches/candidates/child-in-time-bass.json` |
| WIND CRIES MARY GUITAR | RAINGLASS GUITAR | `patches/candidates/wind-mary-guitar.json` |
| I FEEL LOVE | DISCO CIRCUIT | `feature/i-feel-love-chariots-preset-port` (source branch; exact source files must be audited) |
| CHARIOTS OF FIRE | SOLAR BRASS | `feature/i-feel-love-chariots-preset-port` (source branch; exact source files must be audited) |

Names are proposals and are not yet a committed rename of the source JSON. Keep display names within the FM-1's 15-character field.

## Current firmware inclusion finding

The six candidate JSON files in PR #189 are under `patches/candidates/`; the current factory generator scans only numbered files matching `[0-9][0-9]-*.json` and explicitly requires exactly 14 factory patches. Candidate files are therefore not compiled into the current factory firmware table.

The I FEEL LOVE / CHARIOTS OF FIRE branch is not proven to be included in the target branch's factory generator or firmware package. Audit its exact files and history before porting.

## Approved bank expansion direction

Owner has authorised expansion beyond the current 14-factory-preset limit. Implement an explicit bank-capacity change; do not silently overload existing slots or alter INIT's RAM-only status. Preserve existing factory preset order and all six approved song patterns.

Required implementation work:
1. Audit and port all eight sound-patch sources into canonical numbered factory JSON entries.
2. Update the generator's exact-count assumptions, generated C table, name table, and all compile-time bank constants consistently.
3. Update preset selection, display numbering, save/load validation, user-patch slot boundaries, and any WebPlayer/firmware shared bank contract.
4. Keep INIT RAM-only and do not count it as a persistent factory slot.
5. Preserve source provenance and record any content that is excluded or not independently verified.
6. Regenerate generated C from canonical JSON; never hand-edit generated output.
7. Add tests asserting the full factory count, every new patch's identity and retrieval, stable old preset indices, user-slot boundaries, and persistence migration.
8. Verify target RAM/flash budget and FM-1 display truncation for all proposed names.

## Release and integration gates

- Keep #181 ALGORITHM/SELECT navigation and Cable View/editor behaviour.
- Keep #186 HOME patch topology, active module indication, cable rendering and normalled routes.
- Integrate #190 sequencer and Moog 960 work without changing the six approved patterns.
- Integrate #187 DUO source-ownership/panic regressions.
- Preserve `fix/m55-dual-nor-compat-2026-12-29` in `.github/workflows/m55-fm1-target-build.yml`.
- Do not modify `scripts/check_release_gate.sh` to obtain a pass.
- Host, target, persistence, FM1Kit and release gate must pass on the same final commit before packaging.
- No merge to main, physical flash, or release without separate owner approval.

## Not included until verified

- Physical FM-1 listening/operation validation.
- Any assertion that the candidate patch names or sounds are legally cleared for public distribution.
- Any pattern or melody changes to the six owner-approved sequencer patterns.
