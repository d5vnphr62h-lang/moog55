# Draft: SELECT as a cursor on the module screen (owner request, 31-12)

![draft](m55-select-cursor-draft.png)

## Controls on the module screen
- **SELECT** moves a cursor. Each module has two stops: (a) the module box, (b) its parameter bar.
  Order: VCO1, VCO2, VCO3, VCF, VCA, LFO, EG-A, EG-B, NOISE, KBD, MIX, FX. FX has a second bar stop for reverb.
- **ALGORITHM** jumps to the next module type (existing behaviour), landing on the box.
- Cursor on a **box**: **K1** right = ON (1), left = OFF (0). K2-K4 do nothing.
- Cursor on the **bar**: **K1-K4** edit the four values shown.
- **REC** gets no new function. **EDIT** unchanged. Changing preset restores the original preset.

## What OFF means
| Module | OFF |
|---|---|
| VCO 1-3 | mixer level 0 and its outgoing cables disabled |
| NOISE | noise level 0 and its cables disabled |
| LFO | pitch and amp depth 0 and its cables disabled |
| FX | drive, delay mix, reverb mix 0 |
| VCF | needs an engine bypass: separate later step, shown as "ALWAYS ON" for now |
| VCA, EG, KBD, MIX | "ALWAYS ON" |

ON restores the previous values (from before OFF). After SAVE and reload, ON uses the factory value,
or 1.0 for a level if there is none.

## ChatGPT assignment GPT-7 (approved by the owner 31-12; start after GPT-6)
1. Implement on the GPT-6 integration branch; no new parallel branch.
2. OFF state must not corrupt the patch: toggle OFF then ON gives byte-identical patch data (test this).
3. Acceptance tests: cursor order; K1 on/off for VCO, NOISE, LFO, FX; K1-K4 on the bar; "ALWAYS ON" modules ignore K1; preset change restores; SAVE while OFF then load.
4. Coordinate any saved-format change with GPT-2 (accent schema): one schema bump, not two.
5. Post screenshot from the host build and `scripts/check_release_gate.sh` output on issue #168.
6. Anything not done goes under **NOT INCLUDED** at the top of the PR.

## Owner decisions
- Decided 31-12: the draft is approved, and HOME always goes to the module screen (done in #186 @786f5367).


## Implementation status — GPT-7 (31-12)

**Implemented on** `claude/m55-integration-2026-12-31`; control code is at commit `121b2345ca6dae9ea6c8334f94c3c45e90955963`. The current branch head also contains the host-screenshot capture/upload changes.

- SELECT traverses 25 stops: box/bar for VCO1, VCO2, VCO3, VCF, VCA, LFO, EG-A, EG-B, NOISE, KBD and MIX, plus FX box, FX bar and reverb bar.
- ALGORITHM jumps to the first box of the next module type.
- Box K1 is directional and idempotent: positive/right = ON; negative/left = OFF. Repeated turns in the requested state do not overwrite the saved restore snapshot.
- OFF behavior: VCO levels and outgoing routes disabled; NOISE level and routes disabled; LFO pitch/amp depths and routes disabled; FX drive/delay/reverb mixes zeroed. VCF, VCA, EG-A/B, KBD and MIX remain ALWAYS ON.
- In-memory OFF→ON restores the affected patch fields and cable-enable states byte-for-byte. Saving while OFF persists the zero levels/disabled routes. After reload, ON uses the matching factory level or 1.0 fallback for a missing level.
- FX exposes a separate reverb parameter-bar stop. The new NOISE detail page is available through the module cursor.

### Acceptance evidence

The app-level harness reports PASS for:
- `M55-HOME-CURSOR-01` — 25 stops, forward/reverse wrap and ALGORITHM jumps.
- `M55-HOME-TOGGLE-01` — VCO, NOISE, LFO and FX byte-identical OFF/ON round trips.
- `M55-HOME-ALWAYS-ON-01` — ALWAYS ON modules ignore box K1.
- `M55-HOME-BAR-01` — K1–K4 edit the selected bar; FX reverb has its own bar.
- `M55-HOME-PRESET-01` — preset changes discard volatile snapshots and reload factory values.
- `M55-HOME-SAVE-01` — OFF survives user save/load; ON after reload uses the documented fallback.

The host simulator captures [the module-box and parameter-bar screens](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52970997708/artifacts/18331889410). The host workflow, including firmware acceptance, USB host audio and the release gate, is SUCCESS on branch head `4450952de0dd5b50c19d3a3f60ae7d1a747f23a1`. The target package was built successfully on the firmware-code-identical commit `121b2345`: 617,092 bytes; SHA-256 `03d9133ff5ebeb49f2e1a8c427b8513a690a8bc0e5647f6b96f9b6ecda6a569f`. Its FM1Kit static package/recovery audit is still QUEUED; do not treat the release/package gate as complete until that job succeeds.

## NOT INCLUDED

- HOME layout refinement: the captured screens show the lower module row and seven live scope traces competing for vertical space; some labels and patch routes overlap. Keep this as a separate layout task, not part of the cursor-control implementation.
- VCF bypass remains a separate engine change; VCF is still ALWAYS ON.
- Physical FM-1 validation (encoder direction, display refresh, USB/BLE, audio performance/XRUNs) has not been performed.
- Final GPT-7 package/recovery acceptance remains pending the FM1Kit audit job for the exact firmware SHA above.

No new saved-format schema was introduced by GPT-7. The six approved sequencer patterns remain unchanged. No merge to main, flash, deployment or release was performed.
