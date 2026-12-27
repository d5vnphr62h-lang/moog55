# M55 architecture hypothesis: parallel sound paths (System 55 / 951)

**Recorded:** 2026-12-27  
**Status:** Working hypothesis for research; not an approved implementation requirement.  
**Scope:** Moog Modeler 55 only. Keep separate from FM1UNE and Roland S-760 × FM-1.

## Hypothesis

The next M55 architecture study should not assume that conventional multi-note polyphony is the primary way to reproduce the original Moog System 55 character.

A historically closer and potentially more useful model may be **parallel sound paths with independently shaped articulation**:

- One played key supplies a pitch-control voltage and a keyboard trigger.
- The trigger can be distributed to several envelope generators.
- Each envelope can control a separate VCA and/or another modulation destination.
- Separate oscillator groups and signal paths can therefore contribute distinct, dynamically shaped layers to one composite note.
- The paths are mixed at the output.

This is not conventional polyphony. In the baseline model, the parallel paths share the same played pitch and note event, while their timbre, amplitude contour, modulation and audio routing can differ.

## Historical evidence

### 951 Keyboard Controller

The contemporary Moog catalogue describes the 951 as producing a switch trigger and one of 61 discrete voltage levels when a key is depressed. It describes scale, range and portamento adjustment. The catalogue explicitly distinguishes the 951 from the 950 by noting that the 951 does not include the 950's connections for adding a 950B scale programmer.

A restoration reference describes the 951 as a single-note CV keyboard. Taken together, these sources support treating the 951 as one selected pitch-CV source, not as a multi-output polyphonic key scanner.

### Trigger fan-out and parallel envelopes

The 1974 System 55 brochure describes the 993 Trigger and Envelope Voltages panel as routing **two trigger signals** to any or all of the envelope generators to its right, and connecting those envelope-generator outputs to associated amplifier control inputs. The brochure separately states that the 951 keyboard supplies a different voltage level for each key depressed and is commonly used to control the pitch of one or more oscillators.

The 1973 Moog catalogue describes the 951 itself as producing a switch trigger and one of 61 discrete voltage levels when a key is depressed. The 993's two routed trigger signals must therefore not be mistaken for two independent keyboard pitch channels or two-note polyphony. They are trigger-routing resources in the console's control architecture.

This is direct evidence that controller triggers can initiate multiple envelope generators, whose outputs can control associated VCA paths and other destinations. The exact source and operational relationship of both 993 trigger buses should be confirmed from the 993 schematic and the full console wiring before modelling them digitally.

A restoration reference for the 993 gives a more specific practical topology: two controller S-trigger inputs feed the 911A dual trigger delay, then three independently switchable trigger branches feed left, centre and right 911 generators; three corresponding switches connect those envelope outputs to three 902 VCAs. The three branches can be active simultaneously. This is a **three-path normalled routing block**, not proof that the 993 directly routes all five 911/902 pairs in the System 55 complement. The remaining modules can be patched separately. This detailed description is secondary restoration evidence and still needs comparison with the actual 993 wiring and cabinet configuration.

### Optional two-note control: Model 952

The original 951 remains the standard single-note controller in the 1974 System 55 brochure. However, that same brochure lists an additional 951 **or 952** as optional equipment. The System 35/55 service manual identifies the 952 as a **Two Note Keyboard** and includes its circuit schematic and test procedure.

The 952 schematic exposes two independent pitch outputs (PITCH 1 and PITCH 2) and two trigger outputs (TRIG. 1 and TRIG. 2), with separate scale/range/portamento circuits. The service procedure tests TRIG. 1 as active when any key is held and TRIG. 2 as active when two keys are held. This is strong primary evidence that a contemporary System 55 could be configured for **duophonic keyboard control** using the optional 952. The exact low/high note-priority and transition behaviour should be traced from the complete schematic and measured service procedure before specifying an allocator.

The later Moog 953 also provides two pitch-CV and two trigger outputs for System 55/35, but it is a later controller. It corroborates the dual-channel use case; it is not the source of the original 952 capability.

### System 55 module resources

The documented standard System 55 complement includes:

- Five 911 ADSR envelope generators.
- Five 902 voltage-controlled amplifiers.
- Six 921B VCOs, two 921A drivers and one standalone 921 VCO.
- One 904A low-pass VCF and one 904B high-pass VCF.

The module count makes several independently shaped audio/amplitude paths plausible. It does **not** prove five complete, independently filtered, independently pitched voices: there are fewer filter modules than VCAs/envelopes, and the 951 does not supply independent pitch CVs for each held key.

## Terminology for this investigation

Keep these concepts separate:

1. **Oscillator layering:** multiple oscillators contribute to one note.
2. **Parallel sound paths:** distinct oscillator/audio paths have their own envelope/VCA and potentially different processing before being mixed.
3. **Polyphony:** multiple notes retain independent pitch and articulation simultaneously.
4. **Duophony:** two note-priority pitch channels and their corresponding triggers. The optional 952 is documented in the contemporary System 55 service manual; the standard 951 is not duophonic. Keep the later 953 controller distinct.

For M55 research, use *parallel sound path* or *layer* rather than *voice* when describing same-note paths. Reserve *voice* for an independently allocated note with its own pitch and note lifecycle.

## Proposed digital model to investigate

A possible M55 representation is a bounded set of parallel paths, each with:

- an oscillator group or selectable source mix;
- its own envelope state and trigger/retrigger policy;
- its own VCA/gain contour;
- optional path-specific modulation;
- optional filter/processing assignment, subject to the actual DSP and memory budget;
- a defined contribution to the shared output mixer.

With the standard 951, a key event would fan out to the enabled paths and the paths would normally share the selected pitch CV; each path could have distinct envelope times, gain, oscillator balance and processing. With an optional two-note controller such as the 952, the model may also need two independent pitch/trigger groups, each assignable to one or more sound paths. The architecture should permit one path to be active or several paths to be layered, without assuming that three envelope/VCA branches imply three independent keyboard pitches.

This is a research model, not a decision to implement five paths. The original module counts are evidence of possible patch structures, not a specification for a fixed number of digital paths.

## Constraints and open questions

- Confirm the exact 951 single-note trigger/CV behaviour from primary schematics and service documentation, including note priority and key release behaviour.
- Trace the 952 two-note schematic and service procedure to establish which held note drives PITCH 1/PITCH 2, how TRIG. 1/TRIG. 2 behave on note-on and note-off, and what happens with three or more held keys.
- Inspect the System 55 **993 Trigger and Envelope Voltages** panel and the cabinet wiring; trace both controller S-trigger inputs through the 911A delay to the three switchable 911 branches and their corresponding 902 VCAs. Do not substitute the Console Panel 4A schematic from a different system configuration.
- Establish whether the standard five 911 / five 902 complement could be patched into five simultaneous amplitude paths in the standard cabinet, and identify practical limitations from mixers, filters and oscillator-driver distribution.
- Distinguish simultaneous parallel paths from the 960 sequencer's multiple simultaneous control-voltage contours; those are not equivalent to independent keyboard notes.
- For the digital M55, measure the incremental CPU and persistent state cost of each path. Do not assume the existing eight-voice polyphonic engine's resource profile transfers directly.
- Keep conventional polyphony as a separate optional capability. Do not enable it, remove it, or change preset behaviour on the basis of this hypothesis alone.

## Relationship to current M55 firmware

The current candidate has an eight-voice-capable DSP engine, but the firmware preset-loading path forces mono. That existing implementation is a separate capability and does not invalidate this historical investigation.

The immediate work is documentation, source inspection and resource modelling only. No DSP, firmware, preset, UI or licensing change is authorized by this note.

## Sources

- Moog Music, *The Synthesizer 55* (1974 brochure), especially the System 55 description and Control Signals / Console Panel 4A explanation: https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf
- Moog Music catalogue, *950 and 951 Keyboard Controller* (describes the 951 switch trigger and 61 discrete voltage levels): https://www.vintagesynth.com/sites/default/files/2017-05/moog_cat_73.pdf
- Moog Music, *System 35 and System 55 Technical Service Manual*, Figure 29 and Model 952 test procedure (two-note keyboard, PITCH 1/PITCH 2 and TRIG. 1/TRIG. 2): https://synthfool.com/docs/Moog/modular/Moog_Modular_System_Service_Manual.pdf
- ModularSynthesis, *951 Keyboard* (describes it as a single-note CV keyboard): https://www.modularsynthesis.com/moog/951_keyboard/951.htm
- ModularSynthesis, *993 Trigger and Envelope Voltages* (restoration description of the two controller S-trigger inputs, 911A delay and three switchable 911/902 paths): https://www.modularsynthesis.com/moog/993/993.htm
- Moog 953 Duophonic Keyboard Quick Start (later System 35/55-compatible two-CV/two-trigger option; distinguish from original 951): https://www.bax-shop.nl/downloads/products/9000-0058-2865/moog_953_quickstart.pdf
- Sound On Sound, *Dr Robert & His Modular Moogs* (System 55 module complement): https://www.soundonsound.com/people/dr-robert-his-modular-moogs
- Moog Music, *953 Duophonic Keyboard Quick Start* (reference only; later duophonic controller, not evidence for 951 behaviour): https://api.moogmusic.com/sites/default/files/2018-09/953_quickstart_10_27%5B1%5D.pdf

## Evidence classification

- **Documented:** the standard 951's single selected CV plus switch-trigger description; the optional 952's two-note keyboard circuit with two pitch outputs and two trigger outputs; the 993 trigger-routing panel; five 911s and five 902s in the standard System 55 complement.
- **Secondary restoration evidence:** the 993's two S-trigger inputs can be routed through its 911A delay and three independently switchable 911/902 paths.
- **Primary service-manual evidence:** the optional 952 has two pitch and two trigger outputs; the service procedure verifies that the second trigger becomes active when a second key is held.
- **Strong architectural inference:** multiple same-note paths with independent envelopes/VCAs can be patched in parallel.
- **Not established:** a fixed number of complete parallel paths in every System 55 patch; five fully independent paths each with a dedicated filter; independent multi-note keyboard polyphony from the 951.
- **Decision status:** hypothesis retained for further investigation; no implementation approved.
