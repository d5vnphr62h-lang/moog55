# M55 complete patch-library expansion audit — 2027-01-02

## Owner direction

The owner requests a renewed examination and substantial musical expansion of all relevant M55 patches, following the Rasputin Bass candidate as the reference approach. A 16-step pattern is one phrase/unit, not the maximum length of a song. Where the source and patch role justify it, the 16 pattern slots should form a longer arrangement with distinct sections, variations, transitions and ending material.

The objective is to approach the recognizable musical character as closely as the historical M55 model permits. Do not add modern synthesis capabilities or silently approximate absent modules/effects. Keep WebPlayer and firmware semantics within the actual model and target capabilities.

## Baseline inspected

Branch: `feat/m55-patch-framework-tier-p-2027-01-02`  
PR: #230 (Draft; not merged)  
Inspection source: shared patch records at the PR head.

### Shared factory library

- 35 records in `shared/patches/factory/`.
- Every record has 16 pattern slots.
- 34 records have exactly one active pattern; one record (`SOLAR BRASS VAR`) has no active sequencer steps.
- Therefore, the directory currently has only 34 active patterns across 35 records, despite containing 560 pattern slots.
- The active patterns are mostly short initial ideas (commonly 2–10 active steps), not complete song arrangements.
- Song-linked and historical records include LUCKY MAN, TOMITA CHOIR, FRANKEN SWOOSH, POP CORN, ALIEN DRONE, MONO GLIDE, MODULAR FX, ENGINE IN G, LEAD SEQ, EPIC BRASS, KARN EVIL 9, TD SCHULZE SEQ, PULSE VAR, RAINGLASS GTR, DISCO CIRCUIT, CHARIOTS FIRE, SHINE ON, AUTOBAHN and CARS.
- Other records are primarily instrument/timbre presets (for example M55 PIANO, VIOLIN, CELLO, E GUITAR, TRUMPET, SAXOPHONE, FLUTE, CLARINET and ORGAN). These should not receive arbitrary song arrangements simply to fill pattern slots; first establish whether the sequencer is intended as part of their factory use.

### Shared candidate library

- 18 records in `shared/patches/candidates/`.
- RASPUTIN BASS has 16 active patterns and 170 active steps in total. It is the only candidate with a multi-pattern arrangement at this baseline.
- The other 17 candidates each have exactly one active pattern; their remaining pattern slots are silent.
- This includes BILLIE JEAN BASS, five Bowie/Queen candidates and the eleven additional candidates supplied on 2027-01-02.

## What Rasputin establishes

RASPUTIN BASS demonstrates the intended direction:
- all 16 pattern slots are used as distinct arrangement units;
- the patterns cover different musical roles (opening, verse, lift, hook, turnaround, breakdown and outro);
- variations preserve a coherent tonal centre and groove;
- the patch remains an M55 implementation using existing oscillators, filter, envelope, drive and reverb;
- the provenance explicitly distinguishes source-derived facts from newly arranged variations;
- it is not misrepresented as a full note-for-note transcription or as audio-verified.

This is the model for completeness and arrangement structure, not permission to copy Rasputin's note content or to invent unsupported DSP.

## Required expansion method

For every song-linked patch:

1. Re-identify the musical role of the patch (bass, lead, pad, ostinato, stab, drone, arpeggio or other).
2. Re-check reliable source material for tempo, meter, tonal centre, instrumentation, structure and performance characteristics. Prefer official credits/interviews, licensed scores or user-supplied source material where available. Record what each source actually supports.
3. Build an arrangement map before editing pattern data. Use up to 16 pattern slots for section/phrase variants. A pattern is 16 sequencer steps under the current contract; a longer performance is represented as an ordered progression of patterns, not by exceeding 16 steps.
4. Use pattern slots for meaningful musical progression: intro, main theme/verse, response, lift, chorus/hook, bridge/breakdown, transition and outro as appropriate. Do not force irrelevant sections into an instrumental part.
5. Preserve source-specific groove, rests, accents, note register, phrase contour and articulation as far as the M55's actual sequencer and sound engine allow.
6. Where exact note content is not user-supplied or available under an appropriate licence, create a clearly labelled arrangement inspired by the documented structure and musical characteristics; do not claim a full transcription.
7. Keep sound design and sequencer authorship distinct. Do not alter oscillator, filter, envelope, cable or FX settings merely to fill pattern slots. Any sound-design change needs a documented reason tied to the historical M55 architecture.
8. Mark unsupported features explicitly. In particular, do not claim chorus, sample playback, velocity response, polyphonic behaviour or other features unless the relevant M55 runtime actually implements them.
9. Add regression tests for all 16 pattern slots, BPM/rate/gate/swing, active-pattern selection and exact note/gate/accent tuples. Also assert that non-sequencer fields remain unchanged when the task is a sequencer-only expansion.
10. Record the provenance status (HISTORICAL / RECONSTRUCTION / INSPIRED), source limitations, inferred values and unresolved questions.

## Priority order

### Priority A — song-linked factory patches
Revisit the factory records that already represent a named historical track or musical sequence. Expand them first, retaining existing patch identity, sound parameters and bank index. Initial candidates include the historical/song-linked records in indices 1–12 and 32–36, plus RAINGLASS GTR at index 21. Confirm the full inventory and source basis before changing each record.

### Priority B — existing song candidates
Expand the 17 one-pattern song candidates after the factory baseline, using the same evidence and provenance rules. Rasputin remains the reference implementation and should not be rewritten without a specific defect.

### Priority C — generic instrument/timbre presets
Review the remaining factory records for intended use. Keep them as playable timbre presets if a full sequencer arrangement is not part of their purpose. Where a useful demo phrase or performance pattern is appropriate, label it as a demo/illustrative sequence rather than implying it is a song transcription.

## Technical constraints

- The current patch contract requires exactly 16 patterns with exactly 16 steps per pattern.
- Do not exceed the 16-step pattern limit. Longer musical form is expressed through the sequence of patterns.
- Preserve existing supported note, gate and accent semantics.
- Do not change the schema, WebPlayer DSP, firmware DSP, generators or bank layout as part of a data-only patch expansion unless separately justified and reviewed.
- `shared/patches/factory/` and `shared/patches/candidates/` are separate lifecycle areas. Candidate data must not be silently promoted to the persistent factory bank.
- Candidate index is not a persistent bank-slot allocation.
- Do not claim firmware compatibility or physical FM-1 acceptance based solely on shared JSON or WebPlayer validation.
- No merge, firmware build/flash, bank promotion or release is authorized by this audit.

## Acceptance evidence for each expanded patch

The patch's record should state:
- sources checked and what each establishes;
- arrangement map and pattern-role labels;
- which material is source-derived versus reconstructed;
- exact BPM/rate/gate/swing and 16-step note/gate/accent content per pattern;
- sound-design values preserved or changed and why;
- unsupported or approximated capabilities;
- automated validation result and exact commit SHA;
- separate listening/owner acceptance status.

## Current conclusion

The patch library is structurally prepared for multi-pattern arrangements, but almost all existing records are musically underfilled. The next work should not be a blind bulk fill of silent patterns. It should be a source-led arrangement expansion, beginning with song-linked factory patches and then the 17 one-pattern song candidates. Generic instrument presets should be treated according to their actual purpose.

No patch data was changed by this audit. No PR was merged and no firmware or persistent bank was changed.


## Follow-up after the initial baseline — 2027-01-02

The baseline above remains a snapshot of the 35 factory / 18 candidate state at commit 3c1230256ac94145d13d67f8953818bb6b36d0d3. Subsequent work added fifteen owner-supplied song candidates without changing the factory directory:

- MOON TAURUS SUB
- FIRESTARTER GRT
- WHIP IT LIB
- DAFT MOTHER 32
- CLOSER MOD BASS
- DA FUNK MS20
- BLOCK ROCKIN
- GLORY BOX PAD
- MAD WORLD SIX
- DONT GO RIFF
- BABA ORILEY SEQ
- TAKE ON ME ARP
- SWEET DREAMS BS
- MIDNIGHT HOOK
- BLADE SWELL

The candidate directory now contains 33 records. Tier P validation and regression tests passed on commit f981b7c8ea81b882dde0926a00a6816c6bb70ab8 (GitHub Actions run 53248240594): 33 valid, 0 invalid; all 33 candidate regression checks passed.

Three earlier candidate display names were shortened to satisfy the 15-character FM-1 LCD limit: ANOTHER ONE BASS → ANOTHER BASS, SUPERSTITION CLAV → SUPERST CLAV, and FRIENDS ELECTRIC → FRIENDS ELEC. Stable IDs and original source names remain preserved in provenance. The first supplied-candidate test loop was also corrected to compare its declared note fixture instead of an undefined variable.

The fifteen new candidate records preserve their supplied Pattern 1 data and synth parameters. Their Patterns 2–16 remain silent placeholders, their 1/8 subdivision is provisional, and unspecified reverb decay remains provisional at 1.2 seconds. They have not yet been checked against the original recordings. They are candidate records, not completed song arrangements.

The Tier P result remains limited to record shape and current WebPlayer model validation. Firmware compatibility remains NEEDS_REVIEW; no renderer-effect evidence, firmware target build, physical FM-1 acceptance, bank allocation, factory promotion or PR merge is claimed. The next phase is source-led musical reconstruction, not bulk filling of the silent patterns.


## Source-led song pass and latest candidate validation — 2027-01-02

The source audit now covers all fifteen owner-supplied song-patch records and is maintained in docs/audits/M55_SONG_SOURCE_AUDIT_2027-01-02.md. It distinguishes verified tempo/key/section evidence from unresolved note, part-role and arrangement questions.

Applied executable timing/identity corrections include:
- MOON TAURUS SUB: 73 BPM half-time, 1/16 grid, 67% swing, equivalent to the published 145–146 BPM swung-eighth grid.
- FIRESTARTER GRT: 142 BPM.
- BLOCK ROCKIN: 109 BPM.
- GLORY BOX PAD: 60 BPM half-time, 1/16 grid, equivalent to 120 BPM at 1/8.
- MAD WORLD SIX: 119 BPM.
- DONT GO RIFF: 126 BPM.
- DAFT MOTHER 32 is specifically associated with Instant Crush; Doin' It Right is a separate 178 BPM / F-sharp-major track.
- WHIP IT LIB remains 158 BPM; its 6/4 interlude is a separate arrangement requirement.

Pattern 1 note/gate/accent tuples remain unchanged where source-note or part-role certainty is insufficient. SWEET DREAMS BS, TAKE ON ME ARP, BABA ORILEY SEQ and WHIP IT LIB have useful source alignment, but their complete section arrangements still need to be built. Other tracks have documented note/pitch/part discrepancies and must not be bulk-filled by invented variations.

Latest Tier P workflow run 68 on commit 035ca5511c59eb11c7bb94147a45cc752fe06b56 passed: 33 candidates, 33 valid, 0 invalid, and all 33 regression checks passed. This is still structural and WebPlayer model validation only. No renderer-effect, firmware-target, physical FM-1, persistent-bank or factory-acceptance claim is made.


## Native preflight evidence and scope caveat — 2027-01-02

The candidate branch now includes the executable tools/m55_patch_preflight.sh wrapper and runs it in the Tier P workflow. Run 70 on commit dcbb9b6fe8d81de373941ddeaa30dce201a76d4d passed with compiler cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0.

The actual delegated engine-c/build_and_test.sh currently runs only three targets (DSP regression, 902/984 module test and 911 contour test). It does not cover all categories listed in the owner procedure (typed cable matrix, patch editor bounds, sanitizers, filter stability and voice stealing). The broader tests/run_all.sh includes additional tests but is not called by the wrapper. This mismatch is documented in docs/proposals/M55_PATCH_PREFLIGHT_SCOPE_RECONCILIATION_2027-01-02.md and remains open.

Therefore the exact preflight command passed, but the complete preflight scope described by the owner procedure is not yet demonstrated.
 

## Latest source correction and preflight update — 2027-01-02

SWEET DREAMS BS Pattern 1 now follows the published right-hand riff pitch-class sequence; steps 12 and 16 were corrected to C4. The separate left-hand riff remains unimplemented. Current branch limitations: no VCO PWM destination in the eight-destination native enum, and the C renderer outputs mono. The 960/962 CV2/CV3-to-oscillator-pitch concept remains a hypothesis until exact renderer-effect tests pass.

Tier P and native preflight passed again on commit 96d0184772a497e124e39629b7a301fc85d99632 (GitHub Actions run 73): 33 valid candidates, 0 invalid, 33 regression checks passed, and sh tools/m55_patch_preflight.sh passed. Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_73_2027-01-02.txt.

The native preflight coverage gap remains open: the wrapper's delegated engine-c/build_and_test.sh currently runs three targets, not the full set of categories described in the owner procedure.


## Latest 960/962 renderer and transport evidence — run 80

The current C engine now has positive renderer-effect evidence for two exact external-CV pitch routes:
- EXT1 CV -> VCO2 1V/oct: baseline 442.0 Hz; CV 0.5 -> 624.0 Hz; removal -> 442.0 Hz.
- EXT2 CV -> VCO3 1V/oct: baseline 442.0 Hz; CV 0.5 -> 624.0 Hz; removal -> 442.0 Hz.
- Both routes together rendered simultaneous 523.3 Hz and 622.3 Hz components, peak 0.332, without clipping.

The WebPlayer transport suite passed 9 tests, including 960 row-1 pitch, row-2/row-3 external CV, SKIP/STOP, row-3 timing and 962 24-stage chain. Full audit: docs/audits/M55_960_962_CAPABILITY_AND_RENDERER_AUDIT_2027-01-02.md.

GitHub Actions run 80 on commit 2e34027c75a639bb4e1eb99a61e87605540c38c3 passed: 33 candidate records valid, 0 invalid, 33 regression checks passed, WebPlayer transport 9/9, and native host preflight passed. Complete preflight output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_80_2027-01-02.txt.

The preflight wrapper now runs four engine-c targets, including the 960 CV renderer test. It still does not run the full typed cable matrix, patch editor bounds, sanitizers, filter stability and voice-steal set described in the owner procedure. That scope discrepancy remains open.


## Three song arrangement maps and latest validation — run 83

Source-led full-form maps now exist for WHIP IT, SWEET DREAMS and TAKE ON ME. Their current owner-supplied Pattern 1 data is retained where part identity or note-level source certainty is unresolved. The maps document section order, meter/harmony references, intended M55 part role, and remaining gaps. No speculative Patterns 2–16 were filled.

Run 83 on commit 4754d54ba7d46a1690e8d1efde865c8f87cf6045 passed:
- 33 candidates valid, 0 invalid.
- 33 candidate regression checks passed.
- 9 WebPlayer transport tests passed.
- Native host preflight and 960 CV renderer tests passed.
- Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_83_2027-01-02.txt.


## Latest run 85 validation

The three source-led arrangement maps and candidate provenance updates for WHIP IT, SWEET DREAMS and TAKE ON ME passed run 85 on commit 33f56a3b1a64c19101ee665e1e5a2d912be00862: 33/33 candidates valid, 33 regression checks, 9 transport tests and native preflight passed. Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_85_2027-01-02.txt.
