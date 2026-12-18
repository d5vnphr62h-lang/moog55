# System 55 source-grounded design templates

These files are **design templates**, not factory presets and not user-slot contents. They live outside `patches/`, so the 12 protected factory assets and four user slots are unchanged. M55 INIT remains a separate working buffer.

## Source and adaptation policy

Primary source: [Behringer SYSTEM 55 Quick Start Guide](https://mediadl.musictribe.com/media/PLM/data/docs/P0ESS/SYSTEM-55_QSG_EN-2.pdf).

The guide's stated topology and settings are kept separate from reconstruction choices. The current engine represents only its existing VCO, MIX, 904A, VCA, LFO and two 911-inspired contour paths. Unsupported modules are omitted from the node graph; they are not drawn as if they work.

## Templates

### EXP LEAD 1

Source facts: three 921B oscillators are mixed into a 904A LPF and 902 VCA. The guide also describes two 911 EGs, a 911A delay, a third 911 EG, a second 902 VCA and a delayed vibrato path that fades in after at least two seconds while a note is held.

Adaptation: three VCOs, MIX, 904A, one VCA, EG-A filter contour and EG-B amplitude contour. The 911A/third-EG/second-VCA chain and delayed fade-in are omitted. LFO pitch depth is left at zero and exposed as a macro for manual experimentation; this is not the original delayed-vibrato behavior.

### EXP LEAD 2

Source facts: detuned 921B oscillators, a 921 sine LFO in Sub mode, a main 904A low-pass path and a quieter 923 band-pass path. The guide recommends a more sustained main 911 contour and a shorter, quieter second contour.

Adaptation: two detuned VCOs, sine LFO pitch modulation, 904A, EG-A filter contour and EG-B amplitude contour. The 923 band-pass and separate second VCA are omitted. The resulting template is a single-path lead, not a dual-layer recreation.

### PERC LEAD

Source facts: two square-wave 921B oscillators with PWM and slight detuning, 904A/923 filter paths, two 902 VCAs and two 911 EGs. The guide describes separate tuned and untuned percussive layers, including pink noise through a 904B high-pass path.

Adaptation: two square VCOs with static pulse-width values, slight detuning, MIX, 904A, one VCA, EG-A filter contour and EG-B amplitude contour. Dynamic PWM, the 923 HPF/LPF, second VCA and separate pink-noise transient path are omitted. No unsupported high-pass or extra VCA nodes are fabricated.

## Runtime status

- These JSON files validate against the current schema-2 model but are not loaded into the 12+4 runtime patch bank.
- They do not consume or pre-fill USER 1–4.
- They are source-grounded reconstruction starting points, not historical circuit-exact patches.
- To make them selectable in the player, a separate explicit import workflow is still required.
