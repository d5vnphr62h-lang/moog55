# Boney M. — Rasputin Bass (M55 candidate)

**Stable ID:** `boney-m-rasputin-bass` · **Tempo:** 127 BPM · **Meter:** 4/4 · **Status:** candidate only.

## Source audit

- [iLoveTabs bass tab](https://www.ilovetabs.com/files/boney-m-rasputin-tab-en.pdf): tab marked at eighth-note resolution.
- [iLoveTabs bass score](https://www.ilovetabs.com/files/boney-m-rasputin-score-en-bass.pdf): bass clef, three-sharp key signature, 4/4, 127 BPM, parts a–g. The publisher explicitly labels this a simplified transcription.
- [GuitarTabsExplorer bass tab](https://www.guitartabsexplorer.com/boney-m/rasputin-btab): independent community tab, 128 BPM, 4/4; limited user rating.
- [CoverSolutions bass-only play-along with tabs](https://www.youtube.com/watch?v=cN4LuJi5lgo): creator states the tabs are their own transcription.

The sources are not fully consistent: tempo indications range from 124 to 128 BPM. This candidate uses 127 BPM to follow the iLoveTabs score. It does not claim that the available simplified/community tabs are an official publisher's transcription or that every note has been checked against the master recording.

## Pattern 0 — opening figure

The candidate contains a short two-bar, eighth-note-resolution playable extraction/arrangement based on the opening repeated low-register figure and its ascending/descending movement. Standard E-A-D-G tuning is assumed for fret-to-MIDI mapping. The mapped pitch vocabulary is B1 (MIDI 35), F#1 (30), C#2 (37), D2 (38) and E2 (40).

The 16 events are stored in `seq.patterns[0]` at `1/8` rate. Patterns 1–15 are intentionally inactive. They must not be presented as transcribed song sections: parts a–g still need individual note extraction and audio cross-checking before a complete arrangement can be claimed.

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

This is a subtractive-synth approximation of a tight picked-bass role, not a sampled electric bass and not a new DSP capability.

## Macro contract

The intended labels are Brightness, Bite, Drive and Room. The legacy macro IDs currently point to cutoff, resonance, drive and reverb mix. Schema v1 does not encode the normalized control positions, label-to-parameter semantics or ranges; therefore these are not claimed as fully executable named macros.

## Validation and next work

- Candidate JSON and mapping document committed to the existing PR #228 branch.
- No CI/runtime validation is claimed.
- Not promoted to the active WebPlayer library or firmware bank.
- Next transcription task: extract parts a–g from the score/tab, compare against the chosen original recording, then populate additional sequencer patterns with note durations, ties and section repeats. Confirm tuning/octave and exact tempo against the same recording before release.
