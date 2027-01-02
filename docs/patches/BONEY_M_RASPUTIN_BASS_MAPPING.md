# Boney M. — Rasputin Bass (M55 candidate)

**Stable ID:** `boney-m-rasputin-bass` · **Tempo:** 127 BPM · **Meter:** 4/4 · **Status:** candidate only.

## Source audit

- [iLoveTabs bass tab](https://www.ilovetabs.com/files/boney-m-rasputin-tab-en.pdf): specifies 4/4, 127 BPM and eighth-note resolution.
- [iLoveTabs bass score](https://www.ilovetabs.com/files/boney-m-rasputin-score-en-bass.pdf): identifies parts a–g and repeat outlines; explicitly labels itself a simplified transcription.
- [GuitarTabsExplorer bass tab](https://www.guitartabsexplorer.com/boney-m/rasputin-btab): independent community reference; its tempo indication differs slightly.
- [CoverSolutions bass-only play-along](https://www.youtube.com/watch?v=cN4LuJi5lgo): independent tab/play-along reference.

These sources are references, not a verified master transcription. The full tab's note sequence is not copied into this patch. The score's broad section/repeat outline is used only to inform arrangement roles.

## Integrated FM-1 pattern bank

The patch now contains **one sound and 16 selectable sequencer patterns**. Each pattern is 16 eighth-note steps (two bars) at 127 BPM. Pattern 0 is selected by default.

| Pattern | Arrangement role | Content |
|---:|---|---|
| 0 | Intro A | Sparse B1/A1 opening-figure adaptation; rests retained |
| 1 | Intro B | Intro repeat with short pickup |
| 2 | Verse A | Repeating low-register ostinato |
| 3 | Verse B | Answer phrase and upward movement |
| 4 | Lift A | Rising phrase |
| 5 | Lift B | Rising/falling response |
| 6 | Hook A | Strong repeated-note drive |
| 7 | Hook B | Hook variation and turnaround |
| 8 | Turnaround | Short lower-register pickup and climb |
| 9 | Verse reprise A | Return to the verse ostinato |
| 10 | Verse reprise B | Verse variation |
| 11 | Hook reprise A | Return to the main hook groove |
| 12 | Hook reprise B | Extended final-hook variation |
| 13 | Breakdown | Sparse notes and larger gaps |
| 14 | Final hook | Densest closing variation |
| 15 | Outro | Falling/sparser ending phrase |

**Important:** only the short opening figure in pattern 0 is a limited reference-derived adaptation. Patterns 1–15 are original M55 arrangement variations, not note-for-note transcriptions of parts a–g. The published repeat counts have not been encoded as automatic song-form chaining: the current patch format provides selectable patterns, not a verified song arranger.

## M55 sound design

| Parameter | M55 mapping | Value |
|---|---|---:|
| Oscillator 1 | PUL | index 3 |
| Oscillator 2 | SAW | index 2 |
| Detune | VCO2 fine | +0.8 cents |
| Filter cutoff | `params.cutoff` | 1650 Hz |
| Resonance | `params.res` | 0.18 |
| ADSR | A/D/S/R | 2 / 110 / 0.18 / 70 ms |
| Drive | `fx.drive` | 0.12 |
| Reverb | `fx.rev.mix` | 0.06 |

The sound is a subtractive-synth approximation of a tight picked-bass role. It is not a sampled electric bass and introduces no new DSP capability.

## Macro contract

The legacy macro IDs reference cutoff, resonance, drive and reverb mix. Schema v1 does not encode the named normalized mappings/ranges, so the labels are descriptive intent only and are not claimed as a complete executable macro contract.

## Validation and integration status

- Candidate JSON rewritten with 16 patterns × 16 steps and source records matching the shared schema's source-object shape.
- Local structural checks passed: JSON parses; exactly 16 patterns; exactly 16 steps per pattern; source entries have title/note fields.
- This is not a substitute for the repository's full shared semantic validator or firmware/WebPlayer runtime tests.
- Candidate remains under `shared/patches/candidates/`; current generators do not automatically promote it to the active WebPlayer library or firmware bank.
- No CI result, hardware test, merge, firmware flash or release is claimed.
- Practical next validation: load the candidate in a supported candidate-aware harness, audition all 16 patterns on FM-1, and compare the groove/section transitions against the recording. Adjust BPM and note register only from that test evidence.
