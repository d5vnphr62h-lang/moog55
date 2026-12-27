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