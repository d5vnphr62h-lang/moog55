# Additional M55/FM-1 patch candidates — supplied pattern batch

This batch contains eleven user-supplied stylized patch specifications. The 16-step note, gate and accent values are retained in Pattern 1. No source-recording transcription accuracy is claimed.

| Patch name | Reference | BPM | Osc 1 / Osc 2 | Cutoff Hz | Resonance | ADSR (ms; sustain) | Drive | Reverb |
|---|---|---:|---|---:|---:|---|---:|---:|
| SUPERSTITION CLAV | Stevie Wonder — Superstition (1972) | 101 | square / saw | 2150 | .34 | 1 / 150 / .14 / 110 | .38 | .16 |
| FAST CAR PLUCK | Tracy Chapman — Fast Car (1988) | 104 | triangle / sine | 1620 | .14 | 2 / 240 / .15 / 260 | .16 | .28 |
| WONDERWALL PAD | Oasis — Wonderwall (1995) | 87 | saw / triangle | 1720 | .22 | 18 / 480 / .62 / 760 | .26 | .54 |
| FLASHLIGHT BASS | Parliament — Flash Light (1977), main bass | 112 | saw / square | 980 | .58 | 4 / 220 / .30 / 140 | .56 | .08 |
| FLASHLIGHT STAB | Parliament — Flash Light (1977), accent stabs | 112 | saw / saw | 2250 | .34 | 6 / 140 / .12 / 160 | .30 | .28 |
| CHAMELEON BASS | Herbie Hancock — Chameleon (1973) | 98 | saw / square | 1240 | .46 | 2 / 195 / .24 / 130 | .36 | .12 |
| FRIENDS ELECTRIC | Gary Numan — Are 'Friends' Electric? (1979) | 116 | saw / saw | 1780 | .30 | 8 / 320 / .68 / 280 | .52 | .28 |
| BLINDED LEAD | Manfred Mann's Earth Band — Blinded by the Light (1976) | 138 | saw / triangle | 2380 | .42 | 12 / 260 / .58 / 280 | .32 | .36 |
| ROUNDABOUT LEAD | Yes — Roundabout (1971) | 132 | saw / square | 2650 | .34 | 3 / 180 / .42 / 190 | .40 | .28 |
| PLANTASIA WARM | Mort Garson — Plantasia (1976) | 92 | triangle / sine | 1420 | .22 | 22 / 420 / .48 / 680 | .14 | .56 |
| SUN MOOG IIIP | The Beatles — Here Comes the Sun (1969) | 129 | saw / triangle | 1680 | .24 | 10 / 310 / .50 / 420 | .18 | .42 |

## Conversion and limitations

- Oscillator waveforms use the existing registry: SIN=0, TRI=1, SAW=2, PUL=3; square maps to PUL.
- Envelope millisecond values are converted to seconds in the engine model.
- The supplied macro labels and normalized positions are retained in each candidate's provenance. Schema v1 only stores four parameter-ID strings; these named macros are not executable controls yet.
- Reverb decay was not supplied; the candidate model uses a provisional 1.2 seconds. This should be reviewed by listening.
- Each candidate has 16 patterns in the model. Pattern 1 contains the supplied 16 steps; Patterns 2–16 are silent placeholders.
- Candidate indices are metadata only. They do not allocate persistent factory-bank slots.
- Firmware compatibility remains NEEDS_REVIEW. Tier P validation is not audio-render, firmware conformance or physical FM-1 acceptance.

## Source-data discrepancy retained

For CHAMELEON BASS, the supplied macro named Drive is 0.40 while the engine drive parameter is 0.36. Both values are preserved in their respective source fields; the engine parameter was not silently changed.
