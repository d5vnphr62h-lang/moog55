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

## ChatGPT assignment GPT-7 (only after GPT-6 is done and the owner approved this draft)
1. Implement on the GPT-6 integration branch; no new parallel branch.
2. OFF state must not corrupt the patch: toggle OFF then ON gives byte-identical patch data (test this).
3. Acceptance tests: cursor order; K1 on/off for VCO, NOISE, LFO, FX; K1-K4 on the bar; "ALWAYS ON" modules ignore K1; preset change restores; SAVE while OFF then load.
4. Coordinate any saved-format change with GPT-2 (accent schema): one schema bump, not two.
5. Post screenshot from the host build and `scripts/check_release_gate.sh` output on issue #168.
6. Anything not done goes under **NOT INCLUDED** at the top of the PR.

## Open for the owner
- Should HOME always go to the module screen (details only via EDIT)? Proposed by Claude, not yet answered.
