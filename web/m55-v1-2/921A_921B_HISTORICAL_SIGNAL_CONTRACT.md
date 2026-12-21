# 921A / 921B historical signal contract — evidence note

Date: 2026-12-21
Scope: Historical 1974 Moog 921A Oscillator Driver / 921B Voltage Controlled Oscillator brochure, compared with the isolated M55 v1.2 prototype registry.

## Primary source

Bob Moog Foundation, *921A Oscillator Driver / 921B Voltage Controlled Oscillator* (1974 brochure):
- Overview and control-panel description: https://moogfoundation.org/wp-content/uploads/1974-921A-1.pdf
- Page 1: four simultaneous waveforms and broad system-level statement about exponential and linear voltage control.
- Page 2: 921A driver functions; 921B's individual AC MODULATE and DC MODULATE inputs; phase-lock sync input receives a reference oscillator signal.
- Page 4: 921B pin assignments, output count, AC/DC modulation equations, sync nominal level, and 921A rear-connector control outputs.

Related primary/system context: Bob Moog Foundation, *1974 Synthesizer 15* brochure:
https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-15.pdf

## Evidence-backed contract

### 921B waveform outputs

The 921B has four simultaneously available waveform outputs:
- Sine
- Triangle
- Rectangular
- Sawtooth

The brochure assigns four output pins (9, 11, 12, 16) and specifies the nominal output level. These are oscillator waveform outputs, therefore AUDIO in the M55 signal taxonomy. The prototype registry currently has only saw, pulse, and triangle; sine is missing. The name `out_pulse` is an acceptable internal alias only if the documentation maps it explicitly to the historical rectangular waveform.

### 921B frequency modulation

The 921B's individual front-panel frequency-control inputs are:
- DC MODULATE: linear frequency modulation; DC-coupled and preserves the DC component, supporting pitch offset as well as linear FM.
- AC MODULATE: same linear modulation equation, but AC-coupled / attenuated below 5 Hz to remove DC offset, supporting vibrato/AC FM.

The brochure gives the equation `F = Fo (1 + Vm)` for DC modulation and states that AC modulation uses the same equation except for the low-frequency blocking. The 1974 Synthesizer 15 brochure independently describes the 921B AC/DC-coupled frequency inputs as linear response.

Therefore both 921B modulation ports should be modeled as CV inputs with distinct coupling semantics `LINEAR_AC` and `LINEAR_DC`. The current registry's planned status for DC mode does not reflect the documented physical input's existence; implementation status in software remains a separate project decision.

### 921A driver and exponential control

The 921A provides master control for associated 921B oscillators and exposes two internal control-voltage bus outputs at the rear connector, distributed to associated 921Bs through the wiring harness:

- Frequency Control Output, pin 5: scale factor `-0.500 × input sum`, i.e. a driver-side scale of `-0.5 V/oct`.
- Rectangular Width Output, pin 6: scale factor `-0.250 × input sum`.

The 921A input/adders provide the pitch-control summing function (specified span ±6 octaves / ±12 semitones). In combination with the 921B oscillator system, this produces the system's 1 V/octave pitch response. The brochure's overview describes exponential and linear voltage control at the combined 921A/921B system level; this must not be restated as a separate `out_fm_exp_cv` output on the 921A. Describe it as the driver-side pitch bus and the system-level pitch response. Do not assign the exponential conversion to a fictional third driver output.

The detailed panel description distinguishes the 921A's pitch-control inputs/adders from the 921B's individual linear AC/DC FM inputs. The 921B AC input is AC-coupled (DC offset removed; vibrato/AC FM use), while the DC input preserves the DC component (offset and linear FM use). Both are linear frequency modulation inputs; they differ in coupling, not signal type.

Therefore do not represent system-level exponential frequency response as a third ordinary 921B front-panel FM input or as a third 921A output. Model the two 921A rear-connector buses as `pitch_cv` (pin 5) and `pwm_cv` (pin 6), and preserve the internal driver-to-oscillator relationship as a distinct connection/contract.

The current prototype's `921A_DRV.out_fm_exp_cv` is not supported by the detailed rear-connector pin assignment and should be removed from the candidate contract. The exponential/1 V-octave statement belongs to the combined driver/oscillator architecture, not to an additional output port.

### 921B synchronization input

The 921B SYNCH IN receives the waveform from another oscillator. The brochure specifies a nominal input level of -4 dBm and describes phase-locking to harmonics or sub-harmonics of the reference signal. It is not described as a generic gate or trigger.

For a first-order M55 routing model, classify the signal arriving at SYNCH IN as AUDIO (oscillator waveform), with a semantic purpose such as `SYNC` / `PHASE_LOCK_REFERENCE`. If the architecture needs to distinguish synchronization from ordinary audio, add a dedicated semantic tag or signal subtype; do not silently treat it as a generic TRIGGER.

## Registry comparison (branch baseline)

Current 921B:
- Outputs: saw AUDIO, pulse AUDIO, triangle AUDIO; missing sine.
- Inputs: pitch CV, linear AC CV, linear DC CV (planned), exponential CV, sync TRIGGER, PWM CV.
- The linear AC/DC inputs are consistent with the historical signal family, but the DC capability flag is a software status, not a hardware fact.
- The exponential input on the 921B is not supported by the detailed 921B panel specification; exponential control belongs to the 921A driver path.
- Sync as TRIGGER does not represent the documented oscillator waveform reference.

Current 921A:
- Registry lists three CV outputs (master, PWM, exponential FM).
- Brochure identifies two internal driver outputs (pitch and rectangular-width control) and three exponential frequency-control INPUT jacks on the 921A.
- The registry's third `out_fm_exp_cv` should not remain as-is without a new, explicit architectural justification.

## Recommended modeling decisions

1. Add the missing 921B sine AUDIO output.
2. Keep all four waveform outputs AUDIO; map pulse to rectangular in user-facing documentation.
3. Keep 921B AC and DC FM as separate CV inputs with LINEAR_AC and LINEAR_DC coupling.
4. Remove or redesign the 921B exponential FM input; represent exponential frequency control on the 921A input side.
5. Replace the generic TRIGGER classification for 921B sync with AUDIO plus explicit sync semantics/capability (for example `sync_source` or `phase_lock_eligible`). Reject GATE/TRIGGER-to-SYNC routes; do not implicitly promote them. Keep STRONG/OFF/WEAK as synchronization metadata/parameter, not as cable types.
6. Model exactly two 921A internal bus outputs: `pitch_cv` (rear pin 5, -0.5 V/oct driver-side scale) and `pwm_cv` (rear pin 6, -0.25 × input sum). Keep the 921A input/adders and the combined system's 1 V/oct response conceptually distinct from those two outputs.
7. Do not equate historical hardware existence with software implementation readiness. Keep `capability` as a software maturity flag and document it independently.

## Explicit non-claims

- This note does not specify exact runtime DSP algorithms or scaling beyond what the brochure states.
- It does not decide the final names of internal ports.
- It does not assert that every historical panel feature is implemented in the simulator.
- It does not change the production registry or firmware.


## Audit follow-up tests required before registry proposal

- Negative: a GATE or TRIGGER source must not route to the 921B phase-lock SYNC input.
- Negative: a 921B pitch-control input must reject a second simultaneous driver-bus source; one 921B must not be double-driven through the same single-source pitch input.
- Positive/negative coupling checks: AC FM accepts only `LINEAR_AC`; DC FM accepts only `LINEAR_DC`; wrong coupling and multiple sources on either single-source FM input must fail.
- CI remains pending/unverified until a concrete GitHub Actions run ID and its logs are inspected. No green status is implied by workflow-file presence.
