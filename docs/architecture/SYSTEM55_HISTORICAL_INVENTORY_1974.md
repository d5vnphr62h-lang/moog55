# System 55 historical cabinet inventory — 1974 brochure baseline

Date: 2026-12-22  
Primary source: R. A. Moog / Moog Music, Synthesizer 55 brochure (1974), printed page 5, especially “Synthesizer 55 — Module Layout” and “Instrument Complement”.  
Source PDF: https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf

## Provenance rule

This file records the physical arrangement depicted in the 1974 Synthesizer 55 brochure. It is not a claim that every instrument is already implemented in the M55 Pocket DSP. Each letter is a physical brochure position; engine mapping is a separate software mapping decision.

Evidence grades: verified = explicit in the brochure; inferred = reconstructed from the layout drawing and complement table; unknown = no software engine mapping is established.

## Console layout

The 1974 brochure describes the Synthesizer 55 as 36 individual instruments in two main consoles, plus a separate 951 five-octave keyboard controller. It also says the most-used control connections may be internally selected by switches, reducing external patchcord use.

### Top row — left to right

| Position | Physical module/panel | Historical status | M55 Pocket mapping |
|---|---|---|---|
| A | 914 Fixed Filter Bank | verified | Not implemented as a real filter bank |
| B | 904B Highpass Filter | verified | Not mapped to an active DSP filter |
| C | 904A Lowpass Filter | verified | VCF software engine path |
| D | 992 Control Voltages panel | verified | Not implemented |
| E, F | Two 902 Voltage Controlled Amplifiers | verified | One VCA software path only; not a 2-instance hardware model |
| G, H | Two 911 Envelope Generators | verified | EG is an ADSR abstraction, not a verified 911 circuit |
| I | Blank panel | verified | No module |
| J, K, L | Three 902 Voltage Controlled Amplifiers | verified | Additional physical 902 instances are not represented |
| M | 993 Trigger and Envelope Voltages panel | verified | Not implemented |
| N | 911 Envelope Generator | verified | Additional physical EG instance not represented |
| O | 911A Dual Trigger Delay | verified | Not implemented |
| P, Q | Two 911 Envelope Generators | verified | Additional physical EG instances not represented |

### Middle row — left to right

| Position | Physical module/panel | Historical status | M55 Pocket mapping |
|---|---|---|---|
| R | 921A Oscillator Driver | verified | Not independently modelled |
| S, T, U | Three 921B Voltage Controlled Oscillators | verified | VCO1, VCO2, VCO3 |
| V | 921A Oscillator Driver | verified | Not independently modelled |
| W, X, Y | Three 921B Voltage Controlled Oscillators | verified | Additional physical oscillator bank not represented |
| Z | 921 Voltage Controlled Oscillator | verified | LFO is a software low-frequency abstraction, not a complete 921 |
| AA | 995 Attenuator panel | verified | Not implemented |
| BB | 903A Random Noise Generator | verified | NOISE software source |
| CC | 994 Dual Multiples panel | verified | Not implemented |
| DD | 960 Sequential Controller | verified | S960 software sequencer; hardware/control parity not established |
| EE | 962 Sequential Switch | verified | Not implemented |

### Bottom row — left to right

| Position | Physical module/panel | Historical status | M55 Pocket mapping |
|---|---|---|---|
| FF, GG, HH | Three Console panel #3 assemblies | verified | Not implemented as physical panels |
| II | 961 Interface | verified | Not implemented |
| JJ | Console panel #2 | verified | Not implemented |
| KK | Console panel #8 | verified | Not implemented |

### Separate keyboard and power

- 951 Five Octave Keyboard Controller: identified as a separate cabinet in the 1974 brochure. The 27-key FM-1 keyboard is a different physical controller and must not be relabelled as a 951.
- 930 Power Supply: identified in the main lower console. It is not an audio module or patch node.

## Modules that must not be silently inserted into this System 55 baseline

The following modules are documented in other Moog systems/catalogues, but are not listed in the 1974 Synthesizer 55 instrument complement above:

- 907A Fixed Filter Bank: the 1974 Synthesizer 15 brochure identifies it as a Model 15 module. The Synthesizer 55 brochure lists the 914 Fixed Filter Bank instead.
- 923 Random Noise/Filter: the 1974 Synthesizer 15 brochure identifies this module with white/pink noise sources and separate lowpass/highpass filters. The Synthesizer 55 brochure lists 903A and separate lower-panel filters, not a 923.
- 904C Filter Coupler: documented in the 1967 900-series catalogue, but not listed in the 1974 Synthesizer 55 complement.
- 905 Reverberation Unit: documented in the 1967 catalogue, but not listed in the 1974 Synthesizer 55 complement.
- 912 Envelope Follower: documented in the 1967 catalogue and Smithsonian collection metadata, but not listed in the 1974 Synthesizer 55 complement.

This does not prove that these modules could never be installed as optional expansions. It means the 1974 standard System 55 layout must not show them as verified factory positions without separate evidence.

## Source details

1. 1974 Synthesizer 55 brochure, printed p.5: 36 instruments in two main consoles; separate 951 five-octave keyboard; lettered top/middle/bottom row layout; 903A white and pink noise sources; 914 fixed filter bank; 904A/904B; 921-series oscillators; 960/961/962; 992/993; 995/994; console panels.  
   https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf
2. 1974 Synthesizer 15 brochure, printed p.4: 907A Fixed Filter Bank and 923 Random Noise/Filter are specifically included in Model 15. 907A has ten bandwidth controls, half-octave divisions over 250–2800 Hz. 923 has white and pink noise outputs plus variable lowpass and highpass filters, 10–20,000 Hz.  
   https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-15.pdf
3. 1967 R. A. Moog Short Form Catalog, printed pp.14–15: 904C series/parallel coupling, 905 spring reverb, 907 filter-bank frequencies and 912 envelope-follower behavior.  
   https://moogfoundation.org/wp-content/uploads/1967-R.A.-Moog-Catalog.pdf

## Implementation rule for the Cabinet View

- Render the physical 1974 System 55 layout from the lettered brochure positions, not from the current web/model.js functional grid.
- Keep physical position, physical module identity, software engine mapping, and implementation status as separate fields.
- A physical module may be visible even when it has no active software port. Such a panel must be visibly informational/disabled, not silently connected to a different engine module.
- Repeated physical modules must remain distinct instances. Do not imply that one software VCA or EG implements all five physical 902s or all five 911s.
- Software additions (FM-1 sequencer, arpeggiator, generic effects, mixer/output abstractions) belong in a clearly separate software area, not in historical cabinet positions.
- All 27 FM-1 keys remain musical Note On/Off input. The separate 951 in the brochure is historical context, not permission to repurpose FM-1 keys.
