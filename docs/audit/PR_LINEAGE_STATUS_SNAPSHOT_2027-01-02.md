# Moog55 PR lineage status snapshot — 2027-01-02

**Repository:** `d5vnphr62h-lang/moog55`  
**Audit branch:** `audit/control-room-baseline-2027-01-02`  
**Purpose:** Record a fresh metadata snapshot of selected integration-critical PRs. This is supplementary to `MOOG_CONTROL_ROOM_AUDIT_BASELINE_2027-01-02.md` and is not a full PR inventory.

## Status snapshot

The following status/base/head fields were fetched from GitHub on 2027-01-02. PR states can change; re-fetch before acting.

| PR | State | Draft | Base | Head | Title / significance |
|---:|---|---|---|---|---|
| #143 | closed, not merged | yes | main | `integration/remotefm1-selective-port-2026-12-26` | Selective RemoteFM1 protocol port. Closed without merge; do not assume production integration. |
| #144 | closed, not merged | yes | main | `integration/remotefm1-runtime-adapter-2026-12-26` | Isolated RemoteFM1 runtime adapter. Closed without merge. |
| #145 | open | yes | main | `integration/remotefm1-production-optin-2026-12-26` | RemoteFM1 production opt-in with release safety. Still a draft; no production acceptance implied. |
| #163 | open | yes | — | — | Bounded FM1 base BLE diagnostic formatting; relevant to the #163–#190 historical chain. |
| #186 | open | yes | — | — | HOME patch view with cables between modules; must be checked as part of the firmware UI integration line. |
| #190 | open | yes | — | — | Song patterns and independent Moog 960 sequencer; not by itself the complete UI integration base. |
| #192 | open | yes | `claude/m55-home-patchview-2026-12-29` | `integration/m55-audit-pr191-2026-12-30` | Corrective audit #163–#190. Its PR body records the confirmed #186/#181 omission from #190 ancestry. |
| #193 | closed, not merged | no | `integration/m55-ui-seq-2026-12-31` | `claude/m55-home-patchview-2026-12-29` | Temporary integration of #186 HOME patch view into the GPT-6 branch; closed without merge. |
| #194 | open | yes | `integration/m55-audit-pr191-2026-12-30` | `integration/m55-ui-seq-2026-12-31` | Draft integration of FM-1 UI, sequencer and expanded factory bank. Requires exact branch/commit review; not merged. |
| #195 | open | yes | `claude/m55-integration-2026-12-31` | `feature/webplayer-expanded-editor-2026-12-31` | WebPlayer 32-patch bank, 8 user slots and patch editor. Separate base from #194; do not assume it is in #194. |
| #213 | open | yes | `webplayer/ios-hud-fullscreen-2027-01-01` | `webplayer/fm1-m55-controller-profile-2027-01-02` | Native M55 FM-1 MIDI controller profile. |
| #215 | open | yes | `webplayer/ios-hud-fullscreen-2027-01-01` | `webplayer/m55-controller-visual-2027-01-02` | Controller profile and visual controls; shares a base with #213 but is a separate head. |
| #217 | open | yes | `claude/m55-integration-2026-12-31` | `docs/m55-fm1-midi-contract-2027-01-02` | Native FM-1 M55 MIDI contract documentation; separate base from #213/#215. |
| #224 | open | yes | `webplayer/m55-controller-visual-2027-01-02` | `webplayer/song-patterns-2027-01-02` | WebPlayer song patches and factory bank expansion to 35; stacked on #215's head. |
| #225 | open | yes | `feature/m55-patch-matrix-phase1-2027-01-02` | `audit/m55-phase2-route-render-coverage-2027-01-02` | Patch Matrix route candidates and renderer coverage audit. |
| #229 | open | yes | `feature/m55-patch-matrix-phase1-2027-01-02` | `feat/m55-factory-bank-35-2027-01-02` | Firmware factory bank expansion to 35 and settings v3 migration. Separate head from #225, sharing its base. |
| #230 | open | yes | `feat/m55-song-patches-2027-01-02` | `feat/m55-patch-framework-tier-p-2027-01-02` | Patch Framework Tier P validation; base is the song-patch branch, not necessarily #229's branch. |

## Key lineage implications

1. **RemoteFM1:** #143 and #144 are closed without merge. #145 remains a draft. Do not describe the RemoteFM1 runtime/protocol as production-integrated without locating an independently merged implementation and verifying its current source.
2. **Firmware UI/sequencer:** #192 records the corrective audit. #193 is closed without merge. #194 remains a draft integration line. Inspect its actual tree and CI before describing the integration as complete.
3. **WebPlayer:** #195, #213, #215, #217 and #224 are open drafts on multiple bases. #224 is stacked on the #215 head, while #217 is based on a different integration branch. Reconcile dependencies and compare actual trees before assuming a single integrated WebPlayer/MIDI feature set.
4. **Patch Matrix / bank / framework:** #225 and #229 share a base but are separate heads. #230 starts from a song-patch branch. The route renderer audit, firmware bank migration and patch validation work must be reconciled, not treated as one already-integrated change.
5. **Issue #168:** #168 is an issue/roadmap, not a pull request. A PR lookup for #168 returning 404 is expected and must not be interpreted as a missing issue. Use the issue endpoint for its content and discussion.

## Verification still required

- Fetch the full PR diffs and changed-file lists for each open candidate.
- Compare each head with its base and with the intended integration branch.
- Record exact commit SHAs, not just branch names.
- Check whether dependencies are included by ancestry or only referenced in PR descriptions.
- Fetch workflow runs for exact current head SHAs; do not infer CI from stale PR body text.
- Confirm whether closed-unmerged PR code was selectively ported elsewhere before calling it lost.
- Recheck branch states immediately before any implementation or integration decision.

## Non-claims

This snapshot does not establish that any open draft is mergeable, tested, complete, safe to flash, or approved. It does not authorise merges, firmware flashing, licence changes, releases or branch deletion.
