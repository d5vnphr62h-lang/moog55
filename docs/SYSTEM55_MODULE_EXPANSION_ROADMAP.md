# System 55 module expansion roadmap

## Reference inventory

The reference rack is treated as a module family, not as 38 different DSP algorithms. A System 55 contains repeated instances of several module types. The exact rack variants differ between original Moog System 55 configurations and later Behringer System 55 bundles; preserve the distinction in labels and provenance.

The current module family list is grounded in the System 55 Quick Start Guide and the historical Moog System 55 module listing:

- Oscillator system: 921 VCO, 921A oscillator driver, 921B VCOs.
- Modulation and signal: 903A random signal generator.
- Filters: 904A low-pass, 904B high-pass, 914 fixed filter bank, 923 filters/noise (later System 55 bundle).
- Envelopes and amplifiers: 911 envelope generator, 911A dual trigger delay, 902 VCA.
- Sequencing and interface: 960 sequential controller, 961 interface, 962 sequential switch, CM1A MIDI interface (later bundle).
- Control and utilities: 992 control voltages, 993 trigger/envelope voltages, 994 multiples, 995 attenuator, CP3A mixer, CP35 attenuator/voltage source/multiple, CP2/CP8 console panels (configuration-dependent).

References:
- Behringer System 55 official product page: https://behringer.com/en/products/0720-ACU
- System 55 Quick Start Guide: https://mediadl.musictribe.com/media/PLM/data/docs/P0ESS/SYSTEM-55_QSG_EN-2.pdf
- Historical System 55 module list: https://www.soundonsound.com/people/dr-robert-his-modular-moogs
- Original-system restoration and module documentation: https://www.modularsynthesis.com/moog/system55/moog_system55.htm

## Current M55 Pocket implementation

The browser model currently exposes a compact 15-node LCD graph:
KBD, FM1 pattern sequencer, 960 mode, ARP (modern), three 921B-like oscillators, 903A noise, CP3A-style mixer, 921 low-frequency oscillator mode, 904A-style low-pass filter, 911* ADSR approximation, 902-style VCA, modern FX and output.

Important fidelity labels:
- 911* is currently an ADSR approximation, not the original 911's T1/T2/Esus/T3 contour.
- The 904A is a digital four-pole ladder approximation, not a component-level circuit model.
- The 921 oscillator family is represented by three software oscillators; the separate 921A driver and 921B bank architecture is not yet modelled.
- ARP, delay, reverb, drive, eight-voice polyphony and the FM1 pattern sequencer are modern additions.
- The 960 is a simplified digital model; the 961/962 trigger and interface behavior remains incomplete.

## Implementation order — no decorative-only modules

### Stage A — utilities with clear DSP semantics
1. 995 attenuator / attenuverter: signed gain on an existing CV edge.
2. 994 multiple: fan-out of one signal to multiple destinations without changing signal value.
3. 992/993 control/trigger utilities: explicit CV, gate and trigger source/sink ports.
4. 903A refinements: calibrated white/pink noise output and level control.

### Stage B — additional signal modules
5. 904B high-pass filter: independent per-voice state, cutoff CV and documented slope.
6. 914 fixed filter bank: 12 band-pass branches plus high-/low-pass sections, summed output; CPU budget measured before enabling polyphony.
7. 911 genuine contour: initial rise, first decay, sustain and final decay, plus trigger semantics.
8. 911A dual trigger delay: independent/parallel/series modes.
9. Multiple 902 instances: independent gain stages and CV inputs.

### Stage C — oscillator and control architecture
10. 921 / 921A / 921B relationship: driver buses, oscillator bank instances, shared frequency/PWM controls, independent AC/DC FM and sync.
11. 961 interface: translate keyboard/MIDI gate and trigger conventions into the System 55 trigger domain.
12. 962 sequential switch: route stage outputs and triggers between sequencer rows.
13. Complete 960: external clock, manual shift, per-stage trigger inputs/outputs, row CV outputs, skip/stop and row-3 timing.

## Required architecture change

Do not grow the current fixed SRC/DST enum by adding decorative module names. Introduce a versioned module graph:
- stable instance IDs and module type IDs;
- typed input/output ports (AUDIO, CV, GATE, TRIGGER);
- per-instance parameter state;
- multiple edges, multiple destinations and fan-out;
- per-instance DSP state allocated outside the real-time callback;
- one canonical graph consumed by LCD rendering, JS AudioWorklet and portable C engine;
- graph validation and patch migration tests.

Every displayed cable must resolve to an edge that changes the audio or control graph. If a module is not yet implemented in DSP, it must be visibly marked as planned/disabled and cannot accept a cable that pretends to affect sound.

## FM-1 interaction mapping

The 240×240 FM-1 LCD cannot display every module and cable at readable size simultaneously. Use HOME for the rack overview and use SELECT/ALGORITHM to navigate modules and edges. A focused module view shows its jacks, parameters and connected cables. KNOB1–KNOB4 edit the selected module. ENV/LFO/FX open focused pages. The 27-key keyboard remains note input only. Physical encoder roles follow RemoteFM1's documented matrix mapping.

## Definition of done for each added module

- Exact module name/type and source/reference provenance.
- Input/output port table with signal types and units.
- DSP implementation in JS and portable C, or explicitly marked planned.
- Patch graph integration and real cable behavior.
- FM-1 control mapping.
- Tests: default, boundary, modulation, cable add/remove, polyphonic state isolation, CPU cost.
- LCD rendering and LED behavior use the same graph/state.
