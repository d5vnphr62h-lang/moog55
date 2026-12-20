# Android audio real-time lessons from Harbor (external reference)

**Date:** 2026-12-20  
**Scope:** Architecture and measurement lessons for M55 Pocket. This is an external reference observation, not a test of the M55 engine and not a finding about physical FM-1 hardware.

## Source test

A Harbor / Felucca 1.8.5 session was run on a Nubia Z2462N (UMS9620), Android 16 (API 36), using the phone speaker.

Reported configuration:
- Emulated clock: 200 MHz after automatic downshift (boot initially reported 240 MHz).
- JIT: enabled.
- Output: phone speaker, 48 kHz, burst 480 frames, buffer 1,920 frames (40 ms at 48 kHz), exclusive mode off.
- Reported lead: 2,048 frames.
- Reported speed over the final 30 seconds: approximately 1.28–1.33× real time.
- Reported load: approximately 75–79%.
- AAudio xruns: 0.
- MIDI bytes dropped: 0.
- Dropped frames: 2,749,977 at report end; the counter rose by roughly 44,541–44,982 per second.
- The UI reported that sound drops out even with a larger buffer.

This is evidence of audible/engine-side starvation in that Harbor session, despite zero AAudio xrun reports. It does **not** establish that the Nubia is generally too slow, nor does it establish any physical FM-1 limitation.

## Important interpretation

Harbor's engine source distinguishes its emulation worker, internal output ring, and Android audio callback. When the emulation worker does not keep the internal ring supplied, the output side can emit silence even if Android's AAudio layer itself reports no xrun. Therefore, zero AAudio xruns must not be treated as proof of uninterrupted audio.

The source computes its displayed speed using emulated-time progress divided by accumulated worker busy time. This is a useful compute-throughput indicator, but it is not by itself a wall-clock guarantee that audio is produced before every playback deadline. A value above 1× can coexist with starvation if scheduling gaps, buffering, or workload bursts prevent timely ring-buffer replenishment.

Relevant Harbor source inspected:
- [Engine worker, ring-buffer fill, starvation and speed accounting](https://github.com/markterm/harbor/blob/7fd7b2810a115a40c2b8025d1ff106f8ef668073/native/harbor-engine/src/engine.rs)
- [Android audio output path](https://github.com/markterm/harbor/blob/7fd7b2810a115a40c2b8025d1ff106f8ef668073/native/harbor-jni/src/audio.rs)
- [Audio and performance UI](https://github.com/markterm/harbor/blob/7fd7b2810a115a40c2b8025d1ff106f8ef668073/app/src/main/kotlin/com/markwhite/harbor/ui/screens/AudioScreen.kt)

## M55 design implications

These are general real-time audio engineering lessons; no Harbor code is proposed for copying into M55.

1. **Separate compute throughput from deadline compliance.** Report wall-clock render ratio and deadline misses independently. Do not label an engine real-time merely because its average compute ratio exceeds 1×.
2. **Measure each buffering boundary independently.** Track DSP/render-worker starvation, internal ring-buffer low-water marks, callback underruns, and OS audio xruns as distinct counters.
3. **Use bounded render blocks and predictable scheduling.** Avoid unbounded work, blocking locks, allocation, file I/O, or logging on the audio callback. Keep control/MIDI work from delaying the audio producer.
4. **Report latency in time units as well as frames.** For example, 1,920 frames at 48 kHz is 40 ms; 480 frames is 10 ms. Record sample rate, callback burst, ring capacity, current fill, and target lead together.
5. **Treat clock scaling as a diagnostic/control mechanism, not a substitute for scheduling correctness.** A lower emulated clock can reduce workload but must not silently compromise pitch/timing semantics or conceal starvation.
6. **Test sustained and transient load.** Include cold-start/JIT warm-up, steady-state, patch changes, maximum voice/polyphony, effects, sequencer activity, MIDI bursts, background load, and thermal conditions.
7. **Preserve MIDI diagnostics separately.** This Harbor report recorded zero dropped MIDI bytes, but that says nothing about audio deadline compliance. M55 should keep MIDI queue overflow and audio starvation as separate health signals.

## Proposed M55 diagnostics

For a future M55 native or Android host, consider exposing:
- audio callback period and actual callback cadence;
- DSP render duration (average, p95, p99, maximum);
- render deadline misses and consecutive-miss count;
- ring-buffer fill (minimum, current, target) and starvation frames/time;
- OS audio xruns separately from engine starvation;
- sample rate, block size, output latency and route/device;
- CPU load and clock/thermal state where available;
- MIDI queue high-water mark, dropped events/bytes, and resynchronization count.

## Evidence status

- **Observed:** Harbor/Felucca on this one Nubia session reported the values above and displayed a sound-dropout warning.
- **Source-inspected:** Harbor has distinct emulation-worker and Android audio-output paths; its speed metric is based on worker busy time.
- **Not tested:** M55 Pocket audio engine on this Nubia; physical FM-1 audio hardware; other Android devices; any M55 native target.
- **Hypotheses only:** Android thread scheduling gaps, bursty emulation workload, JIT warm-up, or buffer policy may contribute. The supplied report alone does not isolate the root cause.

## Project boundary

This note records transferable real-time audio design and test principles only. It does not import Harbor implementation code, alter M55 DSP behavior, change licensing, or combine FM Tune and M55 repositories.
