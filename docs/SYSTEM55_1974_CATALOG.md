# Moog Synthesizer 55 — source-checked 1974 module catalogue

**Status:** source-checked from the original 1974 Moog Synthesizer 55 brochure held by the Bob Moog Foundation. This is a historical inventory/specification baseline, not a claim that the current M55 Pocket code implements these modules.

**Primary source:** Bob Moog Foundation, *Moog Synthesizer 55* (1974), 5-page brochure:
https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf

Additional primary module specifications:
- Moog 921A/921B oscillator driver and VCO specifications (1974): https://moogfoundation.org/wp-content/uploads/1974-921A-1.pdf
- Moog Model 911 Envelope Control Voltage Generator specifications (10/65 scan): https://modularsynthesis.com/moog/911/911%20Envelope%20Generator%20specifications.pdf

Useful pages:
- Page 2: system overview, 36-instrument statement, 921 oscillator architecture, 903A noise, filters, amplifiers, trigger delay, envelopes and keyboard.
- Page 3: 960, 961, 962, 992, 993, 994, module complement labels and quantities.
- Page 4: instrument complement diagram and exact panel list.
- Page 5: patchcord complement, dimensions and individual module features.

## 1. Original instrument complement

The brochure's 1974 "Instrument Complement" diagram lists the following. Quantities below are counted from the labelled panels in that diagram, not inferred from later product bundles.

| Original module/panel | Quantity shown | Primary-source notes |
|---|---:|---|
| 914 Fixed Filter Bank | 1 | Separate amplitude control for 14 bandwidths; half-octave divisions in the stated critical range. |
| 904B Voltage Controlled Highpass Filter | 1 | Manual and voltage-controlled cutoff; 3 control input jacks; exponential response. |
| 904A Voltage Controlled Lowpass Filter | 1 | Manual and voltage-controlled cutoff; variable regeneration from zero to oscillation; 3 control input jacks; exponential response. |
| 992 Control Voltages panel | 1 | Switch connection of up to four control voltages to the 904A; related console panel controls oscillator-bank frequency modulation. |
| 902 Voltage Controlled Amplifier | 5 | 80 dB dynamic range; selectable linear/exponential control response; complementary input/output sets; 3 control input jacks. |
| 911 Envelope Generator | 5 | Four separately controlled contour parameters: T1 rise, T2 initial decay, Esus sustain, T3 final decay; external switch-triggered. Original specification gives 10 ms–10 s for T1/T2/T3 and Esus 0–Emax (Emax 5.5 V ±10%). |
| 911A Dual Trigger Delay | 1 | Two delay channels, 2 ms–10 s; concurrent or sequential operation. |
| 993 Trigger and Envelope Voltages panel | 1 | Switch connection of two trigger signals to any/all envelope generators; connects envelope outputs to associated amplifier control inputs. |
| 921A Oscillator Driver | 2 | Master controls for associated 921Bs; 3 summed frequency-control inputs; 2 rectangular-width control inputs. Its pitch and width outputs are internal rear-connector/harness buses, not front-panel patch-cord jacks. One 921A can drive up to 12 921Bs. |
| 921B Voltage Controlled Oscillator | 6 | AC/DC-coupled linear frequency-control inputs; phase-lock synchronization input; simultaneous sine, sawtooth, triangle and rectangular waveforms. |
| 921 Voltage Controlled Oscillator | 1 | .01–40,000 Hz; sine, sawtooth, triangle and rectangular waveforms simultaneously; six selectable auxiliary waveforms; 3 exponential frequency-control inputs. |
| 995 Attenuator panel | 1 | Panel explicitly named in the instrument complement; brochure describes attenuators as providing amplitude control for audio and control signals. |
| 903A Random Noise Generator | 1 | White and pink noise outputs. |
| 994 Dual Multiples panel | 1 | Dual multiple panel; signal fan-out utility. |
| 960 Sequential Controller | 1 | Three independent programmable voltage sequences; internal voltage-controlled clock; manual and voltage-controlled start/stop; NORMAL/SKIP/STOP stage selection; trigger inputs/outputs at each stage. |
| 962 Sequential Switch | 1 | Sequential selection of up to three input signals; external voltage-triggered stepping; trigger inputs/outputs for each step. |
| 961 Interface | 1 | Converts audio-level threshold events to voltage triggers and switch triggers to voltage triggers; also converts voltage triggers to switch triggers with variable switch-on time. |
| Console panel #3 | 3 | Three console panels are shown as separate panels in the instrument complement; do not treat as three DSP modules without further panel documentation. |
| Console panel #2 | 1 | Console panel shown in the instrument complement. |
| Console panel #8 | 1 | Console panel shown in the instrument complement. |
| 951 Five Octave Keyboard Controller | 1 system accessory | The brochure describes it as a separate keyboard-controller cabinet, not one of the upper/lower console instrument panels. |

**Count check:** the brochure describes 36 individual instruments in the system. The instrument-complement diagram includes 31 named module panels plus five console panels (3 × panel #3, one #2, one #8). The 951 five-octave keyboard controller is separately described as an included controller cabinet. Keep this distinction when counting modules versus the complete system.

## 2. Historical functions stated in the brochure

### Oscillator architecture: 921 / 921A / 921B
- The 921 is a standalone voltage-controlled oscillator with multiple simultaneous waveform outputs and auxiliary waveforms.
- The 921A is a driver for associated 921B oscillator banks. It provides shared/master controls, tuning and rectangular-wave width control. One 921A can drive up to 12 921Bs.
- The 921A's pitch and rectangular-width control voltages are generated at rear connector fingers and distributed by a wiring harness to associated 921Bs. Treat these as internal driver buses in the graph, not as ordinary front-panel patch-cord outputs.
- The 921A exposes three summed frequency CV inputs and two summed pulse-width CV inputs. The driver range switch selects a ±6-octave or ±12-semitone frequency span.
- Each 921B has AC- and DC-coupled linear frequency-control inputs and a phase-lock synchronization input. The AC input filters out frequencies below 5 Hz; the DC input supports linear frequency modulation; pulse width is independently controllable.
- The brochure specifically identifies phase-lock frequency synchronization, linear and exponential frequency modulation, rectangular-wave width modulation and waveform clamping as 921-series capabilities.
- Do not implement six 921Bs as aliases for three fixed oscillators. Each 921B needs independent oscillator state and explicit driver-bus routing.

### 911 and 911A
- The 911 contour is not documented as a generic ADSR. The original Model 911 specification names T1 rise, T2 initial decay, Esus sustain and T3 final decay.
- The output rises to Emax when the external trigger switch closes, decays to Esus, remains at Esus until the switch opens, then decays to zero. This confirms that the 911 trigger input represents a switch's closed/open state, not merely an instantaneous one-sample event.
- The original specification gives T1/T2/T3 ranges of 10 ms–10 s, Emax = 5.5 V ±10%, Esus = 0–Emax, and triggering by closing an external switch. The panel has four controls, one output jack and one external-trigger socket. See the 911 specification scan linked above.
- The 911A has two independently delayable switch-trigger channels, with concurrent or sequential modes and a stated 2 ms–10 s range.

### Filters and amplifiers
- The 904A is a voltage-controlled low-pass filter with variable regeneration from zero to oscillation; the brochure gives 60–20,000 Hz and three exponential control inputs.
- The 904B is a voltage-controlled high-pass filter; the brochure gives 60–20,000 Hz and three exponential control inputs.
- The 902 is a voltage-controlled amplifier with linear or exponential response and three control inputs.
- The 914 is a fixed filter bank with 14 independently controlled bandwidths; the brochure gives half-octave divisions in its critical range.

### Sequencer and signal utilities
- The 960 has three independent programmable voltage sequences, internal voltage-controlled clock, manual/voltage-controlled start and stop, and NORMAL/SKIP/STOP stage modes.
- The 961 is a trigger/interface converter. Switch-trigger and voltage-trigger are distinct signal domains; do not collapse them into one generic boolean.
- The 962 selects among up to three input signals and steps on external voltage trigger.
- The 992 and 993 are control/trigger routing panels, not general-purpose audio mixers.
- The 994 distributes signals; the 995 attenuates/scales them. These should be modeled as real graph utilities, not visual effects.

## 3. Important unknowns and evidence limits

The 1974 brochure and the separate 921A/921B and 911 specification sheets improve the evidence, but they are not complete service manuals for the whole rack. They do **not** fully specify:
- every jack's exact label, electrical range, impedance, polarity, or normalled connection;
- exact 994/995 jack-by-jack topology;
- all console-panel #2/#3/#8 functions;
- complete 960 timing, voltage ranges and every stage switch interaction;
- exact 911 output voltage curves and trigger pulse requirements;
- component-level circuit behavior for the 904A/904B/914;
- every optional/variant configuration across the product's production life.

For these details, consult primary module manuals, schematics, service documents and physical panel evidence. Mark unresolved values "unverified"; do not fill gaps from memory or later clone documentation.

## 4. Implementation consequences for M55 Pocket

1. Create module type IDs and independent instance state matching the 1974 complement.
2. Represent the 921A driver buses and six 921B oscillator instances explicitly.
3. Implement a genuine four-segment 911 contour model; preserve the historical parameter vocabulary.
4. Model 911A trigger delay and distinguish switch trigger from voltage trigger.
5. Model 904A, 904B, 914 and each 902 as independent instances.
6. Implement 994 fan-out and 995 attenuation as actual graph operations.
7. Model the 960's three independent rows and the 962 sequential switch as distinct modules.
8. Keep 961 trigger conversion and 992/993 routing semantics explicit.
9. Keep modern ARP, FX, FM-1 sequencer conveniences and browser-only controls clearly marked as modern additions.
10. A module may appear in a catalogue before its DSP is complete, but the live patchbay must mark it planned/disabled and must not accept a cable that has no DSP effect.

## 5. Source attribution

Bob Moog Foundation, *Moog Synthesizer 55* brochure (1974), pp. 2–5:
https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf

R. A. Moog Co., *Model 911 Envelope Control Voltage Generator Specifications* (10/65), p. 2:
https://modularsynthesis.com/moog/911/911%20Envelope%20Generator%20specifications.pdf

Bob Moog Foundation, *921A Oscillator Driver / 921B Voltage Controlled Oscillator* (1974), especially the control-panel features and electrical specifications:
https://moogfoundation.org/wp-content/uploads/1974-921A-1.pdf

This file records claims visible in the linked original Moog brochure/specification sheets. It does not replace complete module manuals or schematics.
