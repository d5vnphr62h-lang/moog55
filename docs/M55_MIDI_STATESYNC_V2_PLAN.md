# M55 MIDI StateSync v2 — Full Patch Design

**Status:** design proposal only. StateSync v1 is the implemented and host/target-validated 15-parameter slice. This document does not reserve additional MIDI CC numbers or claim v2 implementation.

## 1. Why v2 is separate

StateSync v1 synchronizes the existing CC40–54 parameter subset. A complete saved patch is materially larger and spans multiple structures:

- `m55_patch_t`: patch name, polyphony/octave/master, three oscillator wave/base/fine/PW/FM settings, LFO waveform/rate/PMD/AMD, noise mode/mix, legacy ADSR, dual 911 envelope parameters, VCF/VCA settings, glide, mixer levels and up to six typed cables.
- `m55_patch_aux_t`: sequencer settings and 16 patterns × 16 steps (note/gate/accent), arpeggiator settings, S960 rows/ranges/stages/clock/gate/root and FX configuration.
- `m55_saved_patch_t`: the DSP patch plus auxiliary state.

A raw C-struct dump is explicitly unsuitable: it would couple the wire protocol to ABI padding, compiler layout, float representation and enum sizes. v2 must use a canonical field-wise schema shared by C and JavaScript.

## 2. Canonical field inventory

The v2 serializer should cover the following active working-state fields. Names below follow the current C structures; this is a field inventory, not yet a wire-field-ID assignment.

| Domain | Fields |
|---|---|
| Patch metadata | `name[16]`, `poly_mode`, `octave_shift`, `master_gain` |
| Each of 3 VCOs | `wave`, `base_hz`, `fine_cents`, `pulse_width`, `fm_index`, `mix` |
| LFO | `wave`, `rate_hz`, `pitch_depth`, `amp_depth` |
| Noise | `mode`, `mix` |
| Legacy contour | `attack_s`, `decay_s`, `sustain`, `release_s` |
| EG-A and EG-B | each: `delay_s`, `attack_s`, `decay_s`, `sustain`, `release_s` |
| Filter/VCA | `cutoff_hz`, `resonance`, `vca_exponential`, `vca_base_gain` |
| Glide and cables | `glide_s`; 0–6 cable records with `src`, `dst`, `sig_type`, `amount`, `enabled` |
| Sequencer | `bpm`, `rate`, `gate_percent`, `swing_percent`, `pattern`, `kind`; 16 patterns, each with length and 16 note/gate/accent steps |
| Arpeggiator | `mode`, `octaves`, `rate`, `gate_percent`, `swing_percent`, `bpm`, `latch` |
| S960 | `rows[3][8]`, `ranges[3]`, `stage[8]`, `chain`, `clock`, `gate`, `root`, `row3_time` |
| FX | `drive`, `delay_mix`, `delay_time`, `delay_feedback`, `reverb_mix`, `reverb_decay` |

### Quantization rules to settle before codec implementation

- Enums and booleans: one 7-bit value with explicit bounds.
- Ratios and percentages: 14-bit unsigned linear fixed-point where the UI resolution benefits.
- Frequency/time ranges: 14-bit logarithmic or piecewise mapping with documented inverse and endpoint tests.
- Signed cable amounts and fine tuning: 14-bit offset-binary around the zero point.
- Sequencer note/gate/accent values: one 7-bit value each, with per-field validation.
- Patch names: strict 15-character ASCII for the first schema, or a separately versioned 7-bit-safe UTF-8 packing scheme. Never silently truncate a multibyte character.
- Every mapping must have a C/JS golden vector for min, max, midpoint, zero, invalid enum and round-trip tolerance.

## 2. State and persistence boundary

v2 should synchronize the active working buffer only.

- Receiving FullState updates RAM working state and the DSP patch queue at a safe render boundary.
- It must not call user-patch save functions or write flash.
- Preset identity may be reported as metadata, but remote state application must not silently overwrite factory slots 1–12, protected slot 13, user slots 14–16, or INIT RAM-only state.
- Saving remains an explicit local SAVE operation with existing slot protection and storage validation.
- Voice runtime, note ownership, event queues, transport connection state and diagnostics counters are not patch state and are excluded.

## 3. Proposed wire framing

Keep v1 unchanged on channel 16 inbound / channel 15 feedback. v2 should use a separately versioned chunk frame over CC messages, but the CC allocation below is provisional pending a complete collision audit of firmware, RemoteFM1, DAW mappings and all supported controllers.

| Provisional CC | Field | Purpose |
|---:|---|---|
| 60 | FRAME_BEGIN | Start one chunk frame |
| 61–62 | GENERATION | 14-bit patch generation |
| 63 | SCHEMA | FullState schema version |
| 64 | DOMAIN | DSP, cables, envelopes, FX, sequencer, arp or S960 |
| 65 | CHUNK_INDEX | Zero-based chunk index |
| 66 | CHUNK_COUNT | Number of chunks in the domain |
| 67 | PAYLOAD_LENGTH | Number of payload bytes, 0–52 |
| 68–119 | PAYLOAD | 7-bit-safe payload bytes |
| 120 | CRC7 | Frame integrity check |
| 121 | FRAME_COMMIT | Accept this complete frame |
| 122 | STATE_COMMIT | Atomically accept the complete multi-domain snapshot |

CC123 remains reserved for All Notes Off. Do not implement this allocation until the audit confirms no collision.

Each chunk repeats its header. The receiver stages chunks by source, generation, domain and index. It accepts a state only when every required chunk is present, every frame CRC passes, the schema is supported, the generation is fresh and STATE_COMMIT arrives before timeout. Duplicate identical chunks may be idempotent; conflicting duplicates invalidate the transaction.

## 4. Payload encoding

Use deterministic TLV or a fixed schema table; do not serialize native structs.

- Discrete enums and booleans use one 7-bit value with explicit range validation.
- Continuous values use documented fixed-point quantization. Prefer 14-bit values for parameters where 7-bit resolution is audibly coarse; specify linear/logarithmic mappings per field.
- Arrays carry explicit counts and stable ordering.
- Cable records carry source, destination, signal type, enabled flag and quantized amount.
- Sequencer data carries pattern count, each pattern length, then step note/gate/accent tuples.
- Patch names are length-prefixed 7-bit-safe text with a strict maximum of 15 payload characters.
- Unknown optional TLVs may be skipped; unknown required schema versions must reject the transaction.
- C and JavaScript must share golden vectors for every domain and boundary value.

## 4.1 Preliminary transfer and memory estimate

Using the field inventory above and an illustrative 14-bit representation for continuous values gives an approximate payload budget:

- DSP patch and six cable records: about 136 bytes.
- Sequencer settings plus all 16 × 16 note/gate/accent steps: about 791 bytes.
- Arpeggiator: about 8 bytes.
- S960 configuration: about 69 bytes.
- FX configuration: about 12 bytes.
- **Estimated FullState payload: about 1,016 bytes**, excluding TLV/header overhead.

At 52 payload bytes per chunk this is about 20 chunks. With seven header CCs, 52 payload CCs, one CRC CC and one frame-commit CC per chunk, the illustrative transfer is about 1,220 MIDI CC messages. At DIN MIDI's 31.25 kbit/s, a three-byte CC message occupies about 0.96 ms, so the theoretical wire time is roughly 1.2 seconds before BLE timestamp/packet overhead and scheduling gaps. This is an estimate, not a measured BLE or FM-1 transfer time.

Four independent 1,016-byte source staging buffers would require about 4.1 KiB before metadata and alignment. The current target build has substantial reported RAM headroom, but this estimate must be replaced with actual `sizeof`, encoded-size and PI32v2 link-map measurements before implementation. Consider a single transaction owner lock if concurrent multi-source staging proves unnecessary; never allow cross-source chunk mixing.

## 5. Generation, ownership and recovery

- Preserve the v1 modulo-14-bit freshness rule, but v2 should add a boot/session epoch so a device reboot cannot be mistaken for an old generation within an otherwise still-open MIDI port.
- A transaction belongs to one source. USB, BLE-host, BLE-device and TRS input must never share partial chunk state.
- On timeout, disconnect, malformed header, CRC failure, missing chunk or conflicting duplicate, discard the entire staged state. Never apply partial domains.
- On stale generation, return the authoritative current generation and request a fresh FullState exchange; do not silently overwrite newer device state.
- FullState serialization and chunking run outside the audio callback. The audio thread receives one bounded patch/aux update at a safe boundary.
- Rate-limit large BLE transfers and coalesce repeated host edits so only the newest complete snapshot is sent after the current transaction resolves.

## 6. Required audit before assigning v2 CCs

1. Enumerate every firmware CC consumer/emitter and channel.
2. Enumerate every RemoteFM1 control, learned mapping, DAW map and existing custom CC use.
3. Confirm channel-15 feedback and channel-16 inbound remain collision-free.
4. Confirm the selected USB/BLE output path, reconnect behavior and MIDI packet capacity.
5. Confirm the maximum encoded FullState size and worst-case BLE transfer time.
6. Confirm staging-buffer RAM and stack budgets on PI32v2 before implementing multi-source buffers.

## 7. Implementation sequence

1. **Schema and collision audit:** publish a field inventory, quantization tables, maximum payload size and CC reservation decision.
2. **Codec first:** implement C and JavaScript encoders/decoders with golden vectors, CRC tests and round-trip tests. No firmware mutation yet.
3. **Firmware receiver/emitter:** add bounded per-source chunk staging, timeout and atomic apply; retain v1 compatibility.
4. **FM1LINK transport:** negotiate v2, send/receive chunks, handle generation/session ACKs and reconcile stale state.
5. **UI integration:** mirror all patch domains while suppressing echo; keep persistence actions explicit.
6. **Validation:** host C/JS parity, malformed/interleaved packet tests, PI32v2 size audit, exact-package recovery audit, then physical USB/BLE tests.

## 8. Acceptance criteria

- C → JS → C round-trip preserves all supported patch and auxiliary fields within documented quantization tolerance.
- Corrupt, missing, reordered, duplicate-conflicting, stale and timed-out chunks never partially mutate active state.
- USB/BLE interleaving cannot cross-complete transactions.
- Device and browser converge after local edits, host edits, reconnect and device reboot.
- No note, encoder, panel LED, CC123, preset-slot or stock V16 behavior regresses.
- FullState receive does not persist data; factory/user/INIT slot protections remain intact.
- Target RAM, image and runtime budgets are recorded, and hardware behavior is explicitly tested before release.

