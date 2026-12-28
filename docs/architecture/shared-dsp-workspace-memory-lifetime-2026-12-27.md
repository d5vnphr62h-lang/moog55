# M55 — shared DSP workspace and stereo memory review

Date: 2026-12-27
Status: Documentation/design note only. No firmware or WebPlayer code changed.

## Evidence classification

- **PROVEN — source-inspected (Plaits reference only):** Plaits uses a 16 KiB BufferAllocator and resets it before each registered engine's Init. Source: https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/plaits.cc and https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/dsp/voice.cc.
- **DERIVED:** that pattern reuses the allocator address space across engine initialization calls. Plaits separately stores its main and auxiliary signal buffers.
- **HYPOTHESIS / PROPOSED (M55):** M55 may be able to share scratch between mutually exclusive synthesis modes or sequential processing phases.
- **NOT PROVEN:** that M55 has such mutually exclusive phases today, that a single arena is safe, or that it would reduce peak RAM.

## M55 applicability — hypotheses, not findings

Potential candidates to inspect in M55 source:
- temporary workspace belonging to mutually exclusive synthesis modes;
- optional algorithm/table construction scratch;
- temporary conversion buffers used by sequential processing stages.

These are candidate categories only. No current M55 allocation has yet been proven eligible for arena reuse.

Do not share by default:
- simultaneously sounding voices' oscillator, envelope, filter and modulation state;
- state required across audio blocks;
- L/R output buffers that are live for the same block;
- DMA/I2S buffers, transport queues, MIDI event queues or memory shared with another core/ISR;
- persistent preset/user data.

M55's configured polyphony means a single global engine arena cannot replace all per-voice state. The exact current voice count, memory footprint and buffer lifetimes must be confirmed from the relevant candidate source before calculating a budget.

## Stereo memory accounting — arithmetic only

For block length N:
- planar float L/R: 2 × N × 4 bytes;
- interleaved float stereo: 2 × N × 4 bytes;
- planar int16 L/R: 2 × N × 2 bytes.

These are payload calculations, not measured M55 RAM use. Planar versus interleaved does not inherently reduce payload RAM. Savings are possible only if the actual downstream API can write directly into the final layout and eliminate an intermediate buffer/copy. Actual DMA and target ownership remain **UNKNOWN / HARDWARE-PENDING**.

## Required M55 evidence

1. Inspect the exact candidate C and WebPlayer source; enumerate every persistent, per-voice, block, stereo, DMA and temporary allocation.
2. Label each buffer's first write, last read, owner, concurrency and lifetime.
3. Calculate peak live bytes at maximum polyphony with stereo and all supported features enabled.
4. Identify any non-overlapping scratch phases and calculate their high-water mark.
5. Add host tests for exact-fit, overflow, voice concurrency, engine/mode switching and alias/lifetime violations.
6. Measure target RAM and audio timing before/after any future implementation.

Do not copy Plaits' 16 KiB size. No M55 arena size or RAM saving is currently established. This note does not authorize implementation, merge or flashing.
## Exact M55 candidate source inventory

Inspection baseline: PR #150 branch `claude/m55-fw-candidate-2026-12-27`, HEAD `c8ba607818dc3a684097283626dd0fc5761bc087`. Source-inspected only; no physical target RAM measurement is claimed.

### Proven persistent allocations and fixed sizes

- `firmware/app/app.h`: `APP_BLOCK` is 256 frames.
- `firmware/app/app.c`: one static `m55_engine_t engine` and two static planar `float[APP_BLOCK]` render buffers are allocated in `PLAT_POOL`. The two stereo render buffers therefore account for exactly `2 × 256 × 4 = 2,048` bytes.
- `engine-c/m55_dsp.h`: `m55_engine_t` embeds all eight `m55_voice_t` states, the 128-entry event ring, eight patch-queue entries, four FX-queue entries, and persistent delay/reverb state. These are not transient scratch allocations and cannot be overlaid by a shared arena while the engine is live.
- `engine-c/m55_dsp.h`: the fixed mono delay array is `int16_t[57,601]`, exactly **115,202 bytes**.
- `engine-c/m55_dsp.h`: the six reverb arrays contain 1,493 + 1,601 + 1,747 + 1,867 + 225 + 556 = **7,489 float samples**, exactly **29,956 bytes**.
- The delay plus the six reverb arrays therefore occupy **145,158 bytes** of explicitly sized persistent DSP state, before voice state, patch/FX queues, counters, alignment and other engine fields.
- `firmware/app/app.c` renders each block through both left and right buffers and then copies/scales both channels into the platform's interleaved output. Both planar buffers are simultaneously live for the render block.

### Derived consequences

- The 145,158-byte delay/reverb subtotal is persistent effect state, not reusable workspace. Any arena proposal that overlaps it would corrupt state across audio blocks.
- The 2,048-byte planar L/R scratch is live during the same render call and cannot be reused as a single-channel temporary during that call without changing the DSP/output contract.
- The engine also contains per-voice and queued patch/event state. The exact complete `sizeof(m55_engine_t)` and full target RAM footprint are not established by the source excerpts above; compiler ABI, nested module-state sizes, alignment and platform pool placement must be included before publishing a total.
- A global shared arena cannot replace the eight simultaneous voice states. Mutually exclusive one-time initialization or offline conversion scratch remains a candidate only if its actual source lifetime is demonstrated.

### Not proven / outstanding

- No target `sizeof(m55_engine_t)` measurement or linker-map subtotal has been captured for this exact candidate in this note.
- No measured free SRAM, stack high-water, DMA buffer allocation total or runtime peak is established.
- No evidence yet demonstrates a current M55 scratch allocation with a non-overlapping lifetime suitable for arena reuse.
- These source facts do not establish that enabling eight-voice polyphony plus stereo effects meets the PI32v2 audio deadline.

### Next exact accounting step

Obtain the exact target compiler's `sizeof`/map output for `m55_engine_t`, `m55_voice_t`, `m55_patch_t` and nested module states; reconcile it with `.bss`, `.data`, stack, platform/DMA pools and the static 145,158-byte effect-state subtotal. Keep the two stereo block buffers and all persistent per-voice/effect state outside any proposed scratch arena.
## Cross-project audit applicability boundary

Cross-project audit governance (2026-12-27):
- Transferable principles to inspect: bounded buffers/reassembly, explicit memory and concurrency ownership, no unsafe heap use in ISR/audio callbacks, validate before processing/commit, ACK only after application commit, explicit error classes and counters.
- These are review prompts, not confirmed M55 defects or automatic requirements. Verify each against the exact M55 transport and firmware source.
- Interspecs-specific manufacturer ID, frame format, DATA/ACK/NACK codes, cache/rejected-slot rules, payload size and stop-and-wait behaviour do not apply unless M55 explicitly adopts that protocol. M55's own protocol/DSP contracts remain authoritative.
- A defect found in Interspecs JavaScript/Android test code is not an M55 finding without an independent M55 source-level reproduction.
- No implementation, merge, flash or licence change is authorized by this audit note.
