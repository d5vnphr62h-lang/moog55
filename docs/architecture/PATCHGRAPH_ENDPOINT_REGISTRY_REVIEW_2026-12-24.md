# PatchGraph typed endpoint registry — review proposal

**Date:** 2026-12-24  
**Status:** review proposal only; no numeric module/port IDs frozen  
**Related:** PR #134 (Draft), PatchGraph Contract v1.1, Runtime Integration Proposal  
**Engine dependency candidate:** PR #129 head `b3e14778434032dc74e7657f7f670bc6166ebb93`

This document prepares the typed endpoint registry review required before production renderer work. It does not change the owner-approved v1.1 validator contract, the existing legacy enum values, or any factory preset.

## 1. Baseline and constraints

The registry must satisfy all of the following:

- Preserve every existing numeric `m55_src_t`, `m55_dst_t`, JS `SRC` and `DST` value. New legacy enum values, if any, are append-only.
- Give every graph endpoint a unique uint16 port ID. Source and destination enum namespaces must never be treated as one shared ID namespace.
- Give every graph module a stable uint16 module ID. The proposed module order in the runtime integration proposal (VCO1, VCO2, VCO3, NOISE, MIX, VCF, EG, LFO, VCA, FX, KBD, SEQ, S960, ARP, OUT) remains a candidate list, not an approved numeric mapping.
- Keep signal type, direction, scope, fan-in, aggregation and any legacy adapter semantics explicit.
- Keep the 12-cable limit across the complete patch, including modulation and audio cables.
- Preserve CV/GATE/TRIGGER and legacy audio-rate modulation semantics. Only the new main audio path becomes fully cable-driven.
- Do not include FX in the first executable graph until both C and JS have equivalent FX processing.
- Do not alter the 13 protected factory JSON files or their source-hash manifest.

## 2. Existing legacy cable IDs on the PR #129 integration candidate

The following IDs are read from `engine-c/m55_dsp.h` on PR #129's integration branch. These are existing persisted/runtime values and must not be renumbered.

### 2.1 Sources

| Existing value | Legacy source | Existing use |
|---:|---|---|
| 0 | VCO1.OUT | Per-voice oscillator tap |
| 1 | VCO2.OUT | Per-voice oscillator tap |
| 2 | VCO3.OUT | Per-voice oscillator tap |
| 3 | LFO.OUT | Global LFO |
| 4 | EG1.OUT | Per-voice envelope A |
| 5 | NOISE.OUT | Global noise generator |
| 6 | VCF.OUT | Per-voice filter output |
| 7 | TRIG1 | Voice trigger source |
| 8 | EXT1 | Global external CV |
| 9 | EXT2 | Global external CV |
| 10 | EG2.OUT | Per-voice envelope B; appended in the current M55 engine |

### 2.2 Destinations

| Existing value | Legacy destination | Signal type / behavior |
|---:|---|---|
| 0 | VCO1.1V/OCT | CV pitch |
| 1 | VCO1.LIN.FM | AUDIO-rate modulation |
| 2 | VCO2.1V/OCT | CV pitch |
| 3 | VCO2.LIN.FM | AUDIO-rate modulation |
| 4 | VCO3.1V/OCT | CV pitch |
| 5 | VCF.CUTOFF | CV and existing AUDIO/GATE/TRIGGER modulation rules |
| 6 | VCA.GAIN | CV and existing AUDIO/GATE/TRIGGER modulation rules |
| 7 | LFO.RATE | Global rate control; existing voice-derived sources use voice 0 |
| 8 | VCO1.PWM | CV |
| 9 | VCO2.PWM | CV |
| 10 | VCO3.PWM | CV |
| 11 | VCO3.LIN.FM | AUDIO-rate modulation; appended |
| 12 | VCO2.SYNC | TRIGGER; VCO1 is the only source |
| 13 | VCO3.SYNC | TRIGGER; VCO1 or VCO2 is the source |

PR #125 remains Draft and unmerged. PR #129 contains its integration candidate; the Option 2 renderer must be based on the exact accepted dependency commit, not assume the current PR #134 branch already includes it. The current M55 integration branch's exact `m55_dsp.h` and AudioWorklet enums were rechecked on 2026-12-28; the table above includes the appended EG2, VCO3 LIN-FM and VCO2/VCO3 sync identifiers. These are legacy cable IDs, not graph port IDs.

## 3. Separate the main audio bus from legacy modulation

A critical semantic distinction is required: the legacy enum `M55_SIG_AUDIO` does not always mean a main audio-bus cable.

Examples from the existing compatibility contract:

- VCO output → VCO1/VCO2 linear-FM input is audio-rate modulation.
- VCO/Noise/VCF sources → VCF cutoff or VCA gain can be audio-rate modulation.
- These routes are not the same as VCO → MIX → VCF → VCA → OUT audio routing.

Therefore the typed registry must identify endpoint semantics, not infer the render operation from `signalType` alone.

**Proposed separation:**

1. The new PatchGraph audio renderer executes only explicit main-bus endpoints: MIX.IN1–IN4, MIX.OUT, VCF.IN/OUT, VCA.IN/OUT and OUT.IN.
2. Existing pitch, PWM, FM, cutoff, gain, LFO-rate, GATE and TRIGGER routes continue through the existing modulation/control path and retain their current scaling and ownership semantics.
3. The adapter maps a legacy cable tuple `(src enum, dst enum, signal type)` to the exact typed endpoint identity. It must not reinterpret a legacy modulation destination as an audio-bus input.
4. Both engines use the same registry and adapter fixtures. The graph renderer must not execute a modulation edge a second time as an ordinary audio-bus edge.

This is the recommended implementation boundary for preserving R-03. It is not a request to change any existing modulation behavior.

## 4. Proposed main audio endpoint inventory

No numeric port IDs are assigned in this review document.

| Endpoint | Direction | Scope | Fan-in | Aggregation | Notes |
|---|---|---|---:|---|---|
| VCO1.OUT (AUDIO bus) | OUT | PER_VOICE | — | — | Separate from CV/FM aliases |
| VCO2.OUT (AUDIO bus) | OUT | PER_VOICE | — | — | Separate from CV/FM aliases |
| VCO3.OUT (AUDIO bus) | OUT | PER_VOICE | — | — | Separate from CV/FM aliases |
| NOISE.OUT (AUDIO bus) | OUT | GLOBAL | — | — | Broadcast to per-voice destinations |
| MIX.IN1 | IN | PER_VOICE | 1 | NONE | Attenuated by mix[0] only when connected |
| MIX.IN2 | IN | PER_VOICE | 1 | NONE | Attenuated by mix[1] only when connected |
| MIX.IN3 | IN | PER_VOICE | 1 | NONE | Attenuated by mix[2] only when connected |
| MIX.IN4 | IN | PER_VOICE | 1 | NONE | Attenuated by noiseMix only when connected |
| MIX.OUT | OUT | PER_VOICE | — | — | 984 sum, retaining sum/3 |
| VCF.IN | IN | PER_VOICE | 1 | NONE | No cable means exact zero |
| VCF.OUT | OUT | PER_VOICE | — | — | Per-voice filter output |
| VCA.IN | IN | PER_VOICE | 1 | NONE | No cable means exact zero |
| VCA.OUT | OUT | PER_VOICE | — | — | Per-voice VCA output |
| OUT.IN | IN | GLOBAL | 1 | VOICE_SUM | Only explicit per-voice incoming bus edges are summed |

The 984's four channels are the intended summing mechanism. Two cables to the same MIX input remain rejected by default; different MIX inputs sum inside the 984. The owner-approved `mix[]` and `noiseMix` values are channel attenuators, not cable creators. The existing `sum / 3` factor remains for the first parity release.

## 5. Scope review

| Module / endpoint family | Proposed scope | Rationale |
|---|---|---|
| VCO1/2/3 audio outputs | PER_VOICE | Oscillator state and note ownership are voice-local |
| EG1 output | PER_VOICE | Envelope state is stored per voice |
| NOISE output | GLOBAL | Current noise generator is engine-global |
| LFO output and LFO.RATE | GLOBAL | Current LFO phase/rate are engine-global |
| EXT1/EXT2 | GLOBAL | External CV values are engine-level |
| MIX, VCF, VCA audio endpoints | PER_VOICE | Preserve independent voice processing state |
| OUT.IN | GLOBAL / VOICE_SUM | Explicitly combines per-voice VCA outputs |

### 5.1 Legacy voice-0 tap at LFO.RATE

The current C engine explicitly documents that LFO is global and voice-derived modulation sources routed to LFO.RATE use voice 0 as the global modulation tap. The owner-approved v1.1 graph contract otherwise rejects PER_VOICE → GLOBAL except at a registry-declared VOICE_SUM destination.

Do not silently remove or change this legacy behavior. The recommended separation in section 3 keeps LFO.RATE modulation in the legacy control-routing path rather than treating it as a new audio-bus graph edge. If the implementation instead wants all legacy control cables inside the generic graph validator, it must introduce and review an explicit typed representation of this voice-0 tap; it must not add an undocumented exception to v1.1.

## 6. Typed registry design requirements

Before assigning numeric IDs, the review should confirm:

1. One canonical module ID per physical/logical module instance family, with stable numeric ordering.
2. Unique port IDs for each direction + signal type + semantic endpoint. A physical output that can be used as AUDIO, CV, GATE or TRIGGER may need distinct typed aliases.
3. A documented mapping from each existing legacy source/destination/type tuple to its typed graph endpoints.
4. No collision between legacy source IDs, legacy destination IDs and graph port IDs.
5. Explicit scope and aggregation on every endpoint.
6. Explicit per-input fan-in policy; mixer channels are distinct single-cable inputs.
7. A single JSON registry source from which the JS registry and C header/table can be generated or verified.
8. Shared positive and negative fixtures for every legacy cable tuple and every new main-audio endpoint.
9. Append-only rules for all published module and port IDs.
10. A test proving that legacy modulation is applied once, and only once, while main-audio edges are executed only by the graph renderer.

## 7. Fail-closed patch activation and ownership

The current legacy `m55_engine_try_set_patch()` calls `sanitize_patch()` before queueing. That sanitizer truncates over-capacity cable arrays and removes disabled or incompatible cables. This is unsuitable as the validation boundary for the new graph.

The new activation path must:

1. Inspect the original cable_count and cable records before any truncation or filtering.
2. Reject a cable_count above 12, invalid endpoint mapping, incompatible signal type, invalid fan-in or scope, or graph cycle with a structured error.
3. Build the immutable compiled patch and graph plan on the control thread.
4. Preserve source cable indices so the renderer can read amount/gain from the original cable records.
5. Publish only a fully validated compiled patch through bounded SPSC ownership.
6. Perform no allocation, sorting, validation or migration in the audio callback.

The compiled plan's memory must be measured before choosing whether it is embedded in each queued patch or stored in an engine-owned double buffer. The queue currently has eight patch slots; do not assume the added graph state is free.

## 8. Review status and next action

- The endpoint inventory and scope table above are proposals, not a frozen registry.
- Numeric module IDs 1–15 from the parent runtime proposal are not approved by this document.
- Numeric port IDs are deliberately unassigned.
- R-01 through R-04 remain owner-approved as recorded in the parent proposal.
- R-05 remains pending until this registry, including typed legacy aliases, is reviewed.
- PR #125, #128 and #129 remain untouched; PR #134 remains Draft and unmerged.
- No factory preset, main branch, licence, firmware or hardware was changed.

**Next review gate:** approve the semantic endpoint inventory and legacy/audio-bus separation first; only then assign and freeze numeric module/port IDs and implement the C/JS adapter.
