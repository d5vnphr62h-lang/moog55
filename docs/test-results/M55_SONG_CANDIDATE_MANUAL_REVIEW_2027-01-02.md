# M55 song-candidate manual review — 2027-01-02

## Scope

Review of the current song-arrangement branch and stacked Draft PR #232. This record distinguishes manual inspection from automated test execution.

## Sweet Dreams candidate

File: `shared/patches/candidates/sweet-dreams-bs.json`

Compared against the patch-framework base branch candidate:
- Base blob: `54453dac5da342838b7ab72318a6a774b302f169`
- Changed blob: `6338f6031e28c404d05ce60d2462e09027d88256`

Manual checks performed:
- JSON parsed successfully.
- Required top-level candidate fields are present.
- Exactly 16 pattern slots remain.
- Every pattern retains 16 step objects and valid length 1–16.
- MIDI note values in all patterns are within the WebPlayer model's 24–96 range.
- Gate and accent values are numeric and within 0–1.
- Pattern 2 contains 16 active notes; its MIDI range is 55–63.
- Pattern 1 is byte-for-byte unchanged.
- All fields and all other patterns are unchanged relative to the base candidate; the only semantic patch-data change is Pattern 2.

This is a manual mirror of selected checks from `tools/m55-patch.js` and `web/model.js`. It is **not** an execution of `node tools/m55-patch.js validate --id sweet-dreams-bs`, and does not prove full `M55MODEL.validate()` success.

## Whip It candidate

File: `shared/patches/candidates/whip-it-lib.json`

- Owner-supplied Pattern 1 remains unchanged.
- Only source provenance text was extended with the extracted score sequences.
- No new note pattern was added because the available text extraction does not establish exact 12-slot eighth-note onsets/durations for the 6/4 interlude.

## Take On Me candidate

File: `shared/patches/candidates/take-on-me-arp.json`

- Candidate note data remains unchanged.
- Documentation only reconciles the four-bar drum-only description with the separate bass transcription's eight-bar bass-entry description. These are treated as part-specific evidence, not forced into one global count.

## CI / automated status

- Previous GitHub Actions run #85 validated 33 candidates on the earlier candidate/runtime tree.
- The current Sweet Dreams Pattern 2 change was made after that run.
- A workflow-run lookup for the current PR head commit `263fdec2c59c230e6ea12dd21b44370415b6a1dd` returned no associated run.
- The connected GitHub integration in this session exposes workflow-run inspection and log retrieval, but no workflow-dispatch/run operation. No claim is made that CI or the official candidate validator ran on this head.

## Outstanding gates

1. Execute `node tools/m55-patch.js validate --all` on the exact PR head.
2. Run candidate regression tests and WebPlayer transport/model tests on that exact head.
3. Run renderer tests where a new pattern or routing change affects audio.
4. For Whip It, resolve exact rhythm/onset mapping from the score image before encoding the 6/4 pattern.
5. For Take On Me, verify part-specific bar alignment and identify the source role of owner Pattern 1.
6. Perform listening comparison before claiming arrangement fidelity.

## Boundary

Draft candidate work only. No schema/runtime implementation, factory-bank promotion, persistent bank write, firmware build/flash, physical FM-1 acceptance, merge or release.
