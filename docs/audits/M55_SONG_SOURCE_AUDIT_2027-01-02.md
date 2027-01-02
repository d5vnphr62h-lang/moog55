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
- The first candidate conversion used rate 1/8 and swing 50; the current source-corrected candidate uses rate 1/16 and swing 67.

Findings:
- 73 BPM is approximately half of the 145–146 BPM published tempo. This can be a deliberate half-time representation, but with rate 1/8 it does not preserve the source's event grid.
- At the same tempo basis, 145 BPM with 1/8 subdivision has approximately the same step interval as 73 BPM with 1/16 subdivision. The source transcription also specifies swung eighths; the current 50% swing setting is straight, not swung.
- The available bass-tab motif does not obviously match the supplied four-note pitch set and event placement. The source transcription is itself simplified, so the recording must be checked before declaring an exact corrected note sequence.

### Decision

Do not claim the supplied Pattern 1 is source-accurate. Retain its note/gate/accent tuples as the owner-supplied baseline while the recording and score are compared. The candidate now uses 73 BPM at 1/16 with 67% swing, which is the timing-equivalent half-time representation of approximately 145–146 BPM swung eighths. The pitch/event sequence still needs comparison with the recording and score. The full arrangement must include the source-supported intro/verse/bridge/refrain/ending form rather than repeating one bass loop.

## WHIP IT LIB — Devo, Whip It

### Source evidence

- A score labelled “As recorded by Devo” specifies 158 BPM, 4/4, one-sharp key signature, the opening E5–D5–A5 guitar figure and the later 6/4 interlude. URL: https://guitaralliance.net/songs/one_hit/whip_it/devo-whip_it.pdf
- Tency Music independently lists a variable tempo around 158 BPM and key E. URL: https://www.tencymusic.com/music-licensing/devo/whip-it.html
- SongBPM also reports 158 BPM. URL: https://songbpm.com/%40devo/whip-it
- A separate quick-guide arrangement reports approximately 152 BPM and a 6/4 ending; this conflicts with the 158 BPM score and other tempo sources, so it is not used as the timing authority. URL: https://static1.squarespace.com/static/5d354739752cf40001dccc1d/t/5e965a23faeb9808758a9584/1586911779580/Whip%2BIt%2B-%2BDevo.pdf
- Another arrangement outlines the broad form: drum intro, riff, verses, chorus, break, solo, return verse/chorus and a repeated ending riff. URL: https://www.4boysinc.com/rockbandacademy/songs/song_whipit.pdf

### Comparison with the owner-supplied candidate

Owner-supplied data:
- BPM: 158
- Pattern 1 is a 16-step upper-register riff using F-sharp, B, C-sharp, G-sharp and E.

Findings:
- The supplied 158 BPM is supported by the score, Tency Music and SongBPM; the 152 BPM quick guide is the outlier.
- The supplied pitch collection (F-sharp, B, C-sharp, G-sharp and E) is consistent with the E-major source context, but the exact step order and articulation still need comparison with the recorded riff.
- The 6/4 interlude is a real arrangement constraint. A single 16-step 4/4 loop cannot represent the complete song form; the sequencer arrangement must model the irregular interlude explicitly.
- The source score is guitar-focused, so the M55 should emulate the musical riff/role rather than claim that the original part was played on a Moog.

### Decision

Keep Pattern 1's supplied note/gate/accent data. The 158 BPM tempo is confirmed. Continue with exact riff/event comparison and create a distinct 6/4 interlude arrangement; do not force the interlude into a 4/4 loop.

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
- Owner supplied 140 BPM; the current candidate is corrected to 142 BPM from the original-mix listing. Confirm against the original audio during the final timing pass.
- The owner-supplied Pattern 1 note set (G2, A-sharp2, C3, F-sharp2, A2) is not the same as the simple bass figure in the tab. It may be intended to model the sampled/guitar lead rather than the bass. The part identity must be resolved before correcting notes.
- Keep the 140 BPM and Pattern 1 as supplied intake data; do not call the pattern a transcription.

### BLOCK ROCKIN — The Chemical Brothers, Block Rockin' Beats

- Beatport's original-mix listing reports 109 BPM and C major. URL: https://www.beatport.com/track/block-rockin-beats/1707439
- A bass/synth tab describes a main riff, a version transposed two frets higher, and a slower figure near the end. Its contributor explicitly says the part is probably a synthesizer in the recording. URL: https://www.gotabs.com/chemical-brothers/block-rockin-beats-bass

Comparison:
- Owner supplied 124 BPM; the current candidate is corrected to 109 BPM, supported by multiple original-recording analyses.
- The tab's main riff is centred on a different pitch set from the supplied E2/G2/A2/B2 pattern. The source tab is not artist-authored, so use it as a lead for checking the recording, not as sole authority.
- The original mix uses sample-derived material; the arrangement must distinguish the repeated main riff, higher transposition and slow ending passage.
- The candidate tempo is corrected to 109 BPM based on the original-mix listing and independent audio analyses; the owner-supplied 124 BPM remains in provenance. Pattern 1's notes remain unchanged pending source comparison.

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
- Owner tempo 60 BPM is a valid half-time representation of the 120 BPM listing. The current candidate uses 60 BPM / 1/16, which is the timing-equivalent grid to 120 BPM / 1/8; confirm phrase alignment and gate lengths against the recording.
- The supplied D-sharp3/C-sharp3/B2/A-sharp2 sequence shares the E-flat/D-flat/B/B-flat pitch classes but is not yet a full rendering of the recurring source bass figure. Its register is above the tab's bass-register figure and the supplied pattern omits several source-note events.
- The M55 patch is a pad/timbre adaptation, but the sequenced notes must still track the source part if it is presented as a song patch.

### MAD WORLD SIX — Tears for Fears, Mad World

- A published bass tab identifies Curt Smith's bass part and gives a verse pattern built around F-sharp, A, E and B pitch classes, followed by distinct chorus and interlude figures. URL: https://www.basstabz.com/mad-world/
- A licensing catalogue lists the original tempo at 119 BPM and key F-sharp minor. URL: https://www.tencymusic.com/music-licensing/tears-for-fears/mad-world.html
- A recording-analysis page independently measures approximately 118.9 BPM and B minor for one catalogued recording entry. URL: https://cs.uwaterloo.ca/~dtompkin/music/track/TEAR4FRS_GH1/TEAR4FRS_GH1-06.html

Comparison:
- Owner supplied 92 BPM; the current candidate is corrected to 119 BPM from the original recording references. 92 BPM is neither the source tempo nor its usual half-time representation.
- The owner-supplied F3/C4/G-sharp3/D-sharp4/G3/D4/A-sharp3/C4 line does not match the bass-tab pitch set. It may be a keyboard/upper-part idea, but that part identity has not yet been established from the original recording.
- The candidate tempo is corrected to 119 BPM based on the original recording references; the owner-supplied 92 BPM remains in provenance. Pattern 1's notes remain unchanged pending identification of the original keyboard/synth part and resolution of the tonal-centre discrepancy.

## Cross-track discrepancy summary

| Patch | Owner BPM | Source evidence | Initial assessment |
|---|---:|---|---|
| MOON TAURUS SUB | 73 | 145–146 BPM, D minor, 4/4, swung eighths | Candidate corrected to 73 BPM / 1/16 / 67% swing; timing-equivalent half-time grid. Pattern notes need comparison. |
| FIRESTARTER GRT | 140 supplied / 142 candidate | 142 BPM, F-sharp minor | Tempo corrected; supplied notes do not match the simple bass figure; part identity unresolved. |
| WHIP IT LIB | 158 | 158 BPM; 4/4 main, 6/4 interlude | Tempo confirmed; supplied pitch collection aligns with E-major source context; exact phrase and 6/4 arrangement still required. |
| DA FUNK MS20 | 111 | Source tab separates main synth, later bass and later synth lines | Tempo not independently confirmed; pattern role needs section comparison. |
| BLOCK ROCKIN | 124 supplied / 109 candidate | 109 BPM; key listings conflict (C major/C minor) | Tempo corrected; supplied pitch set differs from available riff tab. |
| CLOSER MOD BASS | 90 | 90 BPM | Tempo agrees; full part/section structure not represented by one pattern. |
| GLORY BOX PAD | 60 | 120 BPM, E-flat minor; 60.5 BPM half-time listing | Candidate corrected to 60 BPM / 1/16, timing-equivalent half-time grid; note sequence remains incomplete. |
| MAD WORLD SIX | 92 supplied / 119 candidate | 118–119 BPM; F-sharp minor source evidence | Tempo corrected; supplied note set and part identity remain unresolved. |

The source references above are mixed in authority: label/distributor catalogues, licensing catalogues, published educational scores and community tabs. Where they disagree, the original recording and a reliable score/official part take precedence. No source-tab transcription is treated as definitive solely because it exists online.


## Third source pass — remaining owner-supplied song patches

### DAFT MOTHER 32 — Daft Punk reference disambiguation

- Instant Crush is listed at 110 BPM in A-sharp/B-flat minor. Sources: https://tunebat.com/Info/Instant-Crush-feat-Julian-Casablancas-Daft-Punk-Julian-Casablancas/2cGxRwrMyEAp8dEbuZaVv6 and https://songbpm.com/%40daft-punk/instant-crush
- Doin' It Right is a different recording at 178 BPM (89 half-time) in F-sharp major. Source: https://songbpm.com/%40daft-punk/doin-it-right

Comparison and decision:
- The supplied candidate is 110 BPM and its note set is centred on A-sharp/B-flat minor. It therefore maps to Instant Crush, not Doin' It Right.
- Keep the candidate as a SONGS entry for Instant Crush. Preserve the original two-reference statement in provenance, but do not combine the two recordings into one arrangement. Doin' It Right would need its own separately sourced patch and pattern.

### DONT GO RIFF — Yazoo, Don't Go

- Tency Music lists 126.2 BPM and B-flat minor. URL: https://www.tencymusic.com/music-licensing/yazoo/don-t-go.html
- University of Waterloo audio analysis measures approximately 125.7 BPM and A-sharp minor. URL: https://cs.uwaterloo.ca/~dtompkin/music/track/ESSENTLS_010/ESSENTLS_010-06.html
- Hooktheory identifies B-flat minor and a melody range F3–Bb5. URL: https://www.hooktheory.com/theorytab/view/yazoo/dont-go
- Syntorial identifies the opening brassy/squelchy lead as an ARP 2600 part, with stacked saw layers in the chorus. URL: https://www.syntorial.com/preset-recipe/yazoo-dont-go-lead/

Comparison and decision:
- Owner supplied 132 BPM; the candidate is corrected to 126 BPM.
- The supplied note set G/Bb/C/F/D is three semitones below the B-flat-minor pitch collection. This is a likely transposition issue, but the exact synth riff must be compared before altering notes.
- The original lead is associated with an ARP 2600; M55 should emulate the musical part using supported oscillators, filter envelope and modulation, not claim to reproduce the original hardware.

### BABA ORILEY SEQ — The Who, Baba O'Riley

- Beatport and Tunebat list approximately 117 BPM and F major. URLs: https://www.beatport.com/track/baba-oriley/21454374 and https://tunebat.com/Info/Baba-O-Riley-The-Who/2KmEgiY8fQs0G6WNxtzQKr
- Mixonline's production history explains that the famous opening repeating figure was played on a Lowrey organ, not a conventional synthesizer. URL: https://www.mixonline.com/recording/classic-tracks/the-whos-baba-oriley-classic-tracks

Comparison and decision:
- Owner-supplied 117 BPM and F-major note collection are consistent with the source.
- Preserve Pattern 1 while checking the exact ostinato rhythm and its length. The complete song arrangement must represent the organ opening, transition into the band, verses, chorus and instrumental passages. The M55 is emulating the organ's musical role.

### TAKE ON ME ARP — a-ha, Take On Me

- MuseScore's song analysis identifies A major, 169 BPM and 4/4; it notes that the signature riff begins after the opening twelve bars. URL: https://musescore.com/news/features/a-has-take-on-me-chords-and-the-riff-furuholmen-wrote-at-15/
- Musicnotes' official arrangement confirms A major but uses an arrangement-specific 162 BPM marking. URL: https://origin03-www.musicnotes.com/sheetmusic/a-ha/take-on-me/MN0196701

Comparison and decision:
- Owner-supplied 169 BPM and the F-sharp/D/B/E/G-sharp/A/B pitch collection are consistent with the A-major song context.
- Preserve Pattern 1 pending exact phrase comparison. The full arrangement must include the extended opening and harmonic build before the riff; starting immediately with the 16-step riff would omit a substantial part of the recording.

### SWEET DREAMS BS — Eurythmics, Sweet Dreams (Are Made of This)

- MusicRadar's synth recreation describes the right-hand riff at 125 BPM and identifies the pitch material C, E-flat, A-flat and G, with pulse-width modulation as a key part of the sound. URL: https://www.musicradar.com/tuition/tech/get-the-sound-of-eurythmics-sweet-dreams-565782
- Hooktheory identifies C minor, 4/4 and the recurring Cm–Ab–Gm harmony. URL: https://www.hooktheory.com/theorytab/view/eurythmics/sweet-dreams---are-made-of-this
- SongBPM lists 125 BPM and C minor. URL: https://songbpm.com/%40eurythmics/sweet-dreams-are-made-of-this-original-mix

Comparison and decision:
- Owner-supplied 125 BPM and the C/E-flat/A-flat/G pitch collection align with the source evidence.
- Pattern 1 now follows the published right-hand riff pitch-class sequence, with the two corrected notes and documented octave assumption. The separate left-hand riff remains unimplemented. The current branch can provide fixed PUL/square timbre only; dynamic PWM is not supported by its current destination enum. A multi-oscillator 960/CV approach is only a hypothesis pending renderer-effect tests and cannot recreate the original stereo panning.
- Full arrangement still needs the intro, verse, pre-chorus, bridge, instrumental and outro pattern roles.

### MIDNIGHT HOOK — M83, Midnight City

- Beatport lists 105 BPM and B minor. URL: https://www.beatport.com/track/midnight-city/8780549
- Hooktheory documents the G–Bm–A–Em harmonic loop and B-minor context. URL: https://www.hooktheory.com/theorytab/view/m83/midnight-city
- Music Theory Online analyses the layered synthesizer loop and separate lead-synth parts. URL: https://www.mtosmt.org/issues/mto.19.25.4/mto.19.25.4.duinker.html
- M83's signature four-note hook is a heavily processed vocal recording; the climactic saxophone solo is a separate part. URL: https://www.musicradar.com/artists/it-was-the-easiest-song-i-ever-wrote-and-its-the-most-popular-and-that-really-scares-me-inside-the-towering-m83-monolith-that-left-its-creator-with-mixed-feelings

Comparison and decision:
- Owner-supplied 105 BPM is confirmed.
- The patch must distinguish the processed-vocal hook, layered synth parts and saxophone outro. Do not label the sax part as the main synth hook.
- The supplied B4/D-sharp5/F-sharp5/E5/C-sharp5 pattern includes D-sharp, which does not fit the B-minor source context. Exact part identity and pitch content require correction before the pattern can be called accurate.

### BLADE SWELL — Vangelis, Blade Runner Blues

- Chordify reports 68 BPM and F-sharp minor, with harmony centred on B minor, F-sharp minor, D and D minor. URL: https://chordify.net/chords/vangelis-songs/blade-runner-blues-chords
- Ali Jamieson describes the cue as a CS-80 improvisation over F-sharp minor and D, with a string-synth layer and expressive F-sharp-minor blues-scale lead. URL: https://alijamieson.co.uk/2021/12/14/replicating-blade-runner-soundtrack/
- Beatport lists 146 BPM and G-flat minor, which conflicts with the 68 BPM analysis and the slow ambient character. URL: https://www.beatport.com/track/blade-runner-blues/27041668

Comparison and decision:
- Owner-supplied 68 BPM and F-sharp-minor context are supported by the 68 BPM chord analysis. Retain 68 pending direct audio verification; do not adopt Beatport's 146 BPM without checking whether it is a metadata/double-time error.
- The supplied C3/G3 notes do not obviously reflect the source's F-sharp-minor/D improvisational material. Rebuild the relevant melodic/harmonic role from source evidence before expanding the pattern.

## Updated song-source status

- Strong initial timing matches: WHIP IT LIB (158), BABA ORILEY SEQ (117), TAKE ON ME ARP (169), SWEET DREAMS BS (125), MIDNIGHT HOOK (105), BLADE SWELL (68).
- Source-based timing corrections applied: MOON TAURUS SUB (73 half-time with 1/16 and 67% swing), FIRESTARTER GRT (142), BLOCK ROCKIN (109), GLORY BOX PAD (60 half-time with 1/16), MAD WORLD SIX (119), DONT GO RIFF (126).
- DAFT MOTHER 32 is narrowed to Instant Crush (110 BPM, B-flat minor); Doin' It Right is a separate track and must not be conflated.
- Pattern note accuracy remains open wherever this audit identifies a pitch, part-role or phrase mismatch. No silent Pattern 2–16 slots are treated as finished song arrangements.


### WHIP IT LIB — Devo, Whip It — full-form source audit

Songparts' recommended arrangement is 2:37, 158 BPM, eight tracks and identifies separate guitar, bass 1/2, synth, vocals and drum roles. Approximate section landmarks are: Intro 0:00, Verse I 0:18, Chorus I 0:43, Verse II 1:01, Bridge 1:10, Interlude 1:22, Verse III 1:40, Chorus II 2:05, Outro 2:32. URL: https://songparts.com/songs/devo/whip-it

AllMusic describes the main riff as shared by synth, guitar and bass; the chorus synth alternates between two semitone-adjacent pitches; the interlude shifts the main riff into 6/4. URL: https://www.allmusic.com/song/whip-it-mt0008523888

Sound On Sound independently confirms the 6/4 instrumental break. URL: https://www.soundonsound.com/techniques/classic-tracks-devo-whip-it

The owner-supplied Pattern 1 pitch set (F#3, B3, C#4, G#3, E4) is not yet matched to a source part. It remains unchanged and is not described as the verified main riff. Songparts marks E minor as estimated; other score sources are E-centred but do not settle the same mode unambiguously. The section timestamps are approximate landmarks, not bar-accurate counts.

A section-by-section M55 adaptation map is documented in docs/patches/WHIP_IT_FULL_ARRANGEMENT_MAP_2027-01-02.md. A separate modern song-arrangement contract proposal is in docs/proposals/M55_MODERN_SONG_ARRANGEMENT_CONTRACT_2027-01-02.md.


### SWEET DREAMS BS — full-form source audit

New source checks provide a better section-level map:
- Sound On Sound describes the original as a roughly 3½-minute track whose recurring verse carries the hook rather than using a conventional chorus; it also discusses the pulsing analogue synth riff and electro beat. https://www.soundonsound.com/techniques/classic-tracks-eurythmics-sweet-dreams
- Music Dept Rockschool gives 126 BPM, 4/4, the Cm–Ab–Gm hook, separate interludes, bridge, synth solo and ending, plus bass/interlude figures. https://themusicdept.com/wp-content/uploads/2015/12/Jam-The-Eurythmics-Sweet-Dreams.pdf
- Songparts lists 10 separate parts and a sequence of intro, interludes, verses, instrumental, bridge, solo, breakdown and outro. Its displayed 4:50 duration conflicts with the original approximately 3:36 recording; do not use its duration/repeat counts as authoritative. https://songparts.com/es/songs/eurythmics/sweet-dreams
- ABC News confirms the lack of a conventional chorus and the gradual layering of vocals toward the ending. https://www.abc.net.au/news/2023-01-21/40-years-eurythmics-sweet-dreams/101867890

Tempo decision: retain owner/MusicRadar 125 BPM. Music Dept and Songparts report approximately 126 BPM; this small difference remains pending direct comparison with the original master. The current 125 BPM, C-minor candidate is consistent with the owner and MusicRadar source.

The full arrangement map is in docs/patches/SWEET_DREAMS_FULL_ARRANGEMENT_MAP_2027-01-02.md. It identifies hook, interlude A/B, bridge with stop, synth solo and outro roles. Pattern 1 remains the source-aligned right-hand riff. No other patterns were filled because the source map does not yet provide enough exact note/octave/rhythm detail for every part in the current monophonic sequencer without inventing notes.


### TAKE ON ME ARP — extended intro and full-form source audit

MuseScore documents the original in A major, 169 BPM and 4/4. The score's first four bars are drums only, followed by sustained Bm(add9)/A-oriented harmony; the signature riff does not enter until bar 13 (approximately 17 seconds). The same source gives verse/pre-chorus, chorus and bridge harmony. https://musescore.com/news/features/a-has-take-on-me-chords-and-the-riff-furuholmen-wrote-at-15/

Hooktheory independently documents the intro, verse/pre-chorus, chorus and bridge in A major, 4/4 and 169 BPM. https://api.hooktheory.com/theorytab/view/a-ha/take-on-me

A dedicated bass transcription independently identifies an eight-bar drum-only opening before the bass enters at bar 9. https://chrisphillipsbass.co.uk/wp-content/uploads/transcriptions/Take%20On%20Me.pdf

The owner's 169 BPM and A-major pitch collection are supported. Pattern 1 remains unchanged because its exact source keyboard part/role is not yet verified. The full arrangement map is in docs/patches/TAKE_ON_ME_FULL_ARRANGEMENT_MAP_2027-01-02.md. The key acceptance requirement is to preserve the extended intro and not start a full-song playback with the signature riff immediately.
