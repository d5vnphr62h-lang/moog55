# TAKE ON ME — source-led full arrangement map

Date: 2027-01-02
Candidate: `take-on-me-arp` / `TAKE ON ME ARP`
Recording: a-ha, “Take On Me” (1985)
Status: source-backed arrangement map; not yet a complete note-level transcription

## Source findings

- MuseScore's score/riff article identifies A major, 169 BPM and 4/4. It describes the first four bars as drums only, followed by sustained Bm(add9)/A harmony, and says the signature riff does not enter until bar 13 (approximately 17 seconds). It also documents the verse, chorus and bridge harmonies. URL: https://musescore.com/news/features/a-has-take-on-me-chords-and-the-riff-furuholmen-wrote-at-15/
- MuseScore's separate harmony article describes the vocal architecture and the A-major verse, chorus and bridge progressions. URL: https://musescore.com/news/features/how-a-ha-wrote-take-on-me-around-morten-harkets-impressive-vocal-range/
- Hooktheory identifies the intro, verse/pre-chorus, chorus and bridge in A major, 4/4, 169 BPM. URL: https://api.hooktheory.com/theorytab/view/a-ha/take-on-me
- Sheet Music Boss's piano tutorial provides approximate recording landmarks: intro/verse 1 at 0:03, chorus at 0:38, verse 2 at 1:01, chorus at 1:19, instrumental at 1:42, verse 3 at 2:20, chorus/outro at 2:38. These are video/player landmarks, not exact score barlines. URL: https://www.youtube.com/watch?v=lKqmO2Edku0
- A dedicated bass transcription confirms 169 BPM and includes an eight-bar drum-only intro before the bass enters at bar 9. URL: https://chrisphillipsbass.co.uk/wp-content/uploads/transcriptions/Take%20On%20Me.pdf

### Intro source reconciliation

The MuseScore riff article describes four opening drum-only bars, then sustained Bm(add9)/A harmony, with the signature riff entering at bar 13. The dedicated bass transcription labels eight bars as drum-only before the bass enters at bar 9. These statements concern different score/part representations and must not be collapsed into one universal “all instruments silent” count. For the M55 single-lane arrangement, retain the conservative full-form requirement: do not trigger the owner-supplied signature-riff Pattern 1 at time zero. Song Mode must represent the extended opening and delay the riff entrance until its source-part role and bar alignment are confirmed. The precise choice between a four-bar harmonic bed and an eight-bar bass entrance remains a part-specific arrangement question.

## Candidate comparison

Owner-supplied values:
- 169 BPM, 1/8 grid, straight swing.
- Pattern 1 note collection: F#4, D4, B3, E4, G#4, A4 and B4.
- The supplied pitch collection is consistent with the A-major tonal context and its relative B-minor material.
- Pattern 1 remains unchanged. Its exact source role (main synth riff, arp adaptation or another keyboard layer) still requires note-by-note comparison.

The existing candidate name TAKE ON ME ARP is an M55 role label, not evidence that the source part is a literal arpeggiator. The recording contains several keyboard layers; the M55 patch must choose a documented line to emulate.

## Source-led arrangement landmarks

1. **Drum-only opening** — first four bars, no pitched M55 sequencer line required.
2. **Extended intro / harmonic build** — sustained Bm(add9)/A-oriented harmony; continue the source's intro texture before the riff.
3. **Signature keyboard riff entrance** — begins around bar 13, after the extended opening.
4. **Verse 1 / pre-chorus** — Bm7–E7–A–Dmaj7–C#m7 material, then movement toward F#m–D.
5. **Chorus 1** — A–C#m7/G#–F#m7–D, with the characteristic rising vocal contour; M55 should emulate the instrumental keyboard role, not the vocal line unless explicitly chosen.
6. **Verse 2 / pre-chorus** — repeat the verse progression with the recording's variation.
7. **Chorus 2** — return to the chorus progression.
8. **Instrumental / keyboard feature** — return to the signature keyboard riff and supporting harmony.
9. **Verse 3** — source-specific later verse.
10. **Final chorus / outro** — repeated chorus material and the recorded ending/fade.

The section timing above is approximate. Exact bar counts/repeats must be aligned to the original recording before creating the final song-order document.

## Pattern allocation proposal

- Pattern 1: preserve owner-supplied 16-step keyboard/arp line; verify its exact role against the recording.
- Pattern 2: extended intro harmonic/pulse pattern, only if the M55 patch's intended part is a pitched line rather than a sustained pad.
- Pattern 3: verse/pre-chorus phrase.
- Pattern 4: chorus-supporting keyboard line.
- Pattern 5: signature riff variation for instrumental section.
- Pattern 6: verse 2 variation.
- Pattern 7: final chorus/outro phrase.
- Patterns 8–16: reserve for documented fills, intro/transition variants and performance variations only where the recording supports them.

This is a single-lane pattern allocation. The M55 sequencer cannot reproduce the original vocal, drum, bass and multiple keyboard tracks independently at the same time. The separate DAW architecture may later host multiple parts; it must not be conflated with the historical System 55 or this patch contract.

## Acceptance criteria

- Keep the 12-bar extended opening before the riff; do not start a full-song playback with the signature riff at time zero.
- Verify the source part represented by Pattern 1 before calling it the main riff.
- Use A major/B minor context consistently; do not mix capo-transposed guitar chord labels into the concert-pitch MIDI notes.
- Source every added note/octave/rhythm and label M55 adaptations separately.
- Keep the 169 BPM / 1/8 timing pending direct bar-alignment check.
- No silent pattern is marked complete.
- Use the companion song-arrangement contract proposal for order/repeats; do not add unrecognized properties to schema v1.

No new pattern notes were authored in this pass because the source form is known but the exact M55 part assignment and complete note-level keyboard lines still require comparison.
