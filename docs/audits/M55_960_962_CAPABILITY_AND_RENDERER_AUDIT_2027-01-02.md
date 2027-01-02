# M55 960/962 capability and renderer audit — 2027-01-02

Status: source audit and implementation boundary; no new 960/962 routes implemented
Audited branch: feat/m55-song-arrangement-expansion-2027-01-02
Audited source head: dcbb9b6fe8d81de373941ddeaa30dce201a76d4d

## Executive finding

The current WebPlayer contains a distinct 960-style sequencer mode and 962-style row chaining. It is not the same mechanism as the existing 16-pattern FM-1 sequencer, and it is not a song arranger.

The current WebPlayer 960 transport exposes:
- Row 1 as the pitch/note lane that triggers the engine.
- Row 2 as external CV output 1.
- Row 3 as external CV output 2.
- An optional row-3 timing control.
- 962-style chaining that serially switches the pitch source through 1, 2 or 3 rows, giving 8, 16 or 24 pitch stages.

This gives the 960 two additional synchronized CV lanes that can, in principle, modulate other destinations while row 1 supplies the note/gate. The C engine's cable-compatibility and renderer code accept EXT1/EXT2 CV into VCO 1V/oct destinations. However, the exact renderer effect of these 960-generated CV routes has not yet been demonstrated with the required baseline/candidate/removal tests.

## Exact source evidence

### Contract

- shared/contracts/moog-960.schema.json defines the M55 960 model under urn:m55:moog-960:v1.
- It stores three rows of eight voltage stages, stage normal/skip/stop states, voltage ranges, chain selection, clock, gate, root note and row-3 timing option.
- The schema itself records that cross-runtime conformance is pending. A schema-valid s960 object is not proof of matching WebPlayer and firmware behaviour.

### WebPlayer transport

In web/transport.js, fire960():
- Uses the selected 960 row as the pitch CV source.
- Converts row 1/2/3 voltage to a MIDI note relative to the configured root.
- Sends row-2 and row-3 values to the engine as external CV outputs.
- Applies row-3 timing scaling when the timing option is enabled.
- Uses chain values 1, 2 or 3 to switch the pitch lane through 8, 16 or 24 stages.

The 962-style chain is therefore a sequential row switch/length extension. It does not automatically chain the 16 FM-1 pattern slots into a song.

### Patch cable mapping

In web/model.js:
- S960.CV2 maps to M55 source EXT1.
- S960.CV3 maps to M55 source EXT2.

In engine-c/m55_dsp.h and engine-c/m55_dsp.c on this exact branch:
- EXT1 and EXT2 are valid modulation sources.
- CV compatibility permits EXT1/EXT2 to VCO1_1V_OCT, VCO2_1V_OCT, VCO3_1V_OCT, VCF_CUTOFF and VCA_GAIN.
- The renderer reads engine external CV values and accumulates them into the corresponding oscillator CV terms.
- m55_engine_render_f32 outputs a mono buffer.

This is evidence of compatibility and an implemented renderer path, not yet positive effect evidence for any exact S960 tuple.

## What this means for song reconstruction

The current FM-1 16-pattern sequencer remains the main note-pattern system. It stores 16 patterns of 16 steps, but the contract has no song-order/chain object. Automatic 16-pattern song playback remains a modern software extension and is not an original 960/962 feature.

The 960/962 mode can complement that sequencer with three synchronized CV rows and a 962-style 8/16/24-stage pitch chain. It should be exposed as a distinct historical sequencer feature, not silently substituted for the FM-1 pattern sequencer.

The current WebPlayer's seq.kind selects the sequencer mode. Simultaneous operation of the FM-1 16-pattern sequencer and 960 mode has not been demonstrated. Firmware parity and physical FM-1 support are not verified.

## Potential use case: Sweet Dreams

The source analysis for Sweet Dreams identifies two distinct riffs, hard-panned left and right:
- Right-hand pitch-class line: C C C C, E-flat E-flat, C C, A-flat A-flat A-flat, C, G G G, C.
- Left-hand pitch-class line: C C C C C, A-flat A-flat A-flat, G G, B-flat B-flat.

The current owner-supplied 16-step pattern represents only one line and differs at the end of the phrase. The original stereo separation cannot be reproduced by the current mono C renderer. A possible M55 approximation is:
- 960 row 1 supplies the primary riff pitch and gate.
- 960 CV2 / EXT1 drives a second oscillator's 1V/oct input.
- 960 CV3 / EXT2 drives a third oscillator's 1V/oct input or a documented filter/VCA modulation destination.

This is only a design hypothesis. It must not be used in a candidate patch until the exact routes pass renderer-effect tests and removal tests. A 960 row is a voltage lane, not automatically a second MIDI note lane; the oscillator pitch mapping and shared gate behaviour must be tested.

## Required renderer evidence before use

Test each exact route independently:
- S960.CV2 -> EXT1 -> VCO2_1V_OCT, CV, enabled, amount 1.0.
- S960.CV3 -> EXT2 -> VCO3_1V_OCT, CV, enabled, amount 1.0.

For each route:
- Render a baseline patch with the route absent.
- Render a candidate with exactly that route and a deterministic non-constant 960 CV row.
- Demonstrate the intended oscillator pitch changes and unrelated oscillators/filter/VCA remain within documented tolerance.
- Remove the route and demonstrate return to baseline.
- Test the two routes together and confirm stable polyphony, no unintended pitch jumps and deterministic timing.
- Verify JS/C parity and the exact target firmware implementation separately.

Do not infer route effect from m55_cable_compatible() alone.

## Open items

- Cross-runtime conformance for urn:m55:moog-960:v1.
- Exact renderer-effect tests for EXT1/EXT2 to VCO pitch.
- Confirmation that the physical FM-1 firmware implements the same 960 CV outputs and routing.
- Confirmation of how 960 mode interacts with the current 16-pattern sequencer and transport mode selection.
- A separate, versioned song-order contract for modern automatic 16-pattern song playback.
- Mono output limitation for original stereo-separated song parts.

No DSP code, route tuple, firmware or patch data was changed as part of this audit.
 

## Additional source-boundary note

The current branch's native destination enum has eight destinations and does not include VCO1_PWM, VCO2_PWM or VCO3_PWM. A route such as LFO CV to VCO PWM found on the separate PR #225 route-coverage branch must not be copied into this branch. Fixed PUL/square output is available; dynamic PWM modulation is not currently routable in this source baseline.

For multi-part song patches, the compatible EXT1/EXT2 CV-to-VCO1/2/3_1V_OCT tuples are promising because the 960 emits two synchronized external CV lanes alongside its row-1 pitch/gate. They remain unaccepted until exact renderer-effect, cable-removal and combined-route stability tests are recorded.


## Renderer-effect and WebPlayer transport evidence — run 80

Exact C renderer-effect tests were added in engine-c/test_m55_960_cv_routes.c and run through tools/m55_patch_preflight.sh:

- EXT1 CV -> VCO2_1V_OCT, amount 1.0, enabled: baseline 442.0 Hz; CV 0.5 produced 624.0 Hz; cable removal returned to 442.0 Hz. A VCO1-only negative control remained at 442.0 Hz.
- EXT2 CV -> VCO3_1V_OCT, amount 1.0, enabled: baseline 442.0 Hz; CV 0.5 produced 624.0 Hz; cable removal returned to 442.0 Hz. A VCO1-only negative control remained at 442.0 Hz.
- Combined EXT1 -> VCO2 and EXT2 -> VCO3: with CV 0.25 and 0.5, the mono output contained simultaneous 523.3 Hz and 622.3 Hz components; peak 0.332, no clipping.

The WebPlayer transport regression also passed 9 tests on the same workflow run, including:
- Row 1 pitch output and row 2/row 3 external CV.
- SKIP and STOP stage semantics.
- Row-3 timing control.
- 962-style 24-stage chain through rows 1, 2 and 3.

Evidence commit: 2e34027c75a639bb4e1eb99a61e87605540c38c3
GitHub Actions run 80: https://github.com/d5vnphr62h-lang/moog55/actions/runs/53250415811
Complete native preflight output: docs/test-results/M55_PATCH_PREFLIGHT_RUN_80_2027-01-02.txt

## Updated capability conclusion

The exact EXT1/EXT2-to-oscillator-pitch routes now have positive renderer-effect evidence on this C engine baseline. Combined operation is stable in the host test. The WebPlayer transport separately confirms the 960 row outputs and 962 chain behaviour.

This is not yet a full end-to-end hardware result:
- The C test drives engine.ext[] directly; the WebPlayer transport test checks the row-to-external-CV mapping separately. A unified WebPlayer/C-engine/firmware trace has not been run.
- 960 CV2/CV3 are eight-stage lanes indexed by column and repeat every eight stages. The 962 chain extends the pitch lane to 16 or 24 stages; it does not extend CV2/CV3 to independent 16/24-stage note lanes.
- The current seq.kind selects the 16-pattern sequencer or 960 mode; simultaneous operation has not been demonstrated.
- The mono renderer cannot reproduce the original hard-panned stereo separation.
- The Sweet Dreams left-hand riff has twelve source-note events. The current eight-stage CV lane is not sufficient to encode that line as a unique 12-step simultaneous pitch lane without additional design work.

Therefore the two CV routes are now usable, tested modulation paths, but they do not by themselves solve full multi-lane song sequencing. Do not describe the current 960/962 implementation as a three-track MIDI sequencer or DAW.
