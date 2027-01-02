# WHIP IT — source-led arrangement map

Date: 2027-01-02
Candidate: `whip-it-lib` / `WHIP IT LIB`
Recording: Devo, “Whip It” (1980), *Freedom of Choice*
Status: source map; not yet a complete note transcription

## Why this is the next arrangement target

The owner-supplied candidate already has 158 BPM and one 16-step pattern. Independent sources support 158 BPM and identify a non-standard 6/4 instrumental break. A separate multi-part arrangement reference exposes eight tracks and a section timeline. That is sufficient to map song form, but not to claim that the owner-supplied Pattern 1 is the exact synth or bass part.

## Source evidence

- Songparts recommended arrangement: 8 tracks, 3,704 notes, 2:37, 158 BPM; named parts include lead vocals 1/2, guitar, bass 1/2, synth, drums 1/2. It reports E minor as an estimated key and exposes this section timeline: Intro 0:00; Verse 0:18; Chorus 0:43; Verse 1:01; Bridge 1:10; Interlude 1:22; Verse 1:40; Chorus 2:05; Outro 2:32. URL: https://songparts.com/songs/devo/whip-it
- Sound On Sound's Classic Tracks feature confirms that the instrumental break reconfigures the main riff into 6/4. URL: https://www.soundonsound.com/techniques/classic-tracks-devo-whip-it
- Guitar Alliance / Power Tab score as recorded by Devo identifies the opening E5–D5–A5 guitar figure and the later 6/4 E5 interlude riff. URL: https://guitaralliance.net/songs/one_hit/whip_it/devo-whip_it.pdf
- Drumeo's transcription lists 158 BPM and a 4/4 intro. URL: https://d1923uyy6spedc.cloudfront.net/291296-resource-1613588094.pdf
- AllMusic describes the main riff as shared/echoed by synth, guitar and bass; it also notes that the chorus synth alternates between two notes a semitone apart, and that the interlude compresses the main riff into 6/4. URL: https://www.allmusic.com/song/whip-it-mt0008523888
- The full seven-page Guitar Alliance / Power Tab transcription provides measure-level bass-string tablature for the verse and bridge, including the E5 figure `0-0-5-7-5`, the D5/A5 response `(4)-4-2-0-0-0-3-2`, the bridge chord progression E5–G5–C5 | E5–G5–D5, and the explicit 6/4 interlude pitch sequence `0-0-5-7-5-0-0-3-2`. URL: https://guitaralliance.net/songs/one_hit/whip_it/devo-whip_it.pdf (PDF pages 2–6; measures 13–60).

## Section map for the modern M55 song layer

Times are source-reported approximate section boundaries, not exact barline positions. At 158 BPM, one quarter note is approximately 0.3797 seconds. A 16-step pattern at 1/8 rate spans two bars of 4/4; a 12-step pattern spans one bar of 6/4. The present contract supports a 16-step maximum pattern, so a 12-step 6/4 bar fits without changing the existing step shape.

| Order | Approx. start | Source section | M55 role to reconstruct | Pattern status |
|---:|---:|---|---|---|
| 1 | 0:00 | Intro | Opening synth/bass ostinato and build | Source part identity not verified |
| 2 | 0:18 | Verse I | Main recurring riff with verse articulation | Candidate Pattern 1 must be compared to source part |
| 3 | 0:43 | Chorus I | Two-note semitone synth figure; separate from guitar/bass riff | Pitch pair not yet verified |
| 4 | 1:01 | Verse II | Return of verse riff | Reuse/variation decision pending source notes |
| 5 | 1:10 | Bridge | Distinct bridge texture and transition | Exact M55-relevant part pending |
| 6 | 1:22 | Interlude | Main riff re-metered to 6/4; E5-centred guitar figure | Separate 12-step 6/4 pattern required |
| 7 | 1:40 | Verse III | Return of verse material | Reuse with source-led variation |
| 8 | 2:05 | Chorus II | Chorus semitone synth figure | Reuse/variation decision pending |
| 9 | 2:32 | Outro | Final riff and ending | Exact ending/cut-off pending |

## New note-level evidence extracted — rhythm mapping still open

The score now gives a verified source pitch/fret sequence for several guitar parts. In standard tuning, the low-E-string figures map as follows before any M55 octave transposition:

- E5 riff: open E, open E, fret 5 (A), fret 7 (B), fret 5 (A).
- D5/A5 response: parenthesized fret 4, fret 4, fret 2, open E, open E, open E, fret 3 (G), fret 2 (F#).
- 6/4 interlude: open E, open E, fret 5 (A), fret 7 (B), fret 5 (A), open E, open E, fret 3 (G), fret 2 (F#).

The printed score establishes the pitch order and the 6/4 meter. The text extraction does not establish a reliable 12-slot eighth-note onset map for all nine interlude notes, including the durations/rests. Therefore this pass records the exact pitch order but does **not** write it into candidate Pattern 2 or claim a completed 6/4 sequencer pattern. The source guitar line is also a guitar-derived M55 adaptation, not proof of the owner candidate's original synth/bass role.

## Pattern 2 — 6/4 interlude guitar-riff adaptation

The page-5 score image shows the 6/4 E5 riff with the following 12 eighth-note slot interpretation. The note order follows the printed low-E-string tab; the onset positions are read from the notation image, not inferred from the text-only tab string.

| Step | Source tab | Concert pitch | M55 MIDI mapping | Status |
|---:|---:|---|---:|---|
| 1 | E-string open | E2 | E4 / 64 | active |
| 2 | E-string open | E2 | E4 / 64 | active |
| 3 | fret 5 | A2 | A4 / 69 | active |
| 4 | fret 7 | B2 | B4 / 71 | active |
| 5 | fret 5 | A2 | A4 / 69 | active |
| 6 | rest | — | — | rest |
| 7 | rest | — | — | rest |
| 8 | E-string open | E2 | E4 / 64 | active |
| 9 | rest | — | — | rest |
| 10 | E-string open | E2 | E4 / 64 | active |
| 11 | fret 3 | G2 | G4 / 67 | active |
| 12 | fret 2 | F#2 | F#4 / 66 | active |

The M55 MIDI line is transposed up two octaves from the guitar's low-E-string register to fit the current sequencer's accepted note range. This is a deliberate instrument-range adaptation, not the original guitar octave. The score marks the figure in 6/4 and repeats it through the interlude (including a 6x repeat marking). Candidate Pattern 2 therefore has `len: 12`, a 1/8 grid and nine active notes across one 6/4 bar. Uniform gate/accent values are implementation defaults because the source articulation has not yet been translated into per-step gate/velocity values. The pattern is a monophonic guitar-riff adaptation; it does not recreate the separate sustained Gtr III chord part.

## Critical musical verification before filling patterns

### Owner Pattern 1 is not yet source-identified

The supplied note sequence uses MIDI pitches F#3, B3, C#4, G#3 and E4. These notes are not enough to identify it as the song's main guitar/bass riff, and they do not establish whether the supplied line is the synth part, bass part or a deliberate M55 adaptation. Preserve it unchanged until it is compared against a source part. Do not silently relabel it as the main riff.

### Main riff and 6/4 interlude

The score gives the guitar riff and 6/4 bar. That can be translated to a monophonic M55 oscillator sequence if the candidate is intended to reproduce the guitar line. But the M55 candidate currently claims a synth/bass identity and has its own supplied note sequence. Keep these roles separate: create a distinct guitar-riff-derived pattern only after the owner confirms that this guitar-derived line is wanted in the M55 patch, or label it explicitly as a source-derived adaptation.

### Chorus synth

AllMusic's description of the chorus synth alternating two semitone-adjacent pitches is useful, but it does not identify the exact two MIDI notes or octave. Do not guess those pitches from the key label.

### Arrangement limitations

The original recording uses separate guitar, bass, synth, vocals and drum parts. M55's current candidate sequencer is one monophonic note/gate lane per pattern. 960 row 1 is also one pitch/gate lane; rows 2/3 are CV lanes, not extra MIDI note tracks. A full multi-part arrangement requires deliberate part reduction, timbral emulation or a later DAW/multitrack layer. Do not imply that one M55 patch reproduces all eight source tracks independently.

## Proposed pattern allocation (not yet committed to candidate JSON)

- Pattern 1: preserve owner-supplied line; identify its exact source role.
- Pattern 2: source-derived main riff, if approved as the selected M55 lead line.
- Pattern 3: verse variation only if source transcription shows a real variation.
- Pattern 4: chorus semitone synth figure after exact pitches are verified.
- Pattern 5: bridge figure after source part isolation.
- Pattern 6: 6/4 interlude, 12 active eighth-note slots per bar, based on the recorded main-riff transformation.
- Pattern 7: outro ending phrase after exact source alignment.
- Patterns 8–16: reserve for documented fills, alternate phrases, intro build, or performance variations only where the recording supports them. Do not fill them merely to maximize slot usage.

## Acceptance criteria for this candidate

- Preserve the supplied Pattern 1 tuples and values until its part identity is settled.
- Every added pattern has a source citation, part label, section label, meter, step rate, phrase length and note-level provenance.
- The 6/4 section is represented with a genuine 6-quarter-note bar, not a 4/4 approximation.
- Song order/repeat counts live in a versioned modern song arrangement contract, not in unrecognized extra properties in patch schema v1.
- The arrangement is listened against the recording at 158 BPM and checked for phrase/bar alignment.
- Distinguish original-recording source material from M55 adaptations and original connective material.
