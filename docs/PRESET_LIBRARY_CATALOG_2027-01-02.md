# M55 Pocket preset library catalogue — 2027-01-02

Status: working catalogue / classification baseline
Branch: feat/m55-song-arrangement-expansion-2027-01-02
Base commit: 3c1230256ac94145d13d67f8953818bb6b36d0d3
Scope: shared factory records, shared song candidates, and owner-supplied new song-patch intake

## Library organisation

The user approved this three-part order:

1. INSTRUMENTS — instrument/timbre presets and general playable M55 voices.
2. INSPIRED BY — style, artist, synthesizer or sound-design references that are not yet a source-faithful reconstruction of a specific recording.
3. SONGS — patches explicitly tied to a named recording and intended for the closest possible reconstruction within the actual M55 Pocket / historical System 55 capability set.

The category is a library classification, not the patch's provenance status. A record can have origin=INSPIRED while appearing in SONGS as a song-linked candidate, but it must not be described as a verified transcription until the source evidence supports that claim.

## Numbering and identity rules

- The catalogue number is a library-order number only. It is not part of the patch name, stable ID, filename, factory index, candidate index or device bank slot.
- Patch names remain unchanged and contain no numeric prefix.
- Stable IDs remain the identity key.
- Existing factory indices are not changed by this catalogue.
- Candidate indices are metadata only and are not persistent FM-1 bank-slot assignments.
- INIT remains RAM-only and is not included as a library preset.
- New candidate filenames should use stable descriptive slugs without numeric prefixes.
- This catalogue does not promote candidates into the factory directory or allocate device storage.

## INSTRUMENTS

| Library no. | Patch name | Stable ID / existing index | Source status | Notes |
|---:|---|---|---|---|
| 001 | LUCKY MAN | lucky-man / factory 1 | HISTORICAL | Historical magazine patch description; instrument/lead patch, not a verified ELP song transcription. |
| 002 | TOMITA CHOIR | tomita-choir / factory 2 | HISTORICAL | Historical choir/pad patch description; source does not establish a Tomita recording transcription. |
| 003 | FRANKEN SWOOSH | frankenstein / factory 3 | HISTORICAL | Historical triggered sweep/effect patch; treat as an instrument/effect voice. |
| 004 | M55 PIANO | factory-22 / factory 22 | INSPIRED | Synthesized piano approximation; not sampled piano. |
| 005 | SYNTH LEAD | factory-23 / factory 23 | INSPIRED | General lead voice. |
| 006 | VIOLIN | factory-24 / factory 24 | INSPIRED | Synthesized string approximation. |
| 007 | CELLO | factory-25 / factory 25 | INSPIRED | Synthesized low-string approximation. |
| 008 | E GUITAR | factory-26 / factory 26 | INSPIRED | Synthesized electric-guitar approximation. |
| 009 | TRUMPET | factory-27 / factory 27 | INSPIRED | Synthesized brass approximation. |
| 010 | SAXOPHONE | factory-28 / factory 28 | INSPIRED | Synthesized reed/brass approximation. |
| 011 | FLUTE | factory-29 / factory 29 | INSPIRED | Synthesized flute approximation. |
| 012 | CLARINET | factory-30 / factory 30 | INSPIRED | Synthesized clarinet approximation. |
| 013 | ORGAN | factory-31 / factory 31 | INSPIRED | Organ-style sustained voice. |

## INSPIRED BY

| Library no. | Patch name | Stable ID / existing index | Reference / character | Notes |
|---:|---|---|---|---|
| 014 | POP CORN | pop-corn / factory 4 | Gershon Kingsley — Pop Corn | Current sequence is explicitly an original pattern, not the recorded melody. Keep here until a source-faithful song arrangement is developed. |
| 015 | ALIEN DRONE | jarre-alien-drone / factory 5 | Jean-Michel Jarre modular sound character | General sound design; no original patch settings established. |
| 016 | MONO GLIDE | jarre-mono-glide / factory 6 | Jarre-style mono lead | Style/technique reference, not a specific song reconstruction. |
| 017 | MODULAR FX | jarre-modular-fx / factory 7 | Modular effects | General sound-effect patch. |
| 018 | ENGINE IN G | jarre-engine-g / factory 8 | Jarre-style sequence | Existing sequence is documented as original; it is not the Da Funk recording transcription. |
| 019 | LEAD SEQ | jarre-lead-seq / factory 9 | Jarre-style lead sequence | General sequence patch; no exact song source established. |
| 020 | EPIC BRASS | jarre-epic-brass / factory 10 | Jarre-style brass | General brass voice, not a specific recording transcription. |
| 021 | KARN EVIL 9 SEQ | karn-evil-9 / factory 11 | Emerson, Lake & Palmer — Karn Evil 9 | 960-inspired sequence is documented as original. Keep in Inspired by until source-specific musical content is verified. |
| 022 | TD SCHULZE SEQ | tangerine-schulze / factory 12 | Tangerine Dream / Klaus Schulze | Style reconstruction, not a specific track transcription. |
| 023 | PULSE VAR | m55-disco-pulse-var / factory 14 | Donna Summer — I Feel Love pulse character | General pulse reference only; not the source recording's exact part. |
| 024 | SOLAR BRASS VAR | m55-solar-brass-var / factory 15 | Chariots of Fire brass-pad character | General brass/pad reference; current record has no active sequencer steps. |
| 025 | REACTOR PULSE | factory-16 / factory 16 | Blondie — Atomic sound character | Sound reference only, not a song arrangement. |
| 026 | REACTOR BASS | factory-17 / factory 17 | Blondie — Atomic sound character | Sound reference only, not a song arrangement. |
| 027 | CHROME PLUCK | factory-18 / factory 18 | Blondie — Atomic sound character | Sound reference only, not a song arrangement. |
| 028 | AFTERGLOW PAD | factory-19 / factory 19 | Blondie — Atomic sound character | Sound reference only, not a song arrangement. |
| 029 | LONG ARC BASS | factory-20 / factory 20 | Deep Purple — Child in Time bass character | Sound reference only, not a song arrangement. |
| 030 | RAINGLASS GTR | factory-21 / factory 21 | Jimi Hendrix — The Wind Cries Mary guitar-tone character | Guitar-tone reference only; no song transcription claim. |

## SONGS — existing factory records

| Library no. | Patch name | Stable ID / factory index | Recording reference | Current evidence status |
|---:|---|---|---|---|
| 031 | DISCO CIRCUIT | factory-32 / 32 | Donna Summer — I Feel Love | Song-linked factory patch; source fidelity and complete arrangement still require audit. |
| 032 | CHARIOTS FIRE | factory-33 / 33 | Vangelis — Chariots of Fire | Song-linked factory patch; source fidelity and complete arrangement still require audit. |
| 033 | SHINE ON | factory-34 / 34 | Pink Floyd — Shine On You Crazy Diamond | Song-linked factory patch; source fidelity and complete arrangement still require audit. |
| 034 | AUTOBAHN | factory-35 / 35 | Kraftwerk — Autobahn | Song-linked factory patch; source fidelity and complete arrangement still require audit. |
| 035 | CARS | factory-36 / 36 | Gary Numan — Cars | Song-linked factory patch; source fidelity and complete arrangement still require audit. |

## SONGS — existing shared candidates

These records remain candidates. Their candidate indices are not device bank assignments. The existing supplied 16-step material must be preserved as source Pattern 1 unless a documented source correction is approved.

| Library no. | Patch name | Stable ID | Recording reference | Current evidence status |
|---:|---|---|---|---|
| 036 | RASPUTIN BASS | boney-m-rasputin-bass | Boney M. — Rasputin | Multi-pattern arrangement candidate; simplified bass-tab reference plus original M55 arrangement variations. Not a complete note-for-note transcription. |
| 037 | BILLIE J BASS | billie-jean-bass | Michael Jackson — Billie Jean | User-supplied Pattern 1; remaining patterns are silent placeholders. |
| 038 | ASHES RIFF | david-bowie-ashes-riff | David Bowie — Ashes to Ashes | User-supplied Pattern 1; not independently verified against recording. |
| 039 | HEROES DRONE | david-bowie-heroes-drone | David Bowie — Heroes | User-supplied Pattern 1; not independently verified against recording. |
| 040 | ANOTHER ONE BASS | queen-another-one-bass | Queen — Another One Bites the Dust | User-supplied Pattern 1; not independently verified against recording. |
| 041 | BOHEMIAN RIFF | queen-bohemian-riff | Queen — Bohemian Rhapsody, rock section | User-supplied Pattern 1; not independently verified against recording. |
| 042 | BOHEMIAN OPERA | queen-bohemian-opera | Queen — Bohemian Rhapsody, opera section | User-supplied Pattern 1; no chorus DSP is implied by its macro metadata. |
| 043 | SUPERST CLAV | superstition-clav | Stevie Wonder — Superstition | LCD-safe shortening of the supplied name SUPERSTITION CLAV; original name retained in provenance. User-supplied Pattern 1; not independently verified against recording. |
| 044 | FAST CAR PLUCK | fast-car-pluck | Tracy Chapman — Fast Car | User-supplied Pattern 1; not independently verified against recording. |
| 045 | WONDERWALL PAD | wonderwall-pad | Oasis — Wonderwall | User-supplied Pattern 1; not independently verified against recording. |
| 046 | FLASHLIGHT BASS | flashlight-bass | Parliament — Flash Light | User-supplied bass Pattern 1; distinct from the stab candidate. |
| 047 | FLASHLIGHT STAB | flashlight-stab | Parliament — Flash Light | User-supplied stab Pattern 1; distinct from the bass candidate. |
| 048 | CHAMELEON BASS | chameleon-bass | Herbie Hancock — Chameleon | User-supplied Pattern 1; source macro Drive=0.40 and engine drive=0.36 remain distinct. |
| 049 | FRIENDS ELEC | friends-electric | Gary Numan — Are 'Friends' Electric? | LCD-safe shortening of the supplied name FRIENDS ELECTRIC; original name retained in provenance. User-supplied Pattern 1; not independently verified against recording. |
| 050 | BLINDED LEAD | blinded-lead | Manfred Mann's Earth Band — Blinded by the Light | User-supplied Pattern 1; not independently verified against recording. |
| 051 | ROUNDABOUT LEAD | roundabout-lead | Yes — Roundabout | User-supplied Pattern 1; not independently verified against recording. |
| 052 | PLANTASIA WARM | plantasia-warm | Mort Garson — Plantasia | User-supplied Pattern 1; not independently verified against recording. |
| 053 | SUN MOOG IIIP | sun-moog-iiip | The Beatles — Here Comes the Sun | User-supplied Pattern 1; not independently verified against recording. |

## SONGS — owner-supplied new candidate records

The following 15 records were supplied directly by the owner and are now serialized as separate shared candidate JSON files without numeric filename prefixes on branch `feat/m55-patch-framework-tier-p-2027-01-02` (commit `34ab53a39cc618d4fa99325b1a53aa8233d4fbbc`). Their original patch names, source BPM values, sound settings, macro source labels/positions and all 16 Pattern 1 steps are preserved in provenance. Source-audit corrections have since adjusted the executable candidate timing for five records: MOON TAURUS SUB uses 73 BPM / 1/16 / 67% swing; FIRESTARTER GRT uses 142 BPM; BLOCK ROCKIN uses 109 BPM; GLORY BOX PAD uses 60 BPM / 1/16; MAD WORLD SIX uses 119 BPM. WHIP IT LIB remains 158 BPM, confirmed by a score and independent tempo sources. The Tier P candidate validator and regression tests passed for all 33 candidates on commit `45e94563917cdee481403f6848b25fcbb647d468` (workflow run #57). These records remain source-unverified song candidates: Patterns 2–16 are silent placeholders, not completed arrangements.

| Library no. | Patch name | Stable ID to use | Recording reference | BPM |
|---:|---|---|---|---:|
| 054 | MOON TAURUS SUB | moon-taurus-sub | The Police — Walking on the Moon | 73 |
| 055 | FIRESTARTER GRT | firestarter-grt | The Prodigy — Firestarter | 142 |
| 056 | WHIP IT LIB | whip-it-lib | Devo — Whip It | 158 |
| 057 | DAFT MOTHER 32 | daft-mother-32 | Daft Punk — Instant Crush | 110 |
| 058 | CLOSER MOD BASS | closer-mod-bass | Nine Inch Nails — Closer | 90 |
| 059 | DA FUNK MS20 | da-funk-ms20 | Daft Punk — Da Funk | 111 |
| 060 | BLOCK ROCKIN | block-rockin | The Chemical Brothers — Block Rockin' Beats | 109 |
| 061 | GLORY BOX PAD | glory-box-pad | Portishead — Glory Box | 60 |
| 062 | MAD WORLD SIX | mad-world-six | Tears for Fears — Mad World | 119 |
| 063 | DONT GO RIFF | dont-go-riff | Yazoo — Don't Go | 126 |
| 064 | BABA ORILEY SEQ | baba-oriley-seq | The Who — Baba O'Riley | 117 |
| 065 | TAKE ON ME ARP | take-on-me-arp | a-ha — Take On Me | 169 |
| 066 | SWEET DREAMS BS | sweet-dreams-bs | Eurythmics — Sweet Dreams (Are Made of This) | 125 |
| 067 | MIDNIGHT HOOK | midnight-hook | M83 — Midnight City | 105 |
| 068 | BLADE SWELL | blade-swell | Vangelis — Blade Runner Blues | 68 |

BPM values in this table are the current executable candidate tempos. Where they differ from the owner's original supplied tempo, the supplied value remains in provenance and the source-based correction is documented in docs/audits/M55_SONG_SOURCE_AUDIT_2027-01-02.md. Timing subdivision and swing are also part of the source mapping: MOON TAURUS SUB uses 1/16 at 73 BPM with 67% swing; GLORY BOX PAD uses 1/16 at 60 BPM. DAFT MOTHER 32 is specifically mapped to Instant Crush; Doin' It Right is a separate song at a different tempo and key.

## Initial contract and data-quality findings

These are audit findings, not claims that a patch has been corrected or accepted.

- The shared patch schema v1 requires 16 pattern slots and exactly 16 steps per pattern. Longer musical form must be expressed as a progression of patterns; do not make a pattern longer than 16 steps.
- Schema v1's `macros` field stores four parameter-ID strings. It does not encode the supplied macro display labels and normalized default positions. Keep the labels/positions as provenance until a separately versioned macro contract exists.
- Square-wave source requests map to the existing M55 pulse waveform (PUL). Do not add a new square oscillator enum.
- The current M55 engine does not provide a verified chorus processor. A source label such as ChorusDet/ChorusDetune must not be implemented or described as chorus. Where technically justified, oscillator fine detune can be a separately named approximation, not an equivalent effect.
- Reverb decay is absent from many owner-supplied patch specifications. Any provisional value must be explicitly identified as an engineering assumption, not source-derived.
- A preliminary inspection found factory patterns where `len=2` coexists with eight active gates in the 16-step array (including EPIC BRASS and REACTOR PULSE/BASS/PLUCK/PAD). The 16-step arrays repeat a two-step on/off pulse; the current transport plays only the first two steps. This may be intentional short-loop data, not a schema violation. Preserve it until the intended performance length is confirmed; do not silently change it to 16.
- `SOLAR BRASS VAR` currently has no active sequencer steps. Do not fill it with arbitrary notes; it is an Inspired by timbre preset unless a performance role is established.
- The existing candidate validator is Tier P shape + WebPlayer model validation. It does not establish firmware compatibility, renderer-effect evidence, audio fidelity or physical FM-1 acceptance.
- The 960 contract is separate from the 16-pattern song arrangement. The current `s960` schema represents three rows of eight values, stage states, range, chain and clock; it must not be conflated with a 16-pattern song sequence.

## Contract corrections identified on the Tier P branch\n\nThe Tier P workflow on commit `3c1230256ac94145d13d67f8953818bb6b36d0d3` reported 15 valid and 3 invalid of 18 candidates. The three failures were display names longer than the FM-1 LCD limit of 15 characters. On the Tier P branch, the names were shortened while stable IDs and original source names were retained in provenance:\n\n- `ANOTHER ONE BASS` → `ANOTHER BASS` (`queen-another-one-bass`)\n- `SUPERSTITION CLAV` → `SUPERST CLAV` (`superstition-clav`)\n- `FRIENDS ELECTRIC` → `FRIENDS ELEC` (`friends-electric`)\n\nThe same audit found a test defect: the first five supplied-candidate assertions referenced an undefined `steps` variable instead of comparing the supplied note array. That assertion was corrected on the Tier P branch. A rerun is required before claiming the fixes pass.\n\n## Song reconstruction acceptance policy

For every SONGS entry:

- Use the original recording as the musical reference and document the specific source material used.
- Establish tempo, meter, tonal centre, phrase lengths, note/rhythm content, articulation and section order before generating additional patterns.
- Preserve owner-supplied Pattern 1 exactly as the intake baseline; corrections require an explicit comparison and a recorded reason.
- Build the full relevant part arrangement across the available pattern slots. Do not fill slots merely to reach 16: use only musically justified sections/variations and document the order and repeats.
- Separate recording-derived facts, score/tab-derived facts, reconstruction decisions and unresolved uncertainty.
- Map only to implemented M55 oscillators, envelopes, filter, modulation, sequencer and effects. Record any impossible source characteristic as an explicit limitation.
- Do not claim note-for-note transcription, complete arrangement, renderer support, firmware compatibility or hardware acceptance without the corresponding evidence.
- A 16-pattern library is not itself a song-playback chain. Automatic song playback remains a separate transport/contract capability and is not claimed by this catalogue.

## Scope boundary

This catalogue is documentation and classification only. It does not change patch JSON, factory ordering, persistent bank allocation, runtime, DSP, schema, firmware, or hardware state. No PR is merged and no firmware is flashed by this change.
