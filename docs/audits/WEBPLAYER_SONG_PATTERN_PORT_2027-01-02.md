# WebPlayer song-pattern port — 2027-01-02

## Integration baseline
- Base WebPlayer candidate: PR #215 head `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`.
- Integration branch: `webplayer/song-patterns-2027-01-02`.
- Source pattern updates: PR #221 (`fix/song-patterns-2027-01-02`) and PR #222 (`feat/m55-song-patches-2027-01-02`).

## Scope ported
Only the `seq` object was copied for each of the seven existing factory records:
- ALIEN DRONE — 104 BPM, 1/16.
- MONO GLIDE — 118 BPM, 1/16.
- ENGINE IN G — 111 BPM, 1/8.
- PULSE VAR — 130 BPM, 1/16.
- RAINGLASS GTR — 91 BPM, 1/8.
- DISCO CIRCUIT — 126 BPM, 1/16.
- CHARIOTS FIRE — 120 BPM, 1/8.

For each record, the source and WebPlayer candidate were compared after removing `seq`; the remaining JSON was byte-structure-equivalent after parsing. Patch identity, factory index, modules, sound parameters, FX, macros, cables, ARP and Moog 960 settings were preserved. All seven retain their 16-pattern bank and use pattern 0 as the active pattern.

The two source audit reports are carried forward unchanged:
- `SONG_PATTERN_CORRECTIONS_2027-01-02.md` (PR #221): three song-inspired patterns, explicitly arrangement cues rather than note-for-note transcriptions; unidentified Doors patch remains out of scope.
- `SONG_PATCH_EXPANSION_2027-01-02.md` (PR #222): four sequencer updates and a separate factory expansion gate.

## WebPlayer-specific regression
Added `tests/song-pattern-contract.test.js`, asserting exact identity, tempo, rate, gate, swing, active pattern, 16-pattern bank, all 16 notes/gates/accents and value bounds for all seven records. Wired it into `webplayer-test.sh`, not firmware's `tests/run_all.sh`, preserving the independent product test boundary.

## CI failure diagnosis for run 53238371882
The workflow checked out the `fix/song-patterns-2027-01-02` contract branch and invoked `sh webplayer-test.sh`; that branch did not contain the WebPlayer-only runner, so the shell failed with:
`sh: 0: cannot open webplayer-test.sh: No such file`.
The WebPlayer test suite did not start. This is a workflow/base-branch mismatch, not a failing song-pattern assertion and not a green validation result.

## Explicitly not ported
The three proposed new factory patches (Shine On You Crazy Diamond, Autobahn, Cars) remain blocked. The source report identifies a factory-index/schema capacity ceiling at 33, bank/runtime capacity work, unsupported chorus/tremolo semantics, and macro-default representation gaps. They must not be added as schema-invalid JSON or silently approximated. Treat them as a separate cross-runtime capacity/design task.

## Release boundary
This is a Draft WebPlayer follow-up stacked on #215. It does not change firmware, shared schema capacity, MIDI mapping, DSP implementation or storage format. No merge, Pages deployment, release or firmware flash is included. CI must pass on this exact branch head before the seven pattern updates are treated as validated.
