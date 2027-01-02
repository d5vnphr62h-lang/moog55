# M55 song source audit — initial pass, 2027-01-02

Status: initial source comparison; no song arrangement declared complete
Branch: feat/m55-song-arrangement-expansion-2027-01-02
Scope: first source checks for MOON TAURUS SUB, WHIP IT LIB and DA FUNK MS20

## Acceptance principle

The owner requires the closest possible reproduction of each named recording within the real M55 Pocket and historical Moog System 55 capability set. A supplied 16-step pattern is an intake baseline, not evidence that the notes, tempo, subdivision or arrangement are source-accurate.

For each track, separate:
- owner-supplied patch data;
- published score/tab facts;
- recording-derived observations;
- M55 mapping decisions;
- unresolved discrepancies.

Do not overwrite supplied Pattern 1 merely because a different tab exists. Preserve its origin, compare it with stronger source evidence, then document and test any correction.

## MOON TAURUS SUB — The Police, Walking on the Moon

### Source evidence

- Musicnotes lists an artist-associated bass-tab arrangement in D minor. Its product information gives a metronome marking of approximately 146 BPM and identifies the scoring as bass tab. URL: https://www.musicnotes.com/sheetmusic/the-police/walking-on-the-moon/MN0083681
- A separate bass transcription states 145 BPM, 4/4, and explicitly marks swung eighth-note feel with triplet notation. It labels the transcription simplified relative to the original recording. Its section map includes intro, verse, bridge A, bridge B and refrain, with a final verse repeated four times while diminishing in volume. URL: https://www.ilovetabs.com/files/the-police-walking-on-the-moon-score-fr-bass.pdf
- A second independent bass tab describes the verse motif with C-based low-register movement and a separate chorus figure. URL: https://www.guitartabs.cc/tabs/p/police/walking_on_the_moon_btab.html

### Comparison with the owner-supplied candidate

Owner-supplied data:
- BPM: 73
- Pattern 1 notes include D2, G2, F2 and C2.
- Candidate conversion currently uses rate 1/8 and swing 50.

Findings:
- 73 BPM is approximately half of the 145–146 BPM published tempo. This can be a deliberate half-time representation, but with rate 1/8 it does not preserve the source's event grid.
- At the same tempo basis, 145 BPM with 1/8 subdivision has approximately the same step interval as 73 BPM with 1/16 subdivision. The source transcription also specifies swung eighths; the current 50% swing setting is straight, not swung.
- The available bass-tab motif does not obviously match the supplied four-note pitch set and event placement. The source transcription is itself simplified, so the recording must be checked before declaring an exact corrected note sequence.

### Decision

Do not claim the supplied Pattern 1 is source-accurate. Retain it unchanged as the owner-supplied baseline while the recording and score are compared. The likely timing candidates are 145–146 BPM at 1/8 with swing, or a mathematically equivalent half-time representation with a different subdivision; verify the exact transport semantics and phrase length before changing the patch. The full arrangement must include the source-supported intro/verse/bridge/refrain/ending form rather than repeating one bass loop.

## WHIP IT LIB — Devo, Whip It

### Source evidence

- A published teaching arrangement lists an approximate tempo of 152 BPM, 4/4 for the main sections and 6/4 for the ending riff. URL: https://static1.squarespace.com/static/5d354739752cf40001dccc1d/t/5e965a23faeb9808758a9584/1586911779580/Whip%2BIt%2B-%2BDevo.pdf
- A separate arrangement outlines the broad form: drum intro, riff, verses, chorus, break, solo, return verse/chorus and a repeated ending riff. It also supplies multiple riff variants. URL: https://www.4boysinc.com/rockbandacademy/songs/song_whipit.pdf

### Comparison with the owner-supplied candidate

Owner-supplied data:
- BPM: 158
- Pattern 1 is a 16-step upper-register riff using F-sharp, B, C-sharp, G-sharp and E.

Findings:
- The available guide's approximate 152 BPM differs from the supplied 158 BPM; the actual recording tempo must decide the final value.
- The 6/4 ending is a real arrangement constraint. A single 16-step loop cannot by itself represent the complete song form.
- The available tab is a guitar/bass-string arrangement, not proof of the original synth or keyboard part. The M55 part must be assigned to the correct musical role before its pitches are corrected.

### Decision

Keep Pattern 1 as supplied intake data. Do not treat 158 BPM or the note sequence as verified. Research the original recording and a reliable score/part transcription, including the 6/4 ending, before writing the full 16-pattern arrangement.

## DA FUNK MS20 — Daft Punk, Da Funk

### Source evidence

- BassTabz publishes a bass transcription that separates the main synth line, a repeated low bass figure entering at approximately 0:43, and a later synth line at approximately 2:26. URL: https://www.basstabz.com/da-funk/
- The source identifies the tab as a musician transcription for educational use, not original artist-authored notation.

### Comparison with the owner-supplied candidate

Owner-supplied data:
- BPM: 111
- Pattern 1 is a 16-step line in the F2–C3 range.
- The patch is explicitly intended as an MS-20-style acid lead/bass approximation.

Findings:
- The available transcription confirms that the song contains distinct synth and bass roles at different sections; one pattern should not be assumed to cover the full track.
- The supplied pattern must be compared separately with the main synth line and the later synth line. The bass figure entering around 0:43 is a different part and should not be conflated with the lead.
- The tab page does not independently establish a complete arrangement or exact tempo; verify against the recording.

### Decision

Keep Pattern 1 as supplied intake data. Develop separate pattern roles for the main synth phrase, low bass section, later synth phrase, breaks and returns only after source comparison. Do not treat the current candidate as a complete Da Funk arrangement.

## Global timing rule

The sequencer transport uses BPM, a selectable step rate and pairwise swing. BPM alone is not enough to validate a pattern's timing. For every song, compare the effective step duration and swing pair against the source recording. In particular:
- straight timing is 50% swing;
- the current transport shifts alternating steps according to the swing percentage;
- changing BPM without changing rate/swing can double or halve the actual phrase duration;
- compound or irregular meters (such as the 6/4 ending identified for Whip It) need explicit arrangement treatment, not an assumed 4/4 loop.

## Next source-audit order

1. Complete the three initial comparisons above, starting with Walking on the Moon because its tempo, key, swing and section map already have independent published support.
2. Audit the remaining owner-supplied tracks in source order, recording tempo, meter, tonal centre, part identity and section map.
3. Reconcile all existing song-linked factory patches (DISCO CIRCUIT, CHARIOTS FIRE, SHINE ON, AUTOBAHN and CARS) with their recording sources before expanding them.
4. Only then populate Patterns 2–16. Do not fill silent slots with arbitrary variations.

## Validation boundary

The 33-candidate Tier P pass confirms record shape and current WebPlayer model validation. It does not confirm the source notes, timing, audio render, firmware compatibility or physical FM-1 acceptance. Any source-led changes must preserve the exact source provenance and be followed by the applicable patch preflight and renderer/hardware gates.
