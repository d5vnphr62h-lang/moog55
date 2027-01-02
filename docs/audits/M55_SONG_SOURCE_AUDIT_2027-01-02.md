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


## Second source pass — five further owner-supplied songs

### FIRESTARTER GRT — The Prodigy, Firestarter

- Beatport's original-mix listing reports 142 BPM and F-sharp minor. URL: https://www.beatport.com/track/firestarter/8734447
- A published guitar/bass tab shows the repeated verse bass figure on F-sharp and a chorus bass change between G-sharp and F-sharp; the guitar/sample riff is a separate musical role. URL: https://www.guitartabs.cc/tabs/p/prodigy/firestarter_tab_ver_5.html

Comparison:
- Owner tempo 140 BPM is close to the 142 BPM listing, but not confirmed against the original audio.
- The owner-supplied Pattern 1 note set (G2, A-sharp2, C3, F-sharp2, A2) is not the same as the simple bass figure in the tab. It may be intended to model the sampled/guitar lead rather than the bass. The part identity must be resolved before correcting notes.
- Keep the 140 BPM and Pattern 1 as supplied intake data; do not call the pattern a transcription.

### BLOCK ROCKIN — The Chemical Brothers, Block Rockin' Beats

- Beatport's original-mix listing reports 109 BPM and C major. URL: https://www.beatport.com/track/block-rockin-beats/1707439
- A bass/synth tab describes a main riff, a version transposed two frets higher, and a slower figure near the end. Its contributor explicitly says the part is probably a synthesizer in the recording. URL: https://www.gotabs.com/chemical-brothers/block-rockin-beats-bass

Comparison:
- Owner tempo 124 BPM differs materially from the 109 BPM listing.
- The tab's main riff is centred on a different pitch set from the supplied E2/G2/A2/B2 pattern. The source tab is not artist-authored, so use it as a lead for checking the recording, not as sole authority.
- The original mix uses sample-derived material; the arrangement must distinguish the repeated main riff, higher transposition and slow ending passage.
- Hold the supplied tempo and notes as intake values pending direct recording verification.

### CLOSER MOD BASS — Nine Inch Nails, Closer

- NIN Wiki lists 90 BPM for the original track. URL: https://www.nin.wiki/Closer
- A bass-tab transcription gives a verse figure with wah, a distinct chorus bass figure, a post-second-chorus change and a later riff. URL: https://muzikum.eu/en/nine-inch-nails/closer-bass-tab
- Another transcription explicitly notes that much of the original recording is synth-based and that its tab is only the main riffs, not the full arrangement. URL: https://www.guitartabs.cc/tabs/n/nine_inch_nails/closer_tab.html

Comparison:
- Owner tempo 90 BPM agrees with the NIN Wiki listing.
- The owner-supplied C2-centred pattern is only one part/phrase. The original has distinct verse, chorus and later-section material, plus multiple synth layers; one 16-step line cannot represent the whole recording.
- Retain the supplied pattern as Pattern 1, but verify its exact role and note content against the recording before extending it.

### GLORY BOX PAD — Portishead, Glory Box

- Beatport lists the original mix at 120 BPM in E-flat minor. URL: https://www.beatport.com/track/glory-box/21131882
- A licensing catalogue gives a half-time tempo of approximately 60.5 BPM and E-flat minor, confirming that 60 BPM can be a half-time representation. URL: https://www.tencymusic.com/music-licensing/portishead/glory-box.html
- An independent bass tab shows a recurring one-string descending sample/bass figure. URL: https://www.guitartabs.cc/tabs/p/portishead/glory_box_btab_ver_4.html
- A bass-cover source describes the sample as Isaac Hayes' Ike's Rap II, detuned by a semitone into E-flat minor. URL: https://www.youtube.com/watch?v=2dwTx1APjoc

Comparison:
- Owner tempo 60 BPM is a valid half-time representation of the 120 BPM listing, but the current 1/8 step rate will not preserve the same event interval as 120 BPM at 1/8. A 60 BPM / 1/16 representation is the timing-equivalent candidate; confirm with the recording and transport swing/gate semantics.
- The supplied D-sharp3/C-sharp3/B2/A-sharp2 sequence shares the E-flat/D-flat/B/B-flat pitch classes but is not yet a full rendering of the recurring source bass figure. Its register is above the tab's bass-register figure and the supplied pattern omits several source-note events.
- The M55 patch is a pad/timbre adaptation, but the sequenced notes must still track the source part if it is presented as a song patch.

### MAD WORLD SIX — Tears for Fears, Mad World

- A published bass tab identifies Curt Smith's bass part and gives a verse pattern built around F-sharp, A, E and B pitch classes, followed by distinct chorus and interlude figures. URL: https://www.basstabz.com/mad-world/
- A licensing catalogue lists the original tempo at 119 BPM and key F-sharp minor. URL: https://www.tencymusic.com/music-licensing/tears-for-fears/mad-world.html
- A recording-analysis page independently measures approximately 118.9 BPM and B minor for one catalogued recording entry. URL: https://cs.uwaterloo.ca/~dtompkin/music/track/TEAR4FRS_GH1/TEAR4FRS_GH1-06.html

Comparison:
- Owner tempo 92 BPM does not match the 118–119 BPM sources and is not the usual half-time value (approximately 59.5 BPM).
- The owner-supplied F3/C4/G-sharp3/D-sharp4/G3/D4/A-sharp3/C4 line does not match the bass-tab pitch set. It may be a keyboard/upper-part idea, but that part identity has not yet been established from the original recording.
- Keep the supplied pattern as intake data; source verification must determine the correct original key, part, register and tempo before any note changes.

## Cross-track discrepancy summary

| Patch | Owner BPM | Source evidence | Initial assessment |
|---|---:|---|---|
| MOON TAURUS SUB | 73 | 145–146 BPM, D minor, 4/4, swung eighths | Half-time candidate; current rate/swing combination is not timing-equivalent. Pattern notes need comparison. |
| FIRESTARTER GRT | 140 | 142 BPM, F-sharp minor | Tempo close; supplied notes do not match the simple bass figure; part identity unresolved. |
| WHIP IT LIB | 158 | Approx. 152 BPM; 4/4 main sections, 6/4 ending | Tempo discrepancy and irregular ending need source check. |
| DA FUNK MS20 | 111 | Source tab separates main synth, later bass and later synth lines | Tempo not independently confirmed; pattern role needs section comparison. |
| BLOCK ROCKIN | 124 | 109 BPM, C major | Material tempo discrepancy and pitch-set discrepancy. |
| CLOSER MOD BASS | 90 | 90 BPM | Tempo agrees; full part/section structure not represented by one pattern. |
| GLORY BOX PAD | 60 | 120 BPM, E-flat minor; 60.5 BPM half-time listing | Half-time candidate; 1/8 rate is not timing-equivalent; supplied note sequence is incomplete relative to bass figure. |
| MAD WORLD SIX | 92 | 118–119 BPM; F-sharp minor listing | Tempo and likely pitch/part-role discrepancy. |

The source references above are mixed in authority: label/distributor catalogues, licensing catalogues, published educational scores and community tabs. Where they disagree, the original recording and a reliable score/official part take precedence. No source-tab transcription is treated as definitive solely because it exists online.
