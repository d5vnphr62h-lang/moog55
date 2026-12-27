# M55 — shared DSP workspace and stereo memory review

Date: 2026-12-27
Status: Documentation/design note only. No firmware or WebPlayer code changed.

## Finding from Plaits

Mutable Instruments Plaits uses one 16 KiB arena and resets a bounded BufferAllocator before initializing each registered synthesis engine. Engine-specific scratch allocations therefore overlap because only one selected engine renders at a time. This is a useful lifetime-based memory optimization, not a general rule that all synth state can be shared.

## M55 applicability

**Potentially applicable:** temporary workspace belonging to mutually exclusive synthesis modes, optional algorithms, table construction, or sequential processing stages—provided the source proves they are never live concurrently.

**Not safely shareable by default:**
- state for simultaneously sounding voices (oscillator phase, envelope/filter state, modulation history);
- any state required across audio blocks;
- left and right output buffers that are live for the same block;
- DMA/I2S-owned buffers, transport queues, MIDI event queues, or buffers shared with another core/ISR;
- preset/user data that must survive engine changes.

M55 is polyphonic (up to its configured voice limit), so a Plaits-style single engine arena cannot be applied to all per-voice state. It may still be useful inside a mutually exclusive engine implementation, but that must be established from the actual firmware architecture.

## Stereo memory accounting

For block length N:
- planar float L/R: 2 × N × 4 bytes;
- interleaved float stereo: 2 × N × 4 bytes;
- planar int16 L/R: 2 × N × 2 bytes.

Planar versus interleaved does not inherently reduce payload RAM. Savings can arise only if the downstream hardware/API supports writing directly into the final layout, eliminating an intermediate copy or conversion buffer. Keep output/DMA lifetime explicit; do not overlay it with engine scratch while the consumer still owns it.

## Proposed review sequence

1. Inventory current C firmware and WebPlayer allocations; separate persistent voice state, block I/O, stereo output, DMA, and temporary scratch.
2. Build a maximum-concurrency budget at full polyphony and stereo enabled.
3. Identify only sequential/non-overlapping scratch phases as candidates for one fixed arena.
4. Add allocator high-water, allocation-failure, and owner/lifetime assertions in host tests.
5. Compare measured peak RAM and audio timing before/after; reject any change that adds audio-thread allocation or risks underrun.

Do not copy Plaits' 16 KiB size. Determine M55's arena size from the target RAM map and measured worst-case usage. This note does not authorize implementation, merge, or flashing.