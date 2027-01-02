# M55 Patch Framework — executable Tier P implementation

**Status:** Draft / 33 candidate records validated; source-led song work and 960/962 host tests in progress  
**Branch:** `feat/m55-patch-framework-tier-p-2027-01-02`  
**Scope:** Shared candidate records, validators, documentation and host regression tests. No DSP renderer implementation, factory bank, firmware image or persistent storage is changed.

## What is implemented

- `tools/m55-patch.js validate --all` scans `shared/patches/candidates/*.json`.
- `tools/m55-patch.js validate --id <stable-id>` validates one candidate.
- JSON record shape checks cover the required v1 record sections, provenance source shape, 16 pattern slots and 16 step records per pattern, MIDI 0–127, gate/accent 0–1, and four legacy macro parameter IDs.
- The existing `web/model.js` `M55MODEL.validate()` is called for WebPlayer model semantics, including parameter sanitization, known macro IDs, module/cable legality, sequencer constraints and the current WebPlayer note range 24–96.
- The CLI emits a machine-readable JSON report and exits non-zero on invalid candidates.
- Regression tests now cover all 33 candidates, exact owner-supplied Pattern 1 tuples (with documented source corrections), timing mappings and contract-negative fixtures.
- `tests/transport.test.js` runs 9 WebPlayer sequencer tests, including 16-pattern selection, 960 row outputs, SKIP/STOP, row-3 timing and 962 24-stage chain behavior.
- `engine-c/test_m55_960_cv_routes.c` provides exact C renderer-effect tests for EXT1 CV -> VCO2 1V/oct and EXT2 CV -> VCO3 1V/oct, including cable removal, unrelated-oscillator controls and simultaneous operation.
- `tools/m55_patch_preflight.sh` is executable on the candidate branch and is invoked in CI.

## Current status — latest validated head\n\n- Candidate branch: `feat/m55-patch-framework-tier-p-2027-01-02`\n- Latest tested commit: `2e34027c75a639bb4e1eb99a61e87605540c38c3`\n- GitHub Actions run 80: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53250415811 — success.\n- Candidate validator: 33 valid, 0 invalid; all 33 candidate regression checks passed.\n- WebPlayer transport regression: 9 tests passed, including 960/962 semantics.\n- Native host preflight: passed with `cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0`; four targets now run, including exact 960 CV renderer-effect tests. Complete output: `docs/test-results/M55_PATCH_PREFLIGHT_RUN_80_2027-01-02.txt`.\n- Positive renderer evidence: EXT1 CV -> VCO2 1V/oct and EXT2 CV -> VCO3 1V/oct each shift the target oscillator from approximately 442 Hz to 624 Hz at CV 0.5; cable removal returns to baseline. Both routes together render 523.3 Hz and 622.3 Hz simultaneously without clipping.\n- Source corrections: MOON TAURUS SUB uses 73 BPM / 1/16 / 67% swing; FIRESTARTER GRT 142 BPM; BLOCK ROCKIN 109 BPM; GLORY BOX PAD 60 BPM / 1/16; MAD WORLD SIX 119 BPM; DONT GO RIFF 126 BPM. DAFT MOTHER 32 is mapped to Instant Crush. SWEET DREAMS BS Pattern 1 steps 12 and 16 were corrected to C4 from the published right-hand riff.\n- Full song arrangements remain incomplete. The new intake candidates still have silent Patterns 2–16 except where explicitly stated; no candidate is yet a completed full-song arrangement.\n- The 960 mode is distinct from the 16-pattern sequencer; firmware parity and physical FM-1 acceptance remain unverified. CV2/CV3 are 8-stage lanes, and the renderer is mono.\n- Preflight coverage remains narrower than the owner procedure: typed cable matrix, patch-editor bounds, sanitizers, filter stability and voice-steal tests are not all invoked by the wrapper. See `docs/proposals/M55_PATCH_PREFLIGHT_SCOPE_RECONCILIATION_2027-01-02.md`.\n- No factory promotion, bank assignment, persistent write, firmware build/flash, physical acceptance or PR merge has occurred.\n\n## Important boundaries

- This first implementation performs explicit record-shape checks plus the existing WebPlayer model validator. It does **not** yet execute a general JSON Schema 2020-12 validator.
- The parameter and port registries remain draft WebPlayer-observed proposals, not normative cross-runtime registries.
- Firmware compatibility remains `NEEDS_REVIEW` until a reviewed FM-1 capability manifest and firmware-side validator/harness exist.
- Candidate `index` is legacy interchange metadata only. The framework does not assign a persistent factory/user bank slot.
- No target generation, bank promotion, merge, firmware build/flash or physical hardware acceptance is performed.

## Run

```sh
node tools/m55-patch.js validate --all
node tools/m55-patch.js validate --id boney-m-rasputin-bass
node tests/m55-patch-framework.test.js
node tests/transport.test.js
sh tools/m55_patch_preflight.sh
```

## Next implementation gates

1. Reconcile the preflight wrapper with the full owner-defined native test scope.
2. Add formal JSON Schema validation with pinned tooling or an audited dependency-free implementation.
3. Add candidate-wide stable-ID and source/index collision reporting, explicitly separating legacy index from bank slot.
4. Add machine-readable WebPlayer and FM-1 capability manifests based on runtime source audits, including cross-runtime 960 conformance.
5. Complete source-accurate Patterns 2–16 and define a versioned modern song-order contract without changing the existing 16-pattern contract silently.
6. Add Tier I renderer tests for any further cable routes and complete firmware/physical acceptance separately.


## First CI evidence — 2027-01-02

GitHub Actions workflow `M55 Patch Framework Tier P` completed successfully:

- Run: [53243750803](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53243750803)
- Head commit: `9911dc828ec89ba3f87dc22d0b04abc8b07d0186`
- Event: push
- Job: Candidate structural and WebPlayer model validation
- `node tools/m55-patch.js validate --all`: 1 candidate, 1 valid, 0 invalid.
- Candidate: `boney-m-rasputin-bass` / `RASPUTIN BASS`.
- `node tests/m55-patch-framework.test.js`: passed; output reports 8 assertions passed.
- The report explicitly leaves firmware at `NEEDS_REVIEW` and bank slot at `NOT_ASSIGNED`.

This is actual CI execution of the first Tier P slice. It is not a full JSON Schema 2020-12 validation, Tier I engine render, firmware conformance, audio listening acceptance or physical FM-1 test. The next code change will require another CI run on its new head SHA before its result is described as green.


## Billie Jean Bass candidate — 2027-01-02

Added `shared/patches/candidates/47-billie-jean-bass.json` and `docs/patches/MICHAEL_JACKSON_BILLIE_JEAN_BASS_MAPPING.md`.

- Stable ID: `billie-jean-bass`; display name: `BILLIE JEAN BASS`.
- Supplied tempo, oscillator choices, detune, filter, envelope, drive, reverb mix and all 16 step note/gate/accent tuples are retained.
- Square maps to the existing M55 PUL waveform; triangle maps to TRI.
- One 16-step pattern was supplied, so it is Pattern 1; Patterns 2–16 are silent placeholders.
- Reverb decay was not supplied; 1.2 seconds is explicitly provisional.
- Macro labels/positions are documented as source metadata only; schema v1 cannot express them as executable normalized macro controls.
- No bank slot was allocated and no firmware compatibility is claimed.

The Tier P regression test was extended to assert the Billie Jean candidate's WebPlayer model validation and exact supplied step sequence. The run triggered by the intermediate candidate commit was cancelled by the subsequent rapid commits; the latest branch head must be tested before this candidate is called CI-validated.


### LCD and provenance correction from first CI run

The first CI attempt after adding Billie Jean correctly rejected the candidate:
- `BILLIE JEAN BASS` exceeded the 15-character FM-1 LCD name limit.
- `ARRANGED_FROM_USER_SUPPLIED_DATA` was not an allowed `origin.status` enum.

Both issues were corrected:
- LCD display name and `params.name`: `BILLIE J BASS` (the full song/patch title remains in the mapping documentation and provenance).
- `origin.status`: `INSPIRED`, with the conversion details in `origin.translation`.

The failed run is retained as useful evidence that the validator catches these contract violations. A new CI run on the corrected branch head is required before marking Billie Jean Tier P-valid.


### Billie Jean regression-test correction

The next CI run confirmed that both candidates passed the validator (2 valid, 0 invalid), but the regression test itself failed because it expected the `--id` CLI result to contain both candidates. The test invoked the single-ID mode for Rasputin and then asserted a total count of two. Corrected the CLI test to use `validate --all`. This was a test-harness expectation error, not a patch validation failure. The new branch head requires a fresh CI run.


### Billie Jean Tier P CI — corrected implementation

GitHub Actions run [53244173173](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53244173173) completed successfully on commit `d4dfcec4bc8efb74248f0191f86d430c47ac92c5`.

- Candidate validator: 2 candidates, 2 valid, 0 invalid.
- Rasputin Bass: schema-shape and WebPlayer model valid.
- Billie Jean Bass: schema-shape and WebPlayer model valid.
- Regression test job: passed, including exact checks for Billie Jean's 16 supplied steps and mapped synth parameters.
- Firmware compatibility: still `NEEDS_REVIEW`.
- Persistent bank slot: `NOT_ASSIGNED`.

This is Tier P validation only. It does not claim engine audio-render, firmware conformance or physical FM-1 acceptance.


## Bowie and Queen candidate batch — 2027-01-02

Added five user-supplied candidates to the same Tier P candidate directory:

- `david-bowie-ashes-riff` — `ASHES RIFF`, 120 BPM.
- `david-bowie-heroes-drone` — `HEROES DRONE`, 114 BPM.
- `queen-another-one-bass` — `ANOTHER ONE BASS`, 110 BPM.
- `queen-bohemian-riff` — `BOHEMIAN RIFF`, 144 BPM.
- `queen-bohemian-opera` — `BOHEMIAN OPERA`, 132 BPM.

The supplied Pattern 1 note/gate/accent tuples and synth parameter values are converted into the existing M55 candidate model. Patterns 2–16 are silent placeholders because no additional patterns were supplied. Macro labels and normalized positions are retained in provenance only; they are not executable schema-v1 macro mappings. “ChorusDetune” is not implemented as chorus because the current engine has no chorus DSP. Unspecified reverb decay remains a provisional 1.2-second value.

The regression test now checks all five candidate IDs, BPM values, 16-note sequences, and silent placeholder patterns; the CLI candidate-count expectation is seven (Rasputin, Billie Jean, and these five). The latest head must complete CI before these five candidates are described as Tier P-valid. Firmware compatibility remains `NEEDS_REVIEW`; candidate indices 12–16 are not bank-slot assignments.


## Additional user-supplied patch batch — 2027-01-02

Added eleven more named candidates, bringing the Tier P candidate set to eighteen:

- SUPERSTITION CLAV
- FAST CAR PLUCK
- WONDERWALL PAD
- FLASHLIGHT BASS
- FLASHLIGHT STAB
- CHAMELEON BASS
- FRIENDS ELECTRIC
- BLINDED LEAD
- ROUNDABOUT LEAD
- PLANTASIA WARM
- SUN MOOG IIIP

All supplied 16-step note/gate/accent tuples are stored as Pattern 1. The test suite now compares all three values at every step for these eleven candidates, in addition to checking BPM, candidate presence and 16-step shape. Candidate-count expectations are eighteen.

The mapping document is `docs/patches/ADDITIONAL_PATCH_CANDIDATES_SUPPLIED_BATCH_2027-01-02.md`. Conversion boundaries remain unchanged: macros are provenance-only under schema v1; square maps to PUL; envelope milliseconds are converted to seconds; reverb decay is provisional at 1.2 seconds; candidate indices do not allocate bank slots; firmware remains `NEEDS_REVIEW`.

Source discrepancy preserved: CHAMELEON BASS supplies macro Drive=0.40 but engine drive=0.36. Both values are retained in their respective fields; engine drive remains 0.36.


## Expanded song candidate set and corrected Tier P baseline — 2027-01-02

The candidate set now contains 33 shared candidate records. Fifteen owner-supplied song-patch specifications have been serialized as separate candidate JSON files with descriptive filenames and no numeric prefixes:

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

For each new record, Pattern 1 preserves the supplied 16 note/gate/accent tuples and the supplied synth values. Patterns 2–16 remain silent placeholders. The new records are INSPIRED provenance status because the supplied data has not yet been independently verified against the original recordings; they are catalogued under SONGS because each has a named recording reference.

### Contract corrections

The Tier P run on commit 3c1230256ac94145d13d67f8953818bb6b36d0d3 exposed three LCD-name failures:
- ANOTHER ONE BASS exceeded the 15-character display limit.
- SUPERSTITION CLAV exceeded the 15-character display limit.
- FRIENDS ELECTRIC exceeded the 15-character display limit.

The candidate display names were shortened to ANOTHER BASS, SUPERST CLAV and FRIENDS ELEC respectively. Stable IDs and the original supplied names remain in provenance. No musical step or synth parameter was changed for these name corrections.

The regression test also contained an undefined steps variable in the first supplied-candidate assertion loop. It now compares the actual note array against the declared notes fixture. The test suite was extended to assert the exact owner-supplied Pattern 1 tuples and mapped synth values for all 15 newly serialized records.

### Latest Tier P CI evidence

GitHub Actions workflow M55 Patch Framework Tier P completed successfully:

- Run: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53248240594
- Run number: 50
- Head commit: f981b7c8ea81b882dde0926a00a6816c6bb70ab8
- Candidate count: 33
- Valid: 33
- Invalid: 0
- node tests/m55-patch-framework.test.js: passed; output: M55 patch framework Tier P tests: thirty-three candidate checks passed.

This confirms JSON record shape and current WebPlayer model validation only. The report still marks firmware compatibility NEEDS_REVIEW and candidate bank slots NOT_ASSIGNED. No Tier I renderer-effect evidence, firmware target build, physical FM-1 acceptance, persistent bank write or factory promotion is claimed.

### Provisional values that remain open

- Most new owner-supplied candidate records use seq.rate=1/8 as a provisional convention. Two source-based timing mappings are now set to half-time grids: MOON TAURUS SUB uses 73 BPM / 1/16 / 67% swing for the source's approximately 145–146 BPM swung eighths; GLORY BOX PAD uses 60 BPM / 1/16 for the source's 120 BPM straight grid. Verify phrase alignment against the original recordings before declaring timing final.
- Reverb decay is set provisionally to 1.2 seconds where the owner did not supply a decay value. It is not source-derived.
- Macro labels and normalized positions are retained in provenance. Schema v1 only stores four parameter IDs; the source macro labels/positions are not executable controls.
- MAD WORLD SIX's ChorusDet source macro is not represented as a chorus effect. Its third macro parameter ID is vco2.fine, exposing oscillator detune only; the engine has no verified chorus DSP.
- Patterns 2–16 are not yet arrangements. Full song reconstruction requires source-led analysis of form, timing, note content, articulation and part role before those slots are populated.

No firmware was flashed, no persistent bank slot was assigned, no candidate was promoted to factory and no PR was merged.


## Source-led timing corrections — 2027-01-02

A first source audit was recorded in docs/audits/M55_SONG_SOURCE_AUDIT_2027-01-02.md. Based on published scores, original-mix listings and independent recording analyses, executable candidate timing was corrected while preserving the original owner-supplied values in provenance:

- MOON TAURUS SUB: owner supplied 73 BPM. Candidate uses 73 BPM, 1/16 and 67% swing as the half-time equivalent of the published 145–146 BPM swung-eighth grid.
- FIRESTARTER GRT: candidate tempo corrected from 140 to 142 BPM; source-part identity and notes remain under review.
- WHIP IT LIB: 158 BPM confirmed by a score labelled “As recorded by Devo”, Tency Music and independent tempo sources. The arrangement must include its 6/4 interlude.
- BLOCK ROCKIN: candidate tempo corrected from 124 to 109 BPM; the supplied pitch set still differs from the available riff tab and key references conflict.
- GLORY BOX PAD: owner supplied 60 BPM half-time. Candidate uses 60 BPM and 1/16, equivalent to the 120 BPM original at 1/8; note sequence remains incomplete against the recurring source bass figure.
- MAD WORLD SIX: candidate tempo corrected from 92 to 119 BPM; source evidence indicates F-sharp minor, while the supplied upper-register pattern and part identity remain unresolved.
- CLOSER MOD BASS remains at 90 BPM, consistent with the original recording reference.

No owner-supplied Pattern 1 note/gate/accent tuples were changed during these timing corrections. Source discrepancies and unresolved part roles are documented in the audit. The 33-candidate Tier P workflow passed again on commit 45e94563917cdee481403f6848b25fcbb647d468 (run #57): 33 valid, 0 invalid, and all 33 regression checks passed.

These corrections are still source-led candidate timing, not complete musical verification. Do not mark the arrangements complete until note events, phrase lengths, section order, articulations and the recording's part identity have been checked. No firmware or hardware acceptance is implied.


## Expanded source audit and song identity corrections — 2027-01-02

The source audit now covers the fifteen owner-supplied song-patch records. Important outcomes:

- DAFT MOTHER 32 is mapped to Instant Crush (110 BPM, B-flat minor). Doin' It Right is a separate 178 BPM / F-sharp-major recording and is not merged into this arrangement.
- DONT GO RIFF is corrected from 132 to 126 BPM based on original-tempo sources. Its supplied pitch collection appears three semitones below the B-flat-minor source context; notes remain unchanged pending exact riff verification.
- BABA ORILEY SEQ's 117 BPM / F-major context is confirmed. The original opening figure is a Lowrey organ part, which the M55 emulates.
- TAKE ON ME ARP's 169 BPM / A-major context is supported. The full arrangement must include the extended opening before the signature riff.
- SWEET DREAMS BS's 125 BPM / C-minor context and C/E-flat/A-flat/G riff pitch material are supported by a synth-recreation source. The original pulse-width modulation must be approximated only through supported M55 PWM.
- MIDNIGHT HOOK's 105 BPM / B-minor context is confirmed. The original has a processed-vocal four-note hook, separate synth layers and a saxophone outro; the supplied D-sharp note requires pitch review.
- BLADE SWELL's 68 BPM / F-sharp-minor context is supported by a chord-analysis source. Beatport's 146 BPM metadata conflicts; the owner tempo is retained pending direct recording verification. Supplied C/G note content needs source reconstruction.

The source audit is in docs/audits/M55_SONG_SOURCE_AUDIT_2027-01-02.md. The candidate records retain owner-supplied Pattern 1 data where note accuracy remains unresolved. No unsupported note substitutions were made in this pass.

### Latest Tier P CI evidence

After the source provenance and tempo corrections, GitHub Actions run 66 passed on commit 1586d1b35f69d30063055b1f783586b628373ca1:

- Candidate count: 33
- Valid: 33
- Invalid: 0
- Regression output: M55 patch framework Tier P tests: thirty-three candidate checks passed.

This remains Tier P structural and WebPlayer model validation only. It does not certify source-note accuracy, rendered sound, firmware compatibility or physical FM-1 acceptance.


## Latest provenance-only update — 2027-01-02

Source references were also attached directly to DA FUNK MS20 and CLOSER MOD BASS candidate records. The candidate set was revalidated after those changes:

- GitHub Actions run 68: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53249189834
- Commit: 035ca5511c59eb11c7bb94147a45cc752fe06b56
- 33 candidates; 33 valid; 0 invalid.
- All 33 candidate regression checks passed.

This remains Tier P only. No patch was promoted, no factory bank or persistent storage was changed, and no firmware or physical FM-1 acceptance is claimed.


## Native patch preflight — candidate-branch run 70

The exact tools/m55_patch_preflight.sh wrapper was added to the candidate branch as an executable file and invoked by the Tier P workflow.

- Candidate branch commit: dcbb9b6fe8d81de373941ddeaa30dce201a76d4d
- GitHub Actions run: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53249556043
- Compiler: cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0
- Command: sh tools/m55_patch_preflight.sh
- Result: PASS. The log reports M55 DSP regression tests and 911 contour tests passed; the 902/984 module test also ran without a separate pass line.

Coverage caveat: engine-c/build_and_test.sh currently invokes only three test targets. It does not invoke the typed cable compatibility matrix, patch editor bounds, sanitizers, filter stability sweep or voice-steal tests described by the owner procedure. tests/run_all.sh contains broader tests, but the wrapper does not call it. The discrepancy and preferred resolution are documented in docs/proposals/M55_PATCH_PREFLIGHT_SCOPE_RECONCILIATION_2027-01-02.md.

The preflight command passed, but the broader documented acceptance scope remains unresolved. Do not equate this run with the full native regression gate described in the procedure.
 

## Sweet Dreams source correction and 960/962 feasibility boundary — 2027-01-02

SWEET DREAMS BS Pattern 1 was corrected against the published MusicRadar right-hand riff pitch-class sequence. Steps 12 and 16 now resolve to C rather than the supplied A-flat and G. C4 was selected to preserve the owner's alternating octave/register pattern; the source lists pitch classes but not octave, so this octave choice is explicitly a mapping assumption. The original owner-supplied values are retained in provenance.

The source also identifies a separate left-hand riff, hard-panned opposite the right-hand riff. It is not yet encoded. The current native branch's eight-destination enum has no VCO PWM destination: fixed PUL/square is available, but dynamic PWM modulation cannot be claimed. The C renderer is mono, so the original stereo separation cannot be reproduced.

The 960/962 source audit is in docs/audits/M55_960_962_CAPABILITY_AND_RENDERER_AUDIT_2027-01-02.md. The WebPlayer has row-1 pitch plus row-2/row-3 external CV outputs and 962-style 8/16/24-stage row chaining. EXT1/EXT2 CV-to-VCO 1V/oct tuples are compatibility-accepted in the current C model, but exact renderer-effect tests are still required before using them to synthesize simultaneous riff lines. Cross-runtime/firmware parity is not established.

## Latest candidate and native preflight evidence — run 73

GitHub Actions run 73 passed on candidate commit 96d0184772a497e124e39629b7a301fc85d99632:
- 33 candidates; 33 valid; 0 invalid.
- All 33 candidate regression checks passed.
- sh tools/m55_patch_preflight.sh passed with cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0.
- Complete preflight output is preserved in docs/test-results/M55_PATCH_PREFLIGHT_RUN_73_2027-01-02.txt.

The same scope caveat remains: the wrapper's engine-c/build_and_test.sh invokes only three targets and does not demonstrate all the broader test categories listed in the owner procedure. See docs/proposals/M55_PATCH_PREFLIGHT_SCOPE_RECONCILIATION_2027-01-02.md.


## Song arrangement work started — WHIP IT — 2027-01-02

The next source-led arrangement target is DEVO — WHIP IT. Added:
- docs/patches/WHIP_IT_FULL_ARRANGEMENT_MAP_2027-01-02.md
- docs/proposals/M55_MODERN_SONG_ARRANGEMENT_CONTRACT_2027-01-02.md

The Songparts reference identifies an eight-track arrangement and approximate section landmarks from intro through outro. AllMusic and Sound On Sound independently identify the 6/4 instrumental interlude and the chorus's two-note semitone synth figure. The candidate now carries those source references and the part-identity caveat.

The owner-supplied Pattern 1 remains unchanged. Its pitches (F#3, B3, C#4, G#3, E4) have not yet been matched to a specific original track. Songparts labels E minor as estimated, while other score references are E-centred; the mode/part mapping is unresolved. Patterns 2–16 remain silent until note-level source evidence is sufficient.

The contract proposal recommends a separate companion song-arrangement document referencing the existing patch stable ID, rather than adding unsupported fields to strict patch schema v1. It defines section order, repeat counts, meter, step rate and per-section tempo, while keeping Pattern mode, modern Song mode and historical 960/962 mode distinct. This is a proposal only; no runtime or schema-v1 change was made.


## Second and third full-form arrangement maps — 2027-01-02

Added source-led arrangement maps for:
- WHIP IT: eight-track source arrangement, nine section landmarks, explicit 6/4 interlude and unresolved owner Pattern 1 part identity.
- SWEET DREAMS: recurring hook/verse structure, two interludes, bridge with stop, synth solo and outro; 125 BPM retained over 126 BPM score variants pending master comparison.
- TAKE ON ME: 12-bar extended intro before the signature riff, verse/pre-chorus, chorus, bridge, instrumental and outro; 169 BPM / A major supported.

The maps are in:
- docs/patches/WHIP_IT_FULL_ARRANGEMENT_MAP_2027-01-02.md
- docs/patches/SWEET_DREAMS_FULL_ARRANGEMENT_MAP_2027-01-02.md
- docs/patches/TAKE_ON_ME_FULL_ARRANGEMENT_MAP_2027-01-02.md

Each candidate JSON now carries additional source references and explicit uncertainties. No unsupported Pattern 2–16 notes were invented. The modern song-order contract remains a separate proposal because strict patch schema v1 has no song sequence object and rejects additional seq properties. The recommended first implementation is a companion song-arrangement document referencing the patch stable ID.


## Latest CI after three arrangement-map additions — run 83

The latest PR head including the WHIP IT, SWEET DREAMS and TAKE ON ME arrangement maps and their candidate provenance updates passed GitHub Actions run 83:
- Commit: 4754d54ba7d46a1690e8d1efde865c8f87cf6045
- Run: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53251386603
- Candidate validation: 33 valid, 0 invalid.
- Candidate regression checks: 33 passed.
- WebPlayer transport: 9 tests passed.
- Native host preflight: passed with cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0.
- EXT1/EXT2 960 CV renderer tests and combined-route test passed.
- Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_83_2027-01-02.txt.

This confirms the new source/provenance metadata preserves candidate contract validity. It does not mean the three song arrangements are complete; their Patterns 2–16 remain unfilled pending exact note/part verification.


## Latest full arrangement map validation — run 85

After integrating the three arrangement maps and their candidate provenance:
- GitHub Actions run 85: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53251536866
- Tested commit: 33f56a3b1a64c19101ee665e1e5a2d912be00862
- Candidate validation: 33 valid, 0 invalid.
- Candidate regression checks: 33 passed.
- WebPlayer transport: 9 tests passed.
- Native host preflight: passed with cc 15.2.0.
- 960 EXT1/EXT2 individual and combined renderer-effect tests passed.
- Complete output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_85_2027-01-02.txt.

The three song maps remain source/structure work, not complete note-level arrangements. No Patterns 2–16 were populated speculatively.
