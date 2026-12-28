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


## Design direction A — duophonic control and parallel sound paths

**Design status:** Architecture proposal v0.1; research/design only. No DSP or firmware implementation is authorized by this section.

### Explicit hold: conventional eight-voice polyphony

The existing eight-voice engine is placed on **HOLD** as a product direction:

- Do not extend, enable, tune or optimize eight-note polyphony as part of this work.
- Do not make eight voices the preset, UI, MIDI or firmware acceptance target.
- Preserve the existing implementation and tests unchanged for now; do not delete, refactor or silently repurpose them.
- Treat the eight-voice engine as dormant/legacy capability pending a separate owner decision.
- Do not let its current voice allocator dictate the new two-channel architecture.

This is a scope hold, not a claim that the existing code has been removed or that all eight-voice code is necessarily unreachable.

### Architectural entities

Keep three layers explicit and independently testable:

1. **Note channels (2):** two independently tracked pitch/trigger lifecycles, corresponding conceptually to the 952's PITCH 1/PITCH 2 and TRIG. 1/TRIG. 2. Each channel owns its current key identity, pitch value, gate/trigger state, and note transition history. The exact 952 low/high priority and reassignment rules remain unresolved; do not hard-code them until schematic tracing is complete.
2. **Sound paths (bounded, count not yet frozen):** parallel audio chains. A path owns its oscillator/source assignment, envelope state, VCA contour, optional modulation/filter routing, and mixer contribution. Multiple paths may follow one note channel, and a path's trigger source is routed explicitly.
3. **Trigger-routing network:** routes either or both note-channel triggers through optional delay/coupling behaviour to selected envelope paths. Model the 993's routing as a graph/matrix, not as an assumption that one note equals one path or that three paths equal three notes.

A sound path is not a note channel. A note channel is not an oscillator. A VCA/envelope branch is not automatically a polyphonic voice.

### Operating modes to model

- **951-compatible mono:** one active note channel; its pitch and trigger may drive one or more enabled sound paths. Parallel paths can have different envelopes and gains while articulating the same note.
- **952-compatible duo:** two active note channels with independent pitch and trigger lifecycles. Each path declares which trigger source(s) can initiate it; its pitch source is independently assignable. A path may be assigned to channel 1, channel 2, or a deliberate shared/layered configuration where musically valid.
- **Layered duo:** both note channels are active while one or more sound paths are layered per channel. This must not collapse their pitch state into a shared global pitch.
- **Trigger-delay variants:** optional 911A-inspired delay/coupling is applied in the trigger-routing layer, not embedded in the note allocator or envelope implementation.

The first two modes are the compatibility baseline. Layered duo and delay variants are subsequent acceptance stages, not assumed to be available merely because the data model can represent them.

### Proposed signal/control flow

`Key/MIDI input → key-state tracker → two-channel note-priority allocator → pitch/trigger channel state → trigger-routing graph → per-path envelope/VCA → path audio sources and processing → shared mixer/output`

Pitch routing is explicit alongside the trigger flow:

`Note channel 1/2 pitch → assigned oscillator group(s) and pitch destinations`

The audio path must remain independent of note allocation: changing a note channel's key assignment must not overwrite another channel's pitch, envelope, or release lifecycle.

### Initial design invariants

- At most two independently allocated keyboard notes in the duophonic mode.
- Each note channel has independent pitch, trigger/gate, held-key identity, and release/retrigger state.
- A Note Off only affects the channel that owns that key; it must never release the other channel by scanning or clearing a shared global note state.
- Reassignment after Note Off follows an explicitly specified priority policy; it must not be inferred from array order.
- Every sound path has exactly one well-defined pitch source at a time. If pitch summing or cross-modulation is later supported, it is a separate modulation feature, not implicit allocator behaviour.
- Trigger routing is many-to-many but bounded; invalid routes and cycles are rejected or explicitly defined.
- Envelope state belongs to a sound path (or a deliberately shared envelope object), not to a note-channel slot by accident.
- Path enable/disable and route changes must define what happens to currently sounding notes; no stuck gates, orphaned release tails, or abrupt unintended retriggers.
- The audio render path performs no dynamic allocation. All note, path, routing and envelope storage is bounded and allocated during initialization.
- Mono compatibility is a deliberate mode, not a side effect of setting a global polyphony boolean.
- No eight-note allocator behaviour is part of the v0.1 acceptance contract.

### Decisions deliberately left open

- Exact 952 key-priority algorithm: which physical note drives PITCH 1 and PITCH 2, how channels are promoted/demoted when a key is released, and what happens with three or more held keys.
- Whether a second note retriggers both channels, only the newly occupied channel, or follows a controller-specific legato rule.
- Whether the 993's two trigger inputs map directly to the two 952 outputs in every cabinet configuration, and how the 911A coupling mode affects the three normalled envelope branches.
- Initial number of digital sound paths. The 993 restoration description supports a three-branch normalled block; the System 55 has five 911/902 modules overall. Neither fact alone mandates a fixed digital path count.
- Whether path-specific filters are available per branch or shared through a routing/mixer topology.
- MIDI velocity, channel assignment and external controller behaviour beyond the documented CV/S-trigger model. These may be useful digital extensions but must be labelled as such.

### Design and verification sequence

1. **Historical controller contract:** finish tracing the 952 schematic and service procedure; specify key priority, pitch channel mapping, trigger transitions and multi-key edge cases.
2. **951 baseline contract:** define one-note behaviour and demonstrate that one note can drive multiple independently shaped paths without creating additional note identities.
3. **Two-channel note model:** specify and test two independent key identities, pitch values, trigger lifecycles, Note Off ownership, reassignment, legato and retrigger behaviour.
4. **Path/trigger graph:** model the 993's two trigger sources, 911A delay/coupling and three documented normalled branches; keep the graph bounded and configurable.
5. **Audio-path integration:** connect independent oscillator groups, per-path envelopes/VCAs and mixer contributions; verify no channel bleed or unintended shared state.
6. **Resource and real-time audit:** measure CPU, RAM and worst-case render cost on the actual target before choosing final path limits. No allocations in the render thread.
7. **Preset migration and UI mapping:** only after the control contract is stable, define how existing M55 presets map to mono/parallel paths and how duophonic assignments are exposed.

### Acceptance boundary for the next design review

The next review should deliver a written 952 key-priority/state-transition table, a two-channel state diagram, a trigger-routing matrix for the 993-inspired paths, and a bounded memory/CPU estimate. It should not deliver a firmware patch or activate the eight-voice engine.



## 952 priority investigation — evidence correction (2026-12-27)

This section supersedes any assumption elsewhere in this note that the original 952 has already been shown to implement lowest-note/highest-note priority.

### What the primary service procedure actually establishes

The System 35/55 Technical Service Manual, Model 952 test procedure (Figure 29 schematic reference), establishes:

- The 952 exposes separate PITCH 1 and PITCH 2 outputs and separate TRIG. 1 and TRIG. 2 outputs.
- PITCH 1 has its own RANGE 1, SCALE 1 and SCALE 1 COMP adjustments; PITCH 2 has its own RANGE 2, SCALE 2 and SCALE 2 COMP adjustments.
- Each pitch output is calibrated at middle C, then checked using the keyboard's HI C and LO C test keys.
- TRIG. 1 is inactive at rest and becomes active when any key is depressed.
- TRIG. 2 is inactive at rest; one key does not activate it; pressing two keys activates it.
- Both pitch channels have separate glide switches and portamento controls.

**Interpretation caution:** “HI C” and “LO C” in the service procedure are calibration keys at the high and low ends of the keyboard. They are not evidence that the two pitch outputs select the highest and lowest simultaneously held notes. The procedure checks the range/scale of each output using those keys; it does not document multi-key pitch assignment or release priority.

### What remains unproven

The service procedure does not specify:

- whether PITCH 1 tracks the first, lowest, highest, or otherwise selected held key;
- whether PITCH 2 tracks the second key by order, pitch rank, a keyboard contact group, or another analog priority rule;
- what happens when a third, fourth or fifth key is pressed;
- which channel changes when a middle or extreme key is released;
- whether a released channel is refilled from a still-held key, and in what order;
- whether TRIG. 1/2 are edge-triggered, level-held, or retriggered on particular multi-key transitions beyond their stated activation thresholds.

The schematic's parts and connector labels alone are insufficient to claim these behaviours without tracing the keyboard contact wiring and analog selection stages.

### Later 953 is corroboration, not proof of 952 behaviour

Moog's official 953 Quick Start Guide explicitly documents lowest-note CV on one controller output and highest-note CV on the other; with one note held, both outputs carry the same pitch. It also documents TRIG. 1 active for one or more notes and TRIG. 2 active for two or more notes.

This is strong evidence for the later 953's low/high-note architecture. It must not be retroactively treated as proof that the original 952 uses the same note-selection algorithm.

### Secondary historical lead

A Moog Forum discussion from 2015 contains an owner/community recollection that the 952's second triggered path is activated by holding a second note. It raises a possible high/low or first/second note behaviour, but the participants themselves identify uncertainty about legato and note reassignment. Treat this as a research lead only, not a primary specification.

### Corrected investigation matrix

For five simultaneously held notes, do not populate PITCH 1/PITCH 2 with assumed lowest/highest values yet. Record the following observations as unknown until supported by schematic tracing or hardware measurement:

| Held-key count | PITCH 1 assignment | PITCH 2 assignment | TRIG. 1 | TRIG. 2 |
|---:|---|---|---|---|
| 0 | Unknown/rest state | Unknown/rest state | Inactive (documented) | Inactive (documented) |
| 1 | Selected key; exact rule to trace | May track same or another defined state; trace | Active (documented) | Inactive (documented) |
| 2 | Selection rule unknown | Selection rule unknown | Active (documented) | Active (documented) |
| 3 | Selection/reassignment unknown | Selection/reassignment unknown | Active by threshold | Active by threshold |
| 4 | Selection/reassignment unknown | Selection/reassignment unknown | Active by threshold | Active by threshold |
| 5 | Selection/reassignment unknown | Selection/reassignment unknown | Active by threshold | Active by threshold |

For each count, test both ascending and descending note-entry order, then release: lowest, highest, middle, first-pressed, second-pressed and last-pressed keys. Include legato transitions and repeated same-key events. Distinguish pitch changes from trigger transitions.

### Design consequence

The digital duophonic note allocator must remain policy-neutral until the original 952 rule is reconstructed. Implement the two independent note-channel state containers and trigger-count contract only after the priority rule is specified. Keep low/high-note mode as a candidate model supported by the later 953, not as an established 952 compatibility requirement.

### Additional sources

- Moog Music, System 35/55 Technical Service Manual, Model 952 test procedure and Figure 29: https://synthfool.com/docs/Moog/modular/Moog_Modular_System_Service_Manual.pdf
- Moog Music, Model 952 schematic, drawing 993041832: https://anaphonic.com/wp-content/uploads/moog_15_sch.pdf
- Moog Music, Model 953 Duophonic Keyboard Quick Start Guide (later controller; not proof of 952 algorithm): https://api.moogmusic.com/sites/default/files/2018-09/953_quickstart_10_27%5B1%5D.pdf
- Moog Forum, “Moog Modular Keyboard inquiry” (secondary discussion / unverified recollection): https://forum.moogmusic.com/t/moog-modular-keyboard-inquiry/15804


## 952 keyboard-bus topology — further finding (2026-12-27)

A further source comparison changes the priority investigation materially.

### One-bus architecture

The 952 schematic identifies one keyboard resistor string (typically 48 resistors) and one keyboard bus, with separate downstream PITCH 1 and PITCH 2 outputs and TRIG. 1 / TRIG. 2 outputs. The connector table identifies the output pins but does not, by itself, explain the note-selection algorithm.

A technical overview describes high-frequency pilot injection on certain later Moog single-bus keyboards (for example, Micromoog/Taurus designs). That explanation must **not** be transferred to the 952 without circuit evidence. The 952 drawing labels KB BUSS and KB GUARD and the service procedure measures KB HI voltage and adjusts FET BAL while operating HI/LO keys, but the available schematic text extraction does not establish whether the 952 uses the same pilot-signal method.

This differs from a simplistic model in which each key independently drives one of two continuously available low/high pitch buses. It raises a plausible alternative: the keyboard bus carries the currently contacted key's CV plus key-detection information, while the 952's analog circuitry may capture/retain pitch values in two output channels. That sample/hold interpretation is a hypothesis only until the capacitors, FET switching network and trigger logic are traced from the original drawing.

### Consequence for the low/high hypothesis

The later 953's documented low-note/high-note outputs must remain a separate controller design. Do not infer that the 952 has the same continuous low/high selection simply because both have two pitch outputs and two trigger outputs.

The service procedure's HI C and LO C references are calibration points at the keyboard extremes; they do not prove simultaneous lowest/highest held-note selection.

### Revised circuit-tracing tasks

Trace the original 952 schematic in functional blocks:

1. **Keyboard bus input:** identify the resistor-string connection, KB BUSS and KB GUARD, and how the key-contact/high-frequency detection signal is injected or extracted.
2. **Key activity detector:** trace the input buffer/comparator/rectifier or transistor network that detects a key press independently of pitch voltage.
3. **Two pitch memories:** identify whether PITCH 1 and PITCH 2 are driven by separate sample/hold capacitors or another storage/selection topology; determine what event captures each channel.
4. **FET switching:** trace the dual JFET Q3 (2N3954) and associated switching logic. Determine whether it gates capture, selects a channel, or performs another function; component identification alone is not enough.
5. **Release handling:** identify whether key release is detectable, whether a stored pitch is cleared or retained, and whether the remaining held key is recaptured into either channel.
6. **Trigger logic:** trace TRIG. 1 and TRIG. 2 independently and relate their state to the key-detection and pitch-memory circuits.
7. **Glide:** establish whether portamento is applied before or after pitch capture and whether each output slews independently after reassignment.

### Provisional architecture implications

Until the schematic is fully traced, the digital model should support two independent pitch registers and two independent trigger states, but should not select a fixed priority algorithm. Keep the allocator policy replaceable. Candidate policies to evaluate against the circuit are:
- first-held / second-held with retained pitch values;
- low-note / high-note selection;
- first note held plus second-note event capture;
- another analog priority/capture rule revealed by the schematic.

Do not implement any of these until the original 952 circuit provides enough evidence.

### Additional source

- Synthfool technical reference, “Moog Model 952 Keyboard Schematic” and “Moog 952” schematic files: https://synthfool.com/docs/Moog/modular/
- T. Gillette / ARP keyboard-bus technical overview, contrasting Moog 952's single-bus arrangement with earlier Moog multi-bus keyboards: https://till.com/articles/arp/patents.html


## 952 dual-channel capture model — evidence synthesis (2026-12-27)

### Stronger evidence for held pitch channels

The 952 service procedure is more informative when read as a whole:

- The keyboard has a single resistor string and keyboard bus, but two independent pitch output circuits with separate RANGE, SCALE, SCALE COMP, GLIDE and PORTAMENTO controls.
- The procedure calibrates PITCH 1 by applying middle C, HI C and LO C; it then independently calibrates PITCH 2 using the same keyboard reference points.
- The procedure separately checks TRIG. 1 and TRIG. 2: one key activates only TRIG. 1; two keys are required to activate TRIG. 2.
- The keyboard bus is balanced against KB GUARD with the FET BAL adjustment while alternately depressing HI and LO keys.

This is consistent with two independently calibrated pitch-hold channels fed from one keyboard resistor string, with a second channel enabled by a second held key. It is not, by itself, a full description of the channel-assignment algorithm.

### Owner testimony

A 2015 Moog Forum participant who states that they own a 1974 952 reports that the second triggered voice is activated by holding a second note. The same owner describes the analog keyboard CV as being held on a charged capacitor and subject to slow drift.

This is useful firsthand testimony, but it does not identify the exact rule for assigning a first, second, third or subsequent held key to PITCH 1 and PITCH 2. Another participant in the same discussion explicitly raises, but does not resolve, a possible low/high priority rule and legato behaviour.

### Corrected confidence assessment

- **Documented primary:** two separately calibrated pitch outputs; two trigger outputs; TRIG. 1 active for one key; TRIG. 2 requires two keys; separate glide/portamento controls.
- **Supported by firsthand owner report:** the second triggered channel is activated by holding a second note; analog pitch is retained by charge storage and can drift.
- **Plausible circuit inference:** two separate analog pitch-hold states are fed from one keyboard CV bus, with channel 2's trigger conditioned on a second held key.
- **Not established:** whether the second channel captures the second key in chronological order, the higher key, or a key selected by the Pratt-Read contact priority; what happens with a third or later key; whether releasing a key causes recapture or leaves the held pitch unchanged; exact legato/retrigger behaviour.

### Why the 953 must remain separate

The later 953's explicit low-note/high-note priority is not enough to assign that rule to the 952. The 952 is an earlier analog controller and its service manual does not state that algorithm. Treat the 953 as a separate product behaviour, not a backwards-compatible specification for the 952.

### Revised five-key investigation

A five-key study should record both pitch values and both trigger states after every transition, not just the final held-key set. Use these sequences:

1. Ascending: C4 → E4 → G4 → B4 → D5.
2. Descending: D5 → B4 → G4 → E4 → C4.
3. Mixed: C4 → G4 → E4 → D5 → B4.
4. Release lowest, highest, middle, first-pressed, second-pressed, and last-pressed keys separately from the five-key state.
5. Repeat each sequence with legato overlap (never reaching zero held keys), then with a gap between notes.
6. Repeat with the first two keys reversed to determine whether channel allocation is chronological or pitch-ranked.
7. Record whether pitch outputs change, whether either trigger changes state, and whether the remaining key is recaptured after release.

For each transition record: timestamp/order, complete held-key set, PITCH 1, PITCH 2, TRIG. 1, TRIG. 2, and whether the observed pitch change is immediate or follows the independent glide control.

### Digital design consequence

Implement the data model as two independent pitch-hold registers and two independent trigger states, but keep the channel-allocation policy behind a replaceable policy interface. The first implementation contract must not silently choose low/high or first/second priority.

A candidate abstract state is:

- held_keys: bounded set of physically held keys, retaining press order;
- channel[0..1].key: the key currently captured by that pitch channel, or none;
- channel[0..1].pitch: retained pitch value, independent of current key-set ordering;
- channel[0..1].trigger: independently derived trigger state;
- channel[0..1].glide: independent slew state;
- allocation_policy: unresolved until primary circuit tracing or direct measurement.

No firmware implementation is authorized by this research note. The eight-voice polyphonic engine remains on HOLD.

### Sources added

- System 35/55 Technical Service Manual, 952 test procedure: https://synthfool.com/docs/Moog/modular/Moog_Modular_System_Service_Manual.pdf
- Original Model 952 schematic, drawing 993041832: https://anaphonic.com/wp-content/uploads/moog_15_sch.pdf
- Firsthand 952 owner discussion, including second-note trigger and analog pitch-hold drift: https://forum.moogmusic.com/t/moog-modular-keyboard-inquiry/15804


## Q3 (2N3954) functional investigation — evidence-based correction (2026-12-27)

### Device identity and intended operating class

The Model 952 drawing identifies Q3 as a 2N3954. The device is a monolithic matched dual N-channel JFET, with two electrically separate JFET sections (S1/D1/G1 and S2/D2/G2) in one package. Contemporary Siliconix/National data books describe the 2N3954 family as intended for low- to medium-frequency differential amplifiers and high-input-impedance amplifiers, emphasizing low noise, high common-mode rejection, tight matching and low offset.

This makes Q3 suitable for a high-impedance differential input/buffer or balance stage. It can also be used in other JFET topologies, so the part number alone does not establish its exact circuit function.

### Strong schematic/service evidence: FET BAL is an input-balance adjustment

The Model 952 parts/schematic transcription identifies R22 as a 100K trimmer labelled **FET BAL**. The official System 35/55 service procedure instructs the technician to:

1. Set the keyboard controller RANGE/SCALE and PORTAMENTO controls to specified reference positions.
2. Confirm KB HI is approximately +2.2 VDC.
3. Connect a voltmeter between **KB BUSS and KB GUARD**.
4. Adjust R22 (FET BAL) for zero voltage while alternately depressing HI and LO keys.

This procedure is unusually specific: it balances the differential condition between the keyboard bus and its guard while the key CV is moved to both ends of the keyboard. It does not instruct the technician to measure either pitch output, nor to observe a sample/hold capacitor, while adjusting R22.

### Best-supported functional interpretation

**Q3 is most plausibly part of the high-impedance differential sensing/buffering and balance front end associated with KB BUSS and KB GUARD.** The dual matched JFET structure is consistent with that role, and the FET BAL procedure directly supports a bus/guard balance adjustment.

This is a strong circuit-function inference, not yet a pin-by-pin proof. The actual drawing must be traced at readable resolution to identify exactly which Q3 gate/source/drain nodes connect to KB BUSS, KB GUARD, R22 and the following op-amp stages. Until then, do not claim a definitive differential-pair topology or assign each JFET half to a particular signal node.

### Important correction: do not call Q3 the dual sample/hold switch

The 952's two analog pitch values may indeed be retained by charge storage, as reported by an owner of an original 952. However, the available evidence does **not** show that Q3 itself is the pair of sample/hold switches. The R22 adjustment and its KB BUSS-to-KB GUARD test point more strongly indicate a bus input balance/sensing role.

The sample/hold storage elements, capture switches and their control logic must be traced separately. The two JFET halves could participate in a differential front end while other circuitry performs pitch capture/hold; this is the current leading hypothesis.

### Pinout and device properties relevant to schematic tracing

For the original TO-71 2N3954 package, the data-book pin table gives:

- Pin 1: S1
- Pin 2: D1
- Pin 3: G1
- Pin 5: S2
- Pin 6: D2
- Pin 7: G2

Pins 4 and 8 are not assigned in this 6-lead device drawing. Confirm package variant and orientation against the exact component fitted before any physical measurement or replacement.

The device's tight matching and low input current are relevant because the keyboard CV source is high impedance and the controller must avoid loading or unbalancing the resistor-string bus. This is an engineering rationale, not a quantitative performance claim for the complete 952.

### Next tracing tasks

1. At high-resolution schematic scale, follow Q3 G1 and G2 to determine whether they sense KB BUSS and KB GUARD or another pair of nodes.
2. Follow S1/S2 and D1/D2 to the bias/load network and first-stage amplifier inputs; identify whether the two JFET halves share a common-source/current network as a differential pair.
3. Trace R22 wiper and endpoints. Determine whether it trims gate offset, source current balance, drain balance, or another differential condition.
4. Identify the first op-amp stage receiving Q3 output(s), then follow the path toward the two PITCH outputs.
5. Separately identify the actual hold capacitors and capture switches (if present), including their control signals and release behaviour.
6. Compare the circuit path against the service test: KB BUSS-to-KB GUARD zeroing at HI/LO, then PITCH 1 and PITCH 2 scale calibration, then independent TRIG 1/2 threshold tests.

### Evidence classification

- **Primary schematic:** Q3 is designated 2N3954; R22 is designated FET BAL; drawing 952/993041832.
- **Primary service procedure:** R22 is adjusted for zero between KB BUSS and KB GUARD while HI and LO keys are alternately depressed; KB HI is approximately +2.2 VDC.
- **Semiconductor data-book evidence:** 2N3954 is a matched monolithic dual N-channel JFET intended for differential and high-input-impedance amplifier applications.
- **Strong inference:** Q3 participates in the keyboard-bus/guard differential sensing or balancing front end.
- **Not yet proven:** exact Q3 pin-to-node wiring; whether the two JFET halves form a classic long-tailed differential pair; which later components implement the two pitch hold memories; whether Q3 has any secondary role in pitch capture.

### Sources

- Moog System 35/55 Technical Service Manual, Model 952 test procedure and Figure 29: https://synthfool.com/docs/Moog/modular/Moog_Modular_System_Service_Manual.pdf
- Moog Model 952 schematic, drawing 993041832: https://anaphonic.com/wp-content/uploads/moog_15_sch.pdf
- Experimentalists Anonymous / Akashic transcription of the Model 952 schematic parts list, including Q3 2N3954 and R22 FET BAL: https://akashic.cryptideffects.com/circuit/expanon-full-synths-drum-synths-and-misc-synth-moog-952-keyboard-controller
- Siliconix 1983 Small Signal FET Design Catalog, 2N3954 family: https://bitsavers.trailing-edge.com/components/siliconix/_dataBooks/1983_Siliconix_Small_Signal_FET_Design_Catalog.pdf
- National Semiconductor 1977 FET Databook, 2N3954/2N3955 dual JFET: https://bitsavers.trailing-edge.com/components/national/_dataBooks/1977_National_FET_Databook.pdf
- Firsthand 952 owner discussion about analog pitch-hold drift: https://forum.moogmusic.com/t/moog-modular-keyboard-inquiry/15804


## Q3 role reassessment and priority evidence update (2026-12-27)

### Reassessment of the previous differential-front-end hypothesis

The previous section proposed that Q3 was most likely a KB BUSS/KB GUARD differential input pair. That interpretation is now **downgraded**: the available text extraction does not expose Q3's pin-to-net wiring, and the service procedure's FET BAL adjustment does not uniquely imply a differential input stage.

The 952 has two pitch channels and Q3 is a monolithic matched dual N-channel JFET. The schematic parts transcription places Q3 with the central pitch-processing circuitry and identifies R22 as the 100K FET BAL trimmer. A matched dual JFET is also a natural component choice for two matched analog acquisition/switch elements. This makes a **paired FET gate/switch role in the two pitch paths** a credible alternative to the differential-buffer hypothesis.

At present, neither topology is proven. The next circuit trace must identify all six Q3 pins (S1/D1/G1 and S2/D2/G2) and the nets at each pin. Do not assign Q3 as a differential pair or as two sample/hold switches until that trace is complete.

### What R22 FET BAL does and does not prove

The service procedure requires the technician to connect a meter between KB BUSS and KB GUARD and adjust R22 FET BAL for zero while alternating HI and LO keys. This proves that R22 trims a FET-related balance condition observable at the keyboard bus/guard test points. It does not by itself prove whether the trim balances:

- the two JFET halves' on-state resistance or leakage;
- a dual sample/hold acquisition path;
- a differential input/buffer stage;
- or another FET-dependent offset in the bus interface.

The schematic's R22 value is transcribed as 100K, but the parts-list site explicitly says several trimmer values/designations were read by eye. Treat that value as secondary transcription, not a factory BOM confirmation.

### Capacitor evidence: do not label storage capacitors prematurely

The third-party schematic transcription lists 17 capacitors, including C11 = 2.7 uF and C14 = 22 uF, and several 500 pF capacitors. The parser itself flags C14's handwritten value as uncertain, and the schematic extraction does not provide reliable pin connectivity. These values are not enough to identify the two pitch hold capacitors. In particular, do not designate C11/C14 or any of the 500 pF capacitors as PITCH 1/PITCH 2 hold capacitors without tracing each terminal to the Q3 and op-amp networks.

### Stronger evidence for low/high priority — but still not a primary 952 specification

A 2015 forum post by a participant who says they own a 1974 Model 952 describes its duophonic behaviour as “Hi/low priority” and says the second triggered channel activates when a second note is held. This is more direct firsthand testimony than the earlier vague recollection, but it still does not spell out the exact mapping of low/high to PITCH 1/PITCH 2, the one-note output duplication behaviour, or the release/reassignment edge cases.

Moog's official 953 guide explicitly specifies low-note CV on one channel and high-note CV on the other, with both CV outputs equal when only one note is held; its two triggers are inactive at zero notes, TRIG 1 active at one note, and both triggers active at two or more notes. This confirms the later 953 behaviour and is consistent with the owner's 952 description, but it remains corroboration rather than proof of identical 952 internals.

The best current working hypothesis for 952 note selection is therefore **low/high priority with two analog pitch-acquisition/hold paths**, while the exact priority mapping and release behaviour remain unverified. Do not implement this allocator yet.

### Next schematic-trace checklist

1. Read the original high-resolution drawing 993041832, not only the OCR/parts-list transcription.
2. Trace Q3 pin 1/2/3 and pin 5/6/7 to named nets, including R22 wiper and endpoints.
3. Identify whether the two JFET gates receive common or separate control signals; this distinguishes a paired analog switch from a classic differential pair.
4. Trace both JFET drain/source paths to the pitch-channel op-amp inputs and candidate hold capacitors.
5. For each candidate capacitor, trace both terminals and determine whether it is directly on a high-impedance retained-CV node, an op-amp compensation node, or a timing/filter node.
6. Trace keyboard contacts/resistor-string topology and determine how simultaneous high and low key contacts select the two pitch channels.
7. Cross-check the resulting circuit model against the service procedure: independent pitch calibration, one-key/two-key trigger thresholds, and separate glide/portamento circuits.

### Updated evidence status

- **Confirmed:** Q3 is 2N3954 dual matched N-channel JFET; R22 is labelled FET BAL; the service adjustment is made between KB BUSS and KB GUARD while alternating HI/LO keys; there are separate PITCH 1/PITCH 2 and TRIG 1/TRIG 2 outputs.
- **Supported by firsthand owner report:** original 952 is described as high/low priority; second trigger channel activates when a second key is held; analog pitch storage can drift.
- **Confirmed for later 953 only:** explicit low-note/high-note CV mapping and duplicated pitch at one held note.
- **Current leading inference:** the 952 uses two analog pitch acquisition/hold paths and a high/low note-selection mechanism; Q3 may provide the paired FET switching elements.
- **Unproven:** Q3 exact topology, actual hold capacitor identities, which output is low versus high, and all multi-key release/retrigger rules.

### Sources

- Moog 952 schematic, drawing 993041832: https://synthfool.com/docs/Moog/modular/Moog_Model_952_Keyboard_Schematic.pdf
- Moog System 35/55 Technical Service Manual, Model 952 test procedure: https://synthfool.com/docs/Moog/modular/Moog_Modular_System_Service_Manual.pdf
- Akashic/Experimentalists Anonymous schematic parts transcription (secondary; values read by eye): https://akashic.cryptideffects.com/circuit/expanon-full-synths-drum-synths-and-misc-synth-moog-952-keyboard-controller
- Firsthand 1974 Model 952 owner discussion, including “Hi/low priority”: https://forum.moogmusic.com/t/moog-modular-keyboard-inquiry/15804
- Official Moog 953 Quick Start Guide (later controller; low/high mapping): https://api.moogmusic.com/sites/default/files/2018-09/953_quickstart_10_27%5B1%5D.pdf
- Sound On Sound, “Duophony” (general engineering explanation of low/high-note duophonic priority): https://www.soundonsound.com/techniques/duophony


## Final historical research closure — Model 952 / Q3 (2026-12-27)

### Scope and conclusion

This closes the present documentation-only research pass. The original Model 952 is a two-note controller with two pitch outputs and two trigger outputs. The service procedure establishes the electrical threshold behaviour of the two triggers and the independent calibration/glide paths. It does **not** specify the complete note-allocation algorithm.

The best working model remains two independently retained pitch-channel states driven from one keyboard resistor string/bus, with TRIG. 1 active for at least one key and TRIG. 2 active from two keys. A 1974-952 owner reports “hi/low priority” and second-channel activation on a second held note. That is useful firsthand evidence, but it does not establish exact PITCH 1/PITCH 2 polarity, single-note duplication, behaviour with more than two held keys, release reassignment, or legato retriggering.

### Final Q3 reassessment

The original drawing 993041832 identifies Q3 as **2N3954**. Its package sketch is a six-terminal dual-JFET pin diagram (S1/D1/G1 and G2/D2/S2); a text description in one schematic extraction incorrectly calls it a “dual transistor”. The device identity is a monolithic matched dual N-channel JFET, not a bipolar dual transistor.

National Semiconductor AN-34, *How to Bias the Monolithic JFET Dual* (March 1970), adds useful device-level context. It identifies FM3954–FM3958 devices as similar to 2N3954–2N3958 and describes a “dual differential analog switch” as an excellent application of the FM3954 family; tying the two diffused gates externally exploits the close match for precision analog switching/multiplexing. This proves that a matched dual JFET can be used in such a topology. It does **not** prove that Moog used that topology for Q3 in the 952.

R22 is labelled FET BAL. The factory service procedure says to measure between KB BUSS and KB GUARD and adjust R22 for zero while alternating HI and LO keys. This establishes a FET-related balance adjustment at those test points. It does not uniquely identify a differential input pair, a dual analog switch, or two sample/hold switches.

The best disciplined conclusion is therefore:
- Q3 is a matched dual N-channel JFET in the central 952 circuit.
- Its device properties are compatible with differential/balance and analog-switch applications.
- Its exact six pin-to-net connections cannot be established from the available text/OCR extraction.
- Q3 must **not** be labelled as the two pitch sample/hold switches, nor as a proven differential pair, without a readable pin-level schematic trace.
- C11, C14 and the small capacitors must not be named as pitch storage capacitors from value/transcription alone.

### Evidence ledger

| Claim | Final status | Basis / limitation |
|---|---|---|
| Two pitch outputs, PITCH 1 and PITCH 2 | Primary-confirmed | Original 952 drawing and service procedure |
| TRIG. 1 activates at one key | Primary-confirmed | Factory 952 service test |
| TRIG. 2 activates at two keys | Primary-confirmed | Factory 952 service test |
| Separate pitch calibration and glide/portamento controls | Primary-confirmed | Factory 952 drawing and service test |
| 952 is high/low priority | Firsthand owner report; not factory-spec confirmed | Owner of a stated 1974 unit; assignment details absent |
| PITCH 1 is low and PITCH 2 is high | Unverified for 952 | Explicitly documented for later 953 only |
| Both pitch outputs duplicate one held note | Unverified for 952 | Explicitly documented for later 953 only |
| Third-key and release/reassignment behaviour | Unverified | Not specified by the located 952 service procedure or owner post |
| Legato trigger/retrigger semantics | Unverified | Forum question was not answered; service test does not specify it |
| Q3 is a 2N3954 dual N-JFET | Primary drawing + device data confirmed | Corrects “dual transistor” text-extraction error |
| Q3 is a dual differential switch | Plausible topology, not established in Moog circuit | AN-34 shows device-family capability, not Moog's pin wiring |
| Q3 is the pair of pitch sample/hold switches | Not established | No pin-to-net or capacitor tracing evidence |
| Identity of pitch hold capacitors | Not established | Secondary component parser is uncertain; no reliable net trace |

### Architecture disposition for spoor A

Use the following as the **confirmed interface contract** only:
1. Two independently addressable pitch outputs.
2. Two independently observable trigger outputs.
3. TRIG. 1 threshold: at least one held key.
4. TRIG. 2 threshold: at least two held keys.
5. Independent pitch calibration and glide/portamento behaviour.

Keep note assignment behind a replaceable policy boundary. Low/high priority may be retained as the leading historical hypothesis for later comparison, but do not freeze it as an exact 952 compatibility requirement yet. Do not invent release, third-note, or retrigger semantics. A future implementation must distinguish confirmed 952 behaviour from inferred/953-derived behaviour.

**Eight-note polyphony remains HOLD** and is not part of this architecture or its acceptance criteria. This research note authorizes no firmware, DSP, source, workflow, or hardware change.

### Why the remaining questions are closed as open items

The remaining uncertainty cannot be responsibly resolved from the currently accessible OCR/text rendition: it does not expose a reliable trace of all six Q3 pins, R22's exact connections, the two pitch-retention nodes, or the complete keyboard-contact priority mechanism. The PDF screenshot path also failed in the available inspection route. Resolving those details requires a readable original drawing at sufficient resolution or direct measurements on an original 952. Neither is claimed here.

Accordingly, this pass is **research-complete with explicit open items**, not a claim that the original circuit has been fully reverse-engineered.

### Primary and supporting references

- Moog System 35/55 Technical Service Manual, Model 952 test procedure and Figure 29: https://synthfool.com/docs/Moog/modular/Moog_Modular_System_Service_Manual.pdf
- Moog Model 952 schematic, drawing 993041832 (alternate hosted scan): https://anaphonic.com/wp-content/uploads/moog_15_sch.pdf
- National Semiconductor, *IC Applications Guide*, AN-34, “How to Bias the Monolithic JFET Dual” (March 1970): https://www.scribd.com/document/488870518/1973-National-Linear-Applications
- National Semiconductor, 1977 FET Databook, 2N3954/2N3955 family: https://bitsavers.trailing-edge.com/components/national/_dataBooks/1977_National_FET_Databook.pdf
- Firsthand 1974 Model 952 owner discussion: https://forum.moogmusic.com/t/moog-modular-keyboard-inquiry/15804
- Official Moog 953 Quick Start Guide (later controller; comparison only): https://api.moogmusic.com/sites/default/files/2018-09/953_quickstart_10_27%5B1%5D.pdf


## Owner-requested follow-up — investigate Model 952 retrigger/duophonic behaviour (2026-12-28)

**Status:** OWNER-REQUESTED INVESTIGATION; implementation is conditional on technical feasibility and verification. This addition does not authorize an immediate firmware change, merge, or flash.

The owner explicitly requests that the original Model 952's trigger/retrigger behaviour be investigated and implemented if feasible. This request is additional to the v1 baseline decision **D3 = A (monophonic, `poly_mode = false`)**; it does not silently change that baseline or approve conventional eight-voice polyphony.

### Terminology and compatibility boundary

Do not reduce the Model 952 to a generic single-voice retrigger switch. The documented 952 interface has **two pitch outputs (PITCH 1/PITCH 2) and two trigger outputs (TRIG. 1/TRIG. 2)**. The service procedure confirms TRIG. 1 at one held key and TRIG. 2 at two held keys. The exact note-priority, pitch assignment, release/reassignment and legato/retrigger transitions remain incompletely established.

Keep these capability levels separate:

1. **Mono retrigger-compatible behaviour:** one active DSP pitch/voice; a second-key or controller trigger event may retrigger a defined envelope/trigger path without allocating a second independent pitch voice. This may produce a duophonic-like articulation, but it is not full 952 duophony.
2. **Two-channel 952-compatible control:** two separately tracked pitch and trigger channels, with their own key ownership and transition state. This is the historically relevant duophonic controller model and is not equivalent to toggling `poly_mode`.
3. **Two independently sounding pitches:** requires two concurrent pitch/audio lifecycles in the DSP. This is outside the approved monophonic v1 baseline and must remain a separately gated extension unless the owner explicitly revises D3.

### Required investigation

- Trace the 952 service procedure and schematic for one-key, second-key, third-key, key-release, key-reassignment, legato and repeated-key transitions. Distinguish factory-confirmed behaviour from owner reports, inference and later 953 comparison.
- Establish whether TRIG. 2 is a level/gate, an edge/retrigger event, or has both relevant behaviours in each transition. Do not infer edge semantics from the service test's threshold check alone.
- Define a transition table for 0→1, 1→2, 2→1, 1→0 held keys, repeated notes, same-key retrigger, and three-or-more held keys. Mark unresolved transitions explicitly.
- Determine which subset can be represented safely with the current monophonic DSP while preserving `poly_mode = false`, and which behaviours require a second independent pitch/audio state.
- Prototype and test any mono-compatible retrigger path behind an explicit mode/feature boundary. Verify envelope restart/legato behaviour, Note Off ownership, no stuck gates, no unintended retrigger, and deterministic recovery after source disconnect.
- Do not claim “952-compatible” for a partial mono retrigger implementation. Label it “952-inspired mono retrigger” until the two-channel controller contract is proven.
- If full two-channel 952 behaviour requires two sounding pitches, report the RAM/CPU/WCET cost and request a separate owner decision before changing the v1 monophonic baseline.

### Acceptance and evidence

A minimum host test suite must cover the transition table, including second-key trigger activation and deactivation, note-release ordering, repeated-key events, and third-key policy. Tests must distinguish trigger level from trigger edge and must verify that one channel's Note Off cannot clear the other channel's state. Hardware validation on an original 952 or a sufficiently faithful controller trace is required before claiming exact historical compatibility.

**Decision:** Investigate now as a first-class M55 follow-up. Implement the feasible mono-compatible retrigger subset without changing D3; hold any implementation that needs two simultaneous independent pitches for a separate owner decision. No change to the eight-voice HOLD.
