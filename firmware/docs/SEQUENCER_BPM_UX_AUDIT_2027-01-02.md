# M55 sequencer BPM and menu UX audit

**Date:** 2027-01-02  
**Base:** `firmware/home-ble-pairing-2027-01-02`  
**Scope:** Pattern sequencer UI and matching WebPlayer controller behavior.  
**Status:** Initial implementation committed on the audit branch; Draft PR #231. WebPlayer counterpart is in Draft PR #233.

## Owner observation

Changing BPM is difficult even though BPM is visible in the menu, particularly while using the sequencer. The menu flow is not sufficiently discoverable. The owner asked that one of the four physical function controls be considered for a more direct BPM interaction.

## Firmware behavior verified at base

In `firmware/app/app.c`:

- `seq_settings_page == 2` is the sequencer-type selection screen.
- `seq_settings_page == 0` is the 16-step Pattern editor.
- `seq_settings_page == 1` is Pattern Settings.
- On the Pattern editor page, K1 edits the selected step note (24–96), K2 gate, K3 accent and K4 pattern length (1–16).
- On Pattern Settings, K1 edits BPM (30–300), K2 rate, K3 gate percentage and K4 swing percentage.
- BPM is drawn on both Pattern editor and Pattern Settings screens, but it can only be edited from Pattern Settings.
- The user must press SEL to leave the editor for Settings, then turn K1. This is the discoverability gap.
- The Moog 960 is a separate sequencer kind. Its clock is expressed in Hz and its K1/K2/K3/K4 assignments are different. Do not apply BPM behavior to the 960 path.

## WebPlayer behavior verified at base

In `web/ui.js`:

- The WebPlayer has a distinct mode/page navigation model (`S.mode`, `S.seqSelect`, `S.page`).
- In SEQ mode, `layout()` obtains the four encoder assignments from `M55MODEL.pagesFor()`; `turnK()` edits whichever parameter is currently assigned to that encoder.
- The WebPlayer uses the shared M55 model for the parameter state, but its sequencer page and navigation are not the same state machine as firmware's `seq_settings_page`.
- Its on-screen encoder strip is generated from the actual current assignments. Any new shortcut must update the visible assignment and keep model values, audio transport and physical MIDI controller behavior in sync.
- WebPlayer must not invent a separate BPM range or independent tempo state. The M55 model's sequence configuration remains the source of truth.

## Design proposal for firmware

Add a **contextual BPM quick-adjust mode** on the Pattern editor page:

1. Reuse one currently inactive sequencer-context function button (proposed: **ENV**) as a BPM shortcut. ENV currently has no sequencer action because its handler is gated by `!seq_ui_mode`.
2. Pressing ENV toggles a clearly indicated `BPM ADJUST` focus state. In that state, K1 adjusts BPM using the existing 30–300 clamp and existing one-unit encoder step.
3. Show the active focus and exact K1 role on the LCD (e.g. `BPM ADJUST · K1 TEMPO`). Keep the BPM value prominent.
4. Pressing ENV again or SEL exits quick-adjust focus. SEL retains its existing page-navigation role when quick-adjust is not active.
5. In normal Pattern editor focus, K1 continues to edit the selected step note. K2/K3/K4 retain gate/accent/length. No silent loss of existing functions.
6. Pattern Settings remains available and retains all current assignments. Moog 960 behavior remains unchanged.
7. Do not alter global ENV behavior outside sequencer mode.

This is a contextual mode rather than a global K1 remap. It provides a direct, discoverable one-button route to tempo adjustment while preserving step editing. The final physical key choice should be checked against the exact FM-1 panel legends and current product screen artwork before implementation; ENV is a candidate based on its currently unused sequencer-context handler, not a claim about a new hardware control.

## Menu/navigation improvements to include

- On the Pattern editor, show a concise hint that ENV opens BPM adjustment and SEL opens Pattern Settings.
- On BPM focus, show the selected control, current BPM and how to leave the focus.
- On Settings, make the four K assignments legible and keep the BPM value visible.
- Keep the select screen explicit about sequencer type and how to enter the editor.
- Keep PLAY/STOP and REC state visible; tempo adjustment must not toggle transport or recording.
- Use identical terms and values in firmware and WebPlayer.

## Required tests before acceptance

### Firmware host tests

- Enter Pattern mode and verify ENV toggles BPM focus only in the Pattern editor.
- In normal editor focus, K1 still changes selected note and does not change BPM.
- In BPM focus, K1 changes BPM and does not change selected note.
- Clamp BPM at 30 and 300; test both boundaries and a middle value.
- ENV exits BPM focus; SEL exits focus and then retains page navigation.
- K2/K3/K4 continue their existing roles outside BPM focus.
- Settings page remains unchanged.
- Moog 960 ENV and K1 behavior remains unchanged.
- BPM changes while stopped and while playing; playback remains active and step/gate ownership remains correct.
- Patch auxiliary data and playback synchronization reflect BPM changes without losing pattern data.

### WebPlayer tests

- Verify same Pattern editor / BPM focus interaction and visible knob label.
- Verify BPM range 30–300 and single-step changes from the physical FM-1 encoder input.
- Verify K1 note editing remains intact outside BPM focus.
- Verify PLAY, STOP and REC are unaffected by BPM focus.
- Verify Moog 960 remains on clock-Hz behavior.
- Verify persistence and reloading use the same M55 patch sequencer BPM value.
- Verify no duplicate or stuck MIDI notes after focus changes while transport is active.

## Implementation status (2027-01-02)

- Firmware implementation: `firmware/app/app.c` adds Pattern-only ENV BPM focus. K1 edits BPM while focused; SEL exits focus without leaving the editor; K1 resumes note editing after exit. BPM remains clamped to 30–300. Moog 960 is untouched.
- Firmware host acceptance fixture: `firmware/app/tests/basic.txt` normalizes tempo, checks focus state, one-unit adjustment, lower/upper clamp and K1 restoration. Exact-head CI is running; an earlier run exposed a fixture assumption (factory BPM was 110 rather than 100). The fixture was corrected to set 100 explicitly before assertions. Do not treat the earlier failing run as final evidence.
- WebPlayer implementation: Draft PR #233 adds the same ENV/SEL focus interaction and assigns the shared `seq.bpm` model parameter to K1 while focused. The smoke test checks one-unit change, visible assignment, return to `seq.note`, and transport continuity.

## Exact-head CI evidence (2027-01-02, follow-up)

### Firmware PR #231

- PR: https://github.com/d5vnphr62h-lang/moog55/pull/231 (open, Draft).
- Branch head at latest review: `f4bede185028cb5d61f7d297c965dd3f131d4e20`.
- Host validation run `53253444693` completed successfully after the docs-only head update. The BPM implementation code had already passed host tests in run `53253359969` at code commit `23b0fcffc0097b9327ae45c04d479b72a657461b`; the later change was documentation-only.
- The release gate reported `GATE: PASS` at the tested code commit. The uploaded artifact in the earlier run was a screenshot ZIP, not flashable firmware.

### WebPlayer PR #233

- PR: https://github.com/d5vnphr62h-lang/moog55/pull/233 (open, Draft).
- Exact tested head: `8ec52aee40c0067433cb5ddcc54f79961c898411`.
- Exact-head push workflow run `53258320173`, job `164931276352`, completed successfully. Independent WebPlayer validation, exact standalone HTML browser test, artifact identity recording and upload all completed successfully.
- Test output: 23 patch/model tests; 8 audio graph tests; 9 cabinet tests; 10 transport tests; 27 MIDI-link tests; 10 input-selection tests. FM1LINK integration tests passed. Browser result reported no console errors.
- BPM focus browser result: BPM `138 -> 139`; `focusFromSettings=false`; Pattern-editor `focus=true`; active key `seq.bpm`; transport remained running; SEL exited focus; editor key returned to `seq.note`.
- Exact standalone artifact: `m55-webplayer-8ec52aee40c0067433cb5ddcc54f79961c898411.zip`, artifact ID `18450030425`, upload ZIP SHA-256 `0ac148023910f32c53a2592f2625b90b183556a56b974396107a4c31d418e46f`.
- The uploaded ZIP digest identifies the GitHub Actions artifact archive. The workflow also generated `dist/SHA256SUMS` for the standalone HTML; the HTML digest itself was not exposed in the retrieved log excerpt and is not inferred here.

## Remaining acceptance gates

- Review exact FM-1 physical button legends and confirm ENV is the correct contextual key; this remains a product/UX acceptance decision, not a CI question.
- Physical-device test K1 BPM increments, return to note editing, PLAY/STOP/REC behavior and Moog 960 isolation.
- No firmware flash, merge or release is authorized by this audit. Both PRs remain Draft pending physical FM-1 acceptance.
