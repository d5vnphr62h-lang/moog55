# WebPlayer song patterns and factory bank v3 — 2027-01-02

## Integration baseline
- Base WebPlayer candidate: PR #215 head `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`.
- Integration branch: `webplayer/song-patterns-2027-01-02` (Draft PR #224).
- Pattern source and new patch records: PR #222 branch `feat/m55-song-patches-2027-01-02`.
- The WebPlayer and firmware remain independent consumers of the shared patch data.

## Song patterns and new factory records
Seven existing records retain their original sound design and receive only the specified sequencer tempo and active pattern:
- ALIEN DRONE — Riders on the Storm, 104 BPM.
- MONO GLIDE — Oxygène Part IV, 118 BPM.
- ENGINE IN G — Da Funk, 111 BPM.
- PULSE VAR — Blue Monday, 130 BPM.
- RAINGLASS GTR — The Wind Cries Mary, 91 BPM.
- DISCO CIRCUIT — I Feel Love, 126 BPM.
- CHARIOTS FIRE — Chariots of Fire, 120 BPM.

Three new shared factory records are included:
- Index 34 — SHINE ON (Shine On You Crazy Diamond), 68 BPM.
- Index 35 — AUTOBAHN, 160 BPM.
- Index 36 — CARS, 129 BPM.

For the seven existing patches, sound parameters, FX, macros, cables, ARP, S960, identity and factory index are preserved. The change is confined to the sequencer BPM and pattern 0.

## Bank v3 and persistence migration
- Shared factory records: 35, at indices 1–12 and 14–36.
- Index 13 remains the separate RAM-only INIT working patch; it is not a persistent factory record.
- WebPlayer preset bank schema is now v3: 35 factory patches + INIT + 8 browser-local user slots = 44 selectable entries.
- `tools/build_patches.js` validates 35 shared factory records and accepts factory indices through 36.
- `web/patches.js` contains 36 built-in entries: 35 factory records plus INIT.
- `docs/PATCH_LIBRARY.md` documents the 35 factory records and INIT.
- Saved preset migration is sequential and explicit:
  - v1: 14 factory + INIT at 14 + four user slots at 15–18.
  - v2: 32 factory + INIT at 32 + eight user slots at 33–40.
  - v3: 35 factory + INIT at 35 + eight user slots at 36–43.
  - v1 INIT/user indices are first migrated to v2, then to v3; v2 INIT/user indices shift by three. Factory indices below the previous INIT remain unchanged.

## Parameter representation limits
- Autobahn's square oscillator is represented by a 50% pulse waveform because the current engine has no separate square enum.
- Shine On and Cars request chorus, but the current patch format/runtime has no native chorus processor. Chorus is explicitly not emulated.
- The Cars third macro slot points to VCF resonance as a limited placeholder, not a chorus effect. Shine On also uses resonance as the nearest supported target for its chorus-intent slot.
- The current `macros` field stores parameter IDs only, not macro labels or per-macro default values. The supplied macro labels/values remain documented in each patch's reconstruction metadata; they are not functioning macro default positions.
- Autobahn's Delay macro targets `fx.dly.time`; delay wet mix remains a separate effect parameter.

## Tests and validation
- `tests/song-pattern-contract.test.js` now checks all ten song patterns: the seven existing patterns and the three new factory patterns, including exact BPM, rate, gate, swing, all 16 notes/gates/accents and valid ranges.
- `tests/shared_contract.test.js` checks the 35-record bank, indices, schema ceiling, module/port compatibility, and v1/v2-to-v3 preset migration.
- `tests/patches.test.js` checks the 36 built-in entries, patch validity, audio render behaviour, cable effects and documentation headings.
- `tests/ui_smoke.py` iterates through all 35 factory patches plus INIT and exercises all eight user slots.
- The generated bundle contains 36 built-in entries. WebPlayer standalone validation run [#53241948217](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53241948217) passed on exact branch head `57fbf97bbbf180a61d67a4c2b40925a5df6e6922`. The uploaded standalone artifact is `m55-webplayer-57fbf97bbbf180a61d67a4c2b40925a5df6e6922`, artifact ID `18442008687`, SHA-256 digest `cd322b948cb0664221183a715d48675ffc50ab4e855ab4c8f703a71a5b9166e3`.

## Cross-runtime parity and separate firmware gate
A direct parity audit compared the ten song-related records in this WebPlayer shared factory bank with the firmware root patch bank in PR #229. The first comparison found three stale sequencer metadata values in firmware (RAINGLASS GTR, DISCO CIRCUIT and CHARIOTS FIRE: rate/gate/swing only); these were corrected in the firmware branch. A repeat comparison found zero mismatches across id, name, index, params, FX, macros, cables and the full sequencer object for all ten records. The firmware C harness now asserts BPM, rate, gate, swing and all step data.

This WebPlayer PR still does not update native C factory tables or firmware settings migration; those changes remain in the separate firmware PR #229. Physical FM-1 storage, MIDI/BLE behaviour and hardware acceptance remain separate checks.

## Release boundary
Draft PR #224 remains unmerged. No Pages deployment, release or firmware flash has been performed.
