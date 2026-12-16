# M55 Pocket — Gemini handoff: what a working Moog Modular System 55 means

**Purpose:** This is the acceptance brief for every AI collaborator. Do not interpret “Moog 55” as three oscillators, one filter, one ADSR, one VCA and a patchbay illustration. The goal is a playable, patchable, multi-module reconstruction of the Moog Modular System 55, operated through the M-VAVE FM-1.

## 1. Reference system: the original Moog System 55

The System 55 is a modular instrument assembled from distinct physical modules. It is not a fixed subtractive-synth signal chain. The player chooses modules, makes patch-cable connections between their jacks, and uses audio, control voltage and trigger/gate signals to build a signal/control network.

For the original Moog System 55 reference, the well-documented module family includes:

| Module | Reference quantity / role | What the emulation must do |
|---|---:|---|
| 921 | 1 standalone VCO | Audio-rate or sub-audio oscillator; sine, triangle, saw and rectangular outputs; frequency and pulse-width control |
| 921A | 2 oscillator drivers | Shared frequency and rectangular-width control buses for associated 921B oscillator banks |
| 921B | 6 banked VCOs | Independent oscillator instances driven by the 921A architecture; multiple waveform outputs; AC and DC/linear FM behavior |
| 903A | 1 random signal generator | White and pink noise / random source usable as audio and modulation |
| 904A | 1 voltage-controlled low-pass filter | Four-pole / 24 dB-per-octave low-pass behavior, 1 V/oct cutoff CV, regeneration/resonance |
| 904B | 1 voltage-controlled high-pass filter | High-pass behavior with voltage-controlled cutoff and documented slope |
| 914 | 1 fixed filter bank | Multiple fixed passbands plus high/low sections; summed spectral shaping |
| 902 | 5 voltage-controlled amplifiers | Five independently patchable amplifier instances, linear/exponential response and CV gain control |
| 911 | 5 envelope generators | Five independently triggerable contour generators; T1, T2, Esus and T3 behavior, not a generic ADSR substitute |
| 911A | 1 dual trigger delay | Two delay channels with independent, parallel and series coupling modes |
| 960 | 1 sequential controller | Three rows of eight stages, CV outputs, stage modes, clocking and trigger behavior |
| 961 | 1 interface | Converts external keyboard/trigger conventions to the system's S-trigger / gate domain |
| 962 | 1 sequential switch | Switches/routs stage signals and triggers in coordination with sequencer operation |
| 951 | keyboard controller | Keyboard pitch and trigger/gate control source |
| 992 | control-voltage panel | CV routing / control utility |
| 993 | trigger and envelope voltages panel | Trigger and envelope control utilities |
| 994 | dual multiples panel | Signal fan-out: one input distributed to multiple outputs |
| 995 | attenuator panel | Attenuate / scale control signals; attenuation must affect the signal, not just the drawing |
| Console panels / mixers | configuration dependent | Audio mixing and system utility, including CP3-family mixer functions |

**Crucial multiplicity:** there are five 911 envelope generators and five 902 VCAs in the original reference configuration. They are separate instances with independent state. One shared envelope object renamed five times is not an implementation. The 921A/921B architecture also matters: six 921B oscillators are not merely six labels for three hard-coded oscillators.

Sources for the original inventory and function:
- Bob Moog Foundation, 1974 *Synthesizer 55* brochure: https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf
- Sound On Sound, historical System 55 module listing: https://www.soundonsound.com/people/dr-robert-his-modular-moogs
- Module restoration/reference pages: https://www.modularsynthesis.com/moog/system55/moog_system55.htm

The exact number and arrangement of panels can vary across original rack configurations and later reissues. Preserve provenance and do not silently combine different product generations.

## 2. Original Moog vs later Behringer System 55

The later Behringer System 55 bundle is a related but distinct configuration. Its published inventory includes additional/rearranged modules such as 923 Filters and Noise Sources, CP35 Attenuator/Voltage Source/Multiple and CM1A MIDI interface, and uses multiple CP3A panels. These must be labelled as later System 55 bundle modules or modern additions, not retroactively presented as original 1974 Moog modules.

Behringer Quick Start Guide: https://mediadl.musictribe.com/media/PLM/data/docs/P0ESS/SYSTEM-55_QSG_EN-2.pdf

## 3. What “working” means

A working reconstruction must satisfy all of the following:

1. **Real modular graph.** A patch is a graph of module *instances* and typed jack-to-jack edges. The graph is not a fixed internal signal chain with decorative cables.
2. **Real modulation.** Audio, CV, gate and trigger connections change DSP behavior. 1 V/oct pitch CV, linear FM, exponential FM, PWM, oscillator sync, filter cutoff CV, VCA gain CV, envelope triggering and sequencer CV must have defined units and semantics.
3. **Independent instances.** Each 911, 902, oscillator, filter, attenuator and utility has its own parameters and runtime state. A change to EG-2 must not alter EG-1.
4. **Fan-out and multiples.** One source can drive multiple destinations. A 994 multiple duplicates a signal; it is not an audio effect and must not invent modulation.
5. **Attenuation and inversion.** A 995 scales the connected signal. Attenuverter behavior may be offered as a clearly labelled modern extension; do not mislabel it as a historical feature unless the reference confirms it.
6. **Trigger semantics.** Gate, trigger and S-trigger are not interchangeable. The 961 conversion role and 911/911A trigger behavior must be represented.
7. **Sequencing.** The 960 is a real sequential controller with three rows/eight stages, stage skip/stop behavior, row outputs and clock/trigger relationships. A generic 8-step arpeggiator is not the 960.
8. **Audible patching.** Adding, changing or removing a cable changes the sound/control signal. A visible cable with no DSP effect is a defect.
9. **Patch persistence.** Save/load must preserve module instances, parameters, edges and sequencing state, with schema versioning and migrations.
10. **Truthful fidelity labels.** Exact historical behavior, measured/reconstructed approximations and modern conveniences must be visibly distinguished.

## 4. Minimum module and modulation coverage

The minimum credible module library is not limited to the currently implemented 15 LCD nodes. It must grow to cover the inventory above, including the repeated modules.

### Sources
- 921 / 921A + 921B oscillator bank architecture
- 903A noise/random source
- 911 ×5 independent contour generators
- 960 sequencer CV and trigger outputs
- keyboard pitch and trigger/gate
- later/modern optional LFO, sample-and-hold, random and MIDI expression sources, explicitly labelled

### Processors and destinations
- 904A low-pass, 904B high-pass, 914 fixed filter bank
- 902 ×5 independent VCAs
- CP3A mixer family
- 995 attenuator(s)
- 994 dual multiples
- 992 / 993 CV and trigger utilities
- 911A dual trigger delay
- 962 sequential switch

### Required routings to demonstrate
- 921B audio → CP3A mixer → 904A → 902 → output
- 911-1 CV → 904A cutoff; 911-2 CV → 902 gain
- 921 oscillator → another oscillator's FM input
- 921 / LFO → PWM input
- 903A noise → audio mixer and, separately, a modulation destination
- 960 row CV → oscillator pitch, filter cutoff or attenuator input
- 960 trigger → 911A → independently delayed 911 triggers
- one LFO/EG/960 CV output → 994 multiple → two or more destinations
- CV through 995 → destination with a measurable reduced depth

## 5. Required software architecture

Do not keep extending the current fixed `SRC` / `DST` enums as if every module were a special case. Move to a versioned canonical graph:

- `moduleTypes`: type ID, provenance, jack definitions, parameter schema and DSP factory.
- `instances`: stable instance ID, type ID, per-instance parameters and UI position.
- `edges`: stable edge ID, source instance/port, destination instance/port, signal type, amount/attenuation and enabled state.
- `runtime`: independent oscillator/filter/EG/VCA/utility state per instance, allocated before audio processing.
- `compiler`: validates types and units, expands 994 fan-out, applies 995 gain, builds an execution plan and reports unsupported/feedback paths.
- `renderer`: derives LCD rack, focused module and cable display from the exact same graph.
- `serialization`: versioned patch format and migrations.
- The browser AudioWorklet and portable C engine must implement the same graph semantics and pass shared conformance tests.

Real-time DSP constraints: no blocking locks, I/O or unbounded allocation in the audio callback. Graph edits should be compiled off-thread and swapped safely at a block boundary. Define bounded feedback behavior and reject unstable or unsupported loops.

## 6. FM-1 interface constraints

The user requires the recognisable M-VAVE FM-1 layout:
- landscape interface, logical 240×240 LCD target;
- exactly 27 keys, F3–G5;
- eight encoders and physical FM-1 button set;
- compact display, no desktop-style rack UI replacing the FM-1;
- internal memory only, no SD card slot;
- SELECT / ALGORITHM / KNOB controls navigate and edit focused module/edge pages;
- HOME gives a rack overview; a focused view exposes module jacks and parameter pages;
- the screen must show real instance IDs when modules repeat (e.g. EG-1…EG-5, VCA-1…VCA-5).

The small LCD is a navigation/display constraint, not a reason to omit modules from the underlying graph. The webplayer may provide a larger diagnostic view, but it must use the same canonical graph and sound engine.

## 7. Current implementation — do not overstate it

At the time this handoff was written, the browser model in `web/model.js` still has a fixed 15-node module list and fixed source/destination maps. It exposes three software VCOs, one 903A-like noise source, one CP3A-style mixer, one 921-like LFO, one 904A-like filter, one 911* ADSR approximation, one 902-like VCA, a simplified 960 mode, modern ARP/FX and output.

Known gaps:
- one envelope object, not five independent 911 instances;
- one VCA path, not five independent 902 instances;
- no genuine 921A driver / six-oscillator 921B bank model;
- no 904B / 914 / 911A / 961 / 962 / 992 / 993 / 994 / 995 full implementation;
- current fixed patch cable capacity / endpoint maps are not a general module graph;
- current 911* ADSR is not the original T1/T2/Esus/T3 contour;
- current 960 mode is simplified;
- modern ARP, delay, reverb, drive and FM-1 sequencer are not original System 55 modules.

Do not claim these gaps are solved because a module name appears on the LCD or in a proposal.

## 8. Collaboration request and acceptance gate

Before writing code, the collaborator must:
1. Read this document and the current repository source, not only README.
2. State which modules and instance counts are implemented in DSP today.
3. Propose a versioned module graph and migration plan.
4. Identify which module DSP is exact, reconstructed or still planned.
5. Add tests proving independent instance state and real modulation paths.
6. Work on the existing branch / PR; do not overwrite or replace the current implementation.
7. Report exact files, commits, tests and remaining limitations.

**Definition of done:** A user can create a patch using multiple independent 911s and 902s, oscillator banks, filters, attenuators and multiples; patch cables change the actual audio/CV/trigger graph; the patch persists; and the FM-1 UI can navigate and edit the same graph. A pretty rack drawing or a single-voice subtractive synth is not a Modular 55 reconstruction.
