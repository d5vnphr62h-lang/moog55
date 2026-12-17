# M55 Pocket — recovered ideas and implementation backlog

**Prepared:** 2026-12-17  
**Purpose:** Carry forward earlier decisions and implementation ideas that were recorded in prior project conversations. This is a working backlog, not proof that any item is implemented.

## Source coverage and confidence

The owner supplied two unique ChatGPT share URLs (the second URL was repeated). The share pages were not readable by the available retrieval channel during this pass. Therefore, this document captures only prior M55/FM-1 decisions already present in the project context and must be reconciled against the actual shared-chat transcripts when the owner can provide their text/PDF export or readable excerpts. Do not claim that those two shared chats have been fully audited.

## Binding product constraints recovered from earlier discussions

- Project scope is **Moog Modular System 55 on the M-VAVE FM-1**. Roland S-760 material is explicitly excluded from this project; Floot is a visual/layout reference only.
- Maintain the recognisable FM-1 control surface: 240×240 logical LCD, landscape-first, 8 encoders, physical function buttons, mini-display feedback and exactly 27 musical keys.
- Keyboard span: F3–G5, MIDI 53–79 (16 white and 11 black keys). Keys are always musical input, never repurposed as menu navigation.
- Reuse the accepted FM-1 / “M-VAVE 50 Pocket” interface template across FM-1 projects, adapting key functions per project. For M55, keep the System 55 patching and module semantics real rather than decorative.
- Standalone physical FM-1 firmware and an iPhone-hosted FM-1 workflow are both intended targets. They should share one M55 DSP core but remain separate deployment/host adapters.
- Internal memory slots only; no SD-card dependency.
- Preserve the existing 13 patches during schema/runtime migrations.
- Browser player, native iOS/AUv3 and physical firmware are separate deliverables. Do not claim parity or device compatibility until each target is actually built and tested.

## Product features previously prioritised

1. **Sound authenticity:** System 55 oscillator/filter/envelope behaviour and signal levels must be credible; do not trade the core sound for decorative interface work.
2. **Arpeggiator:** make a working arpeggiator a priority, with deterministic clocking and musical modes.
3. **Sequencer:** sequence write/record, playback, save/load and transport controls; make the physical FM-1 controls useful for entry and editing.
4. **Patchbay:** interactive virtual cables, real signal-type compatibility and visible source/destination feedback. A cable must alter DSP routing, not merely appear on screen.
5. **Physical controller integration:** two-way panel/control state with RemoteFM1-compatible transport; test BLE and USB separately.
6. **DAW/iOS integration:** MIDI input/output and audio routing; native AUv3/GarageBand integration is a separate target with its own packaging and host validation.
7. **iPhone testability:** a clear test-tone/audio-start path and a browser workflow that can be tested on iOS Safari/Chrome without pretending it is physical firmware.

## Historical module and DSP work to complete

Use the source-checked 1974 catalogue and manuals as the authority for module complement and semantics. Known implementation gaps from earlier audits include:

- 921A oscillator driver and its bank association to 921B VCOs. The driver’s frequency and pulse-width buses are internal wiring, not ordinary user patch-cord jacks.
- 921B AC/DC linear FM, PWM and sync behaviour.
- 911 envelope generator as a switch-state contour: T1 rise to Emax, T2 fall to Esus, hold while external switch remains closed, T3 release after switch opens. Distinguish S-TRIGGER from a one-sample trigger.
- 904A 4-pole ladder behaviour: the current graph prototype’s one-pole RC placeholder is not a faithful 904A.
- 904B high-pass and 914 fixed filter bank.
- 903A random noise, including white/pink modes.
- 960 sequential controller, 961 interface and 962 sequential switch.
- 992 control voltages, 993 trigger/envelope voltages, 994 multiples and 995 attenuator.
- 902 VCA and remaining module control-voltage semantics.

The graph runtime remains experimental until its per-sample allocations/object creation and non-realtime-safe collection operations are removed. Event semantics and NOTE_OFF safety also need explicit design and tests.

## Recommended implementation order

### P0 — Preserve and make the current system trustworthy
- Verify the live PR/branch dependency chain before merging anything.
- Keep the 13-patch round-trip and migration tests.
- Resolve the original FM-1 UI HTML/CSS provenance blocker before distributing MPL-2.0 builds.
- Keep the frozen `dsp-c/` v0.3.1 reference unchanged.

### P1 — Correct the module graph model
- Implement explicit 921A→921B internal bank associations.
- Implement 911 switch-state/S-TRIGGER semantics and T1/T2/Esus/T3 envelope phases.
- Add source-backed tests for both behaviours.
- Keep the graph experimental until the realtime-safety audit passes.

### P2 — Complete the core System 55 signal path
- Implement verified 921A/921B modulation and sync semantics.
- Replace the 904A placeholder with a documented, measured 4-pole ladder model; add 904B and 914.
- Add 903A, 902, 992–995 and trigger/sequential modules in source-driven increments.
- Validate level, CV, gate, trigger and S-trigger compatibility.

### P3 — Performance and musical control
- Remove allocations and unbounded work from the audio callback.
- Make event queues bounded and prioritise NOTE_OFF/recovery.
- Implement clocked arpeggiator and step sequencer with write/record/save/load.
- Test deterministic timing and state restoration.

### P4 — FM-1 and host targets
- Keep the panel contract stable: 27 keys, eight encoders, fixed button map and LCD constraints.
- Add a hardware adapter around the shared C DSP core using a licence-compatible firmware base only after pinning its exact commit and submodules.
- Validate BLE, USB-MIDI, USB audio, iPhone-host mode and native AUv3/GarageBand independently on real targets.

## Decisions and guardrails for collaborating AIs

- Do not silently widen scope into Roland S-760 or unrelated synthesizers.
- Do not change the FM-1 panel dimensions, key count or key-as-musical-input rule.
- Do not remove/overwrite the 13 patches or frozen `dsp-c/` reference.
- Do not call a browser demo firmware, AUv3 or hardware-ready.
- Do not merge PRs, change the MPL-2.0 policy, copy GPL-only RemoteFM1 files into the MPL core, or remove upstream notices.
- Do not mark an item implemented unless its code exists and relevant tests have actually run.
- Work in a focused feature branch and report changed files, tests run, tests not run, and hardware validation still outstanding.

## Outstanding source review

The owner’s two unique shared chats still need transcript-level review. Once their content is available, append newly discovered ideas with:
- exact originating chat/link and excerpt;
- whether it is a requirement, preference, proposal or accepted decision;
- implementation status in the current repository;
- dependencies and licence impact;
- proposed issue/PR and acceptance tests.

Do not turn unverified suggestions from an old chat into binding requirements without checking whether the owner accepted them.
