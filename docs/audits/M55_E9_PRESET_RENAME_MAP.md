# E9 — preset display-name mapping

**Branch:** `work/m55-controls-redraw-2026-12-31`  
**Scope:** six owner-requested sound-design candidates, mapped to the canonical factory-bank entries. Preset numbers are the FM-1 one-based positions shown by PRESET.

| Source candidate name | Approved display name | Factory preset |
|---|---|---:|
| ATOMIC PULSE | REACTOR PULSE | 15 |
| ATOMIC BASS | REACTOR BASS | 16 |
| ATOMIC TWANG | CHROME PLUCK | 17 |
| ATOMIC SWELL | AFTERGLOW PAD | 18 |
| CHILD BASS | LONG ARC BASS | 19 |
| MARY GUITAR | RAINGLASS GTR | 20 |

## Source verification

The source candidate names were read from the six JSON files on `claude/atomic-patches-2026-12-30`. The destination names and factory numbers were checked against the canonical numbered files on this branch:

- `patches/16-reactor-pulse.json` — `factory-16`, REACTOR PULSE
- `patches/17-reactor-bass.json` — `factory-17`, REACTOR BASS
- `patches/18-chrome-pluck.json` — `factory-18`, CHROME PLUCK
- `patches/19-afterglow-pad.json` — `factory-19`, AFTERGLOW PAD
- `patches/20-long-arc-bass.json` — `factory-20`, LONG ARC BASS
- `patches/21-rainglass-gtr.json` — `factory-21`, RAINGLASS GTR

The source candidate's `name` field is used as the “source candidate name” above; these are not asserted to be former factory-bank names. The preset numbers are one-based UI positions (factory IDs 16–21 correspond to UI positions 15–20 because the original 14 factory entries occupy positions 1–14).

## Naming note

The candidate audit used the longer proposed wording “RAINGLASS GUITAR”; the canonical firmware display name is `RAINGLASS GTR`, matching the owner-requested E9 wording and the FM-1 display-name limit. No musical content or sequencer pattern is changed by this mapping.

This is a name/slot mapping only. It is not a sound-quality, copyright-clearance, or physical-device acceptance statement.
