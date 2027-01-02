# Bowie and Queen patch candidate mappings

These five records are candidate conversions of the supplied parameter sets and 16-step patterns. They are not verified note-for-note transcriptions of the commercial recordings.

## Shared conversion rules
- The supplied sequence is stored as Pattern 1, exactly as given. Patterns 2–16 are silent placeholders; no additional arrangements have been invented.
- Waveforms use the existing M55 registry: SIN=0, TRI=1, SAW=2, PUL=3. Square maps to PUL.
- Envelope times are converted from milliseconds to seconds.
- Schema v1 stores four macro parameter IDs, not the supplied macro labels and normalized positions. Those remain in provenance and are not executable macro controls.
- No chorus DSP exists in the current M55 engine. “ChorusDetune” remains source metadata; detune uses existing oscillator fine tuning.
- Reverb decay was not supplied; 1.2 seconds is provisional pending listening review.
- Candidate index is metadata, not a persistent factory-bank slot. Firmware compatibility remains NEEDS_REVIEW.

## Candidate summary

| Candidate | Reference | BPM | Oscillators | Cutoff / resonance | ADSR ms | Drive / reverb |
|---|---|---:|---|---|---|---|
| ASHES RIFF | David Bowie — Ashes to Ashes (1980) | 120 | TRI / SIN | 1320 Hz / .20 | 14 / 390 / .45 / 540 | .16 / .50 |
| HEROES DRONE | David Bowie — Heroes (1977) | 114 | SAW / TRI | 1820 Hz / .56 | 180 / 900 / .88 / 1400 | .30 / .74 |
| ANOTHER ONE BASS | Queen — Another One Bites the Dust (1980) | 110 | PUL / SAW | 1120 Hz / .24 | 2 / 155 / .18 / 110 | .42 / .10 |
| BOHEMIAN RIFF | Queen — Bohemian Rhapsody (rock riff) | 144 | SAW / PUL | 2720 Hz / .36 | 2 / 210 / .58 / 190 | .68 / .24 |
| BOHEMIAN OPERA | Queen — Bohemian Rhapsody (opera section) | 132 | SAW / PUL | 2480 Hz / .44 | 28 / 260 / .52 / 420 | .28 / .64 |

Each candidate's seq.patterns[0].steps preserves the supplied 16 note/gate/accent values. Patterns 2–16 are silent placeholders, not implied song arrangements.
