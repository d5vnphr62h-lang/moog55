# SWEET DREAMS — source-led full arrangement map

Date: 2027-01-02
Candidate: `sweet-dreams-bs` / `SWEET DREAMS BS`
Recording: Eurythmics, “Sweet Dreams (Are Made of This)” (1983)
Status: source-backed arrangement map; not yet a complete note-level transcription

## Source findings

### Recording structure and sound

- Sound On Sound's Classic Tracks article describes the recording as a roughly three-and-a-half-minute pop track that deliberately avoids a conventional chorus: the verse itself carries the hook. It describes the pulsing analogue synth riff and electro beat. URL: https://www.soundonsound.com/techniques/classic-tracks-eurythmics-sweet-dreams
- MusicRadar's synth recreation identifies the right-hand riff at 125 BPM and its pitch-class contour, and describes a separate left-hand riff. It also identifies slow LFO-driven PWM as a key timbral component. URL: https://www.musicradar.com/tuition/tech/get-the-sound-of-eurythmics-sweet-dreams-565782
- Songparts lists a 10-track arrangement, C minor, 126 BPM and a multi-section form. Its displayed duration is 4:50, which conflicts with the original recording's approximately 3:36 duration; use its track/section inventory as a reference only, not its duration or bar count. URL: https://songparts.com/es/songs/eurythmics/sweet-dreams
- Music Dept Rockschool score marks 126 BPM, 4/4 and the Cm–Ab–Gm repeating riff; it gives distinct intro, interlude, verse, bridge, solo and ending sections, plus bass and interlude figures. URL: https://themusicdept.com/wp-content/uploads/2015/12/Jam-The-Eurythmics-Sweet-Dreams.pdf
- ABC News reports that the record lacks a conventional chorus and instead has a recurring hook section; it also discusses the gradual layering of vocals through the ending. URL: https://www.abc.net.au/news/2023-01-21/40-years-eurythmics-sweet-dreams/101867890
- Produce Like A Pro describes the song as a repeating hook with two smaller interludes, rather than a conventional verse/chorus song. URL: https://producelikeapro.com/blog/?p=52626

## Tempo and tonal centre decision

- Owner-supplied tempo: 125 BPM.
- MusicRadar: 125 BPM.
- Music Dept and Songparts: approximately 126 BPM.
- Keep 125 BPM in the candidate for now because the owner value and the synth-specific recreation agree. Record 126 BPM as a score/arrangement reference variant; compare against the original master before changing the candidate.
- C minor is the strongest common tonal centre in the owner record, MusicRadar, Music Dept and Songparts. Do not mix in alternate transpositions from guitar/ukulele arrangements without checking their capo/transposition context.

## Source-supported arrangement outline

The Music Dept score's labels are useful for a working arrangement map, while Sound On Sound/ABC's account reminds us that the original does not have a conventional chorus. The section labels below are therefore arrangement landmarks, not a claim that the original is a textbook verse/chorus form.

1. **Intro / signature hook** — the recurring Cm–Ab–Gm ostinato, repeated four times in the score.
2. **Interlude A** — a separate chord movement through Ab, Gm, Cm, Fm, Ab and Gsus4; distinct from the main ostinato.
3. **Main vocal-hook section** — returns to the Cm–Ab–Gm material.
4. **Verse material** — the same core harmonic loop with vocal/arrangement variation; the source deliberately makes the verse carry the hook.
5. **Interlude A reprise** — return of the six-chord transition.
6. **Hook reprise / interlude** — hook material followed by the interlude.
7. **Bridge / “head up” section** — Cm to F movement, repeated, with a stop at the end of the phrase.
8. **Synth solo** — score indicates the solo follows the hook progression; the original recording's string/synth motif is a distinct layer.
9. **Verse reprise** — return of the verse material.
10. **Interlude B** — Fm, G5, Cm, Fm, Ab and Gsus4 material.
11. **Final hook sequence** — hook, an a cappella vocal pass, then hook repetitions with solo.
12. **Outro / fade** — recurring hook material to the recorded ending/fade.

The Music Dept chart's repeat marks are a useful phrase plan but should not be converted to exact song-order repeat counts until bar alignment has been checked against the original recording.

## M55 pattern strategy — proposal for data authoring

The patch's existing Pattern 1 is the owner-supplied right-hand synth riff. It has already been corrected at two pitch positions against the MusicRadar source. Keep its exact gate/accent contour and its documented octave mapping assumption.

Candidate pattern roles and current note-level status:
- Pattern 1: owner-supplied line, preserved unchanged; its exact source-part identity remains unverified.
- Pattern 2: right-hand signature riff, now entered from MusicRadar's published pitch-class contour at 125 BPM on a 1/8 grid. M55 octave mapping uses C4=60, Eb4=63, Ab3=56 and G3=55 as an explicit implementation assumption; the source gives pitch classes, not register. All notes use uniform gate/accent values because the source does not specify per-step articulation. This is a source-derived short riff adaptation, not a complete transcription.
- Pattern 3 (planned): left-hand riff / second rhythmic phrase; exact note/rhythm extraction still required.

### Pattern 2 — exact M55 step mapping

MusicRadar publishes the pitch-class contour; the register below is an explicit M55 adaptation assumption, not a source-specified octave.

| Step | MIDI | Pitch | Step | MIDI | Pitch |
|---:|---:|---|---:|---:|---|
| 1 | 60 | C4 | 9 | 56 | Ab3 |
| 2 | 60 | C4 | 10 | 56 | Ab3 |
| 3 | 60 | C4 | 11 | 56 | Ab3 |
| 4 | 60 | C4 | 12 | 60 | C4 |
| 5 | 63 | Eb4 | 13 | 55 | G3 |
| 6 | 63 | Eb4 | 14 | 55 | G3 |
| 7 | 60 | C4 | 15 | 55 | G3 |
| 8 | 60 | C4 | 16 | 60 | C4 |

All 16 gates are active and accent is uniformly 0.85 because the source description does not specify per-step articulation. This is a pitch-contour adaptation, not a complete transcription of the layered original hook. Pattern 1 remains byte-for-byte unchanged.
- Patterns 4–10 (planned): bass figure sections A/B, interlude A/B motifs, bridge/stop phrase, synth solo phrases and ending/fade variation. Do not populate until exact note-level source evidence and the M55 part assignment are verified.

The remaining slots should be used for source-supported variations, not arbitrary fills. The current patch sequencer is monophonic; separate bass/lead lines cannot all sound simultaneously in the same pattern. The 960 can provide synchronized CV modulation to additional oscillators, but its CV rows are eight-stage lanes and share the row-1 gate. It is not a full multitrack arrangement engine. The original stereo panning also cannot be recreated by the current mono C renderer.

## Known M55 capability gaps

- Dynamic PWM: the current candidate branch's native C destination enum does not expose a VCO PWM destination. Fixed PUL/square is available; dynamic PWM is not claimed.
- Stereo: current C renderer output is mono; the original hard-panned separation is not reproduced.
- Multiple parts: one note/gate sequencer lane at a time; 960 CV rows can modulate additional oscillator pitch, but do not provide independent MIDI note/gate tracks.
- Chorus: do not introduce a chorus effect unless actual DSP support is implemented and tested.
- Song order: schema v1 has no song-order/repeat object. Use the proposed companion song document; do not insert unrecognized fields into schema v1.

## Acceptance gates before marking complete

- Verify each added line's role (right-hand synth, left-hand part, bass, interlude, solo) against a reliable score or recording.
- Record exact note, octave, gate, accent, rate, phrase length and section provenance.
- Preserve owner-supplied Pattern 1 unless a documented source comparison justifies a correction.
- Keep 125 BPM pending a direct master comparison against the 126 BPM score.
- Distinguish the original stereo arrangement from the M55 mono adaptation.
- Test every 960 CV route as a baseline/candidate/removal comparison before using it.
- Run candidate validator, exact step regression tests and renderer/transport tests.
- Do not claim a full transcription or audio fidelity without a listening comparison.

Pattern 2 is the only additional note-level pattern entered in this pass. The remaining parts still lack sufficient verified note, rhythm and part-identity evidence for safe population of the monophonic M55 lane.
