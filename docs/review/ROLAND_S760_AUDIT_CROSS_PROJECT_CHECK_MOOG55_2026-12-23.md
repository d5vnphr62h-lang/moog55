# Roland S-760 audit — cross-project applicability check for Moog55

Date: 2026-12-23
Repository: d5vnphr62h-lang/moog55
Status: documentation-only review; no DSP, firmware, WebPlayer, presets, MIDI mappings, or licenses changed.

## Executive conclusion

The Roland audit provides useful real-time-safety and verification principles. It does not define the Moog55 firmware ABI or callback contract. S-760 Dinghy/PI32v2 findings, PCM/sample handling, 256-frame assumptions, and integer-arithmetic workarounds remain project-specific unless reproduced against the exact Moog55 target source and SDK.

Transferable principles:
- deterministic, bounded work in audio callbacks and interrupts;
- no allocation, blocking I/O, flash/filesystem work, or unbounded synchronization in real-time paths;
- explicit MIDI note/source ownership, echo prevention, reconnect generations, and RESYNC;
- distinguish isolated DSP primitives from code reached by the render path;
- distinguish host CI from target builds and physical hardware measurements.

## Claim-by-claim assessment

| Roland audit topic | Moog55 assessment | Evidence required |
|---|---|---|
| Bounded real-time processing and preallocated workspaces | Transferable to M55 engine and future FM-1 adapter. | Source review and stress/overrun tests on actual render target. |
| No allocation/blocking work in audio callback/ISR | Transferable principle; WebAudio, host C engine, and firmware callbacks are distinct paths. | Audit each path for allocation, I/O, blocking locks, and waits. |
| PI32v2-specific 64-bit division restrictions | Not established for Moog55. Roland's probe validates its own source/toolchain path only. | Compile exact Moog55 firmware source with selected SDK/toolchain; inspect linker map and unresolved symbols. |
| Floating-point prohibition | Not transferable as a blanket rule. M-VAVE SDK feasibility notes that its included synth uses float; M55 uses functions such as tanh, exp, pow, and tan. | Confirm target compiler/runtime cost, library availability, and worst-case callback budget. |
| 128/256-frame blocks | Do not copy. Moog documentation distinguishes M-VAVE SDK 44.1 kHz / 128-frame stereo from a separate fm1-base template reporting APP_BLOCK 256. | Validate the exact firmware base and callback contract selected for M55. |
| MIDI source ownership and stale-state cleanup | Strongly transferable. Moog has separate work on state sync, reconnect, source ownership, panic, and transport integration; verify each lane rather than assuming every Draft PR is integrated. | Test overlapping notes, independent sources, disconnect cleanup, echo suppression, snapshot/revision, and RESYNC. |
| Flash safety and recovery | Transferable governance rule for eventual M55 firmware work. | Exact hardware revision, verified backup, recovery, reproducible target build, and separate owner approval before writes. |
| PCM/sample streaming and bounded sample cache | Primarily Roland S-760-specific; not a direct M55 synthesizer requirement. | Adopt only if M55 introduces a sample-backed module/library feature. |

## Moog55-specific evidence and limits

### Firmware feasibility

The firmware feasibility note records source inspection of the M-VAVE SDK and fm1-emu; it explicitly distinguishes that inspection from a completed firmware build or hardware validation. It reports:
- M-VAVE SDK audio format: 44.1 kHz, 128 frames, stereo;
- the SDK's own synth uses float, while M55 uses functions such as tanh, exp, pow, and tan;
- time-critical functions use the FM1_DSP_CODE mechanism;
- audio ISR and control task are separate;
- firmware build requires a specific Windows/JieLi toolchain and the engine is a binary SDK component.

The same documentation distinguishes a separate fm1-base template reporting APP_BLOCK 256u. That must not be generalized to the M-VAVE SDK.

### Engine capability and render-path honesty

The capability-vs-engine audit documented that DSP code and unit tests do not prove a module is integrated into the voice render path or reachable through patch data. The M55 v1.2 architecture formalizes separate dimensions: historical status, software status, runtime status, patch reachability, target status, and hardware verification.

For each module, continue to distinguish:
1. source code exists;
2. unit tests exist;
3. render path invokes it;
4. patch data can reach it;
5. exact target build contains it;
6. physical target behavior has been measured.

### MIDI and state synchronization

Moog55 has active work around versioned parameter snapshots, firmware/web state synchronization, source-aware MIDI, panic handling, and FM-1 automatic profile identification. Assess these against source ownership and reconnect principles from the Roland audit. Do not describe a design proposal or Draft PR as production-integrated behavior.

### Verification boundary

Moog documentation records host-side C/JS tests and contract tests in several tracks, but the firmware feasibility/readiness notes distinguish host tests from a completed FM-1 target build and physical validation. Do not claim a target firmware artifact, flash success, or physical hardware acceptance unless a later exact commit and test record establishes it.

## Follow-up gates

1. Keep Roland PI32v2-specific divider/linker findings out of Moog55 until reproduced with Moog55 source, SDK, and compiler.
2. Record the selected firmware base and exact audio callback/block contract before DSP optimization.
3. Benchmark actual M55 DSP functions on target; do not ban floating point based on another project's toolchain.
4. Audit allocation, blocking operations, ISR/task boundaries, buffer ownership, and worst-case execution time separately in WebAudio, host C, and firmware.
5. Maintain capability labels that distinguish isolated primitives, render-path integration, patch reachability, target inclusion, and hardware verification.
6. Verify MIDI source ownership, note release, panic, reconnect, snapshot revisions, echo prevention, and RESYNC independently.
7. Require reproducible target build and recovery plan before any firmware flash; flashing still requires explicit owner authorization.

## Sources

- Roland portability audit: https://github.com/d5vnphr62h-lang/rs760-for-fm1/blob/work/s760-fm1-platform-p0-p1-patch/docs/fm1-pi32v2-portability-audit.md
- Roland architecture audit: https://github.com/d5vnphr62h-lang/rs760-for-fm1/blob/work/s760-fm1-platform-p0-p1-patch/docs/architecture-consistency-audit-2026-12-21.md
- Moog firmware feasibility: https://github.com/d5vnphr62h-lang/moog55/blob/main/docs/FIRMWARE_FEASIBILITY.md
- Moog firmware readiness: https://github.com/d5vnphr62h-lang/moog55/blob/main/docs/FIRMWARE_READINESS_2026-12-17.md
- Moog module-chain audit: https://github.com/d5vnphr62h-lang/moog55/blob/main/docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md
- Moog v1.2 architecture: https://github.com/d5vnphr62h-lang/moog55/blob/chatgpt/m55-v1-2-general-architecture-2026-12-22/docs/M55_V1_2_GENERAL_ARCHITECTURE_2026-12-22.md
- Moog capability-vs-engine audit: https://github.com/d5vnphr62h-lang/moog55/blob/chatgpt/m55-v1-2-general-architecture-2026-12-22/docs/M55_V1_2_CAPABILITY_VS_ENGINE_AUDIT_2026-12-21.md

## Governance

Documentation only. No PR merged, firmware built/flashed, license changed, or production code modified.


## New hardware evidence: STRANGER SYNTH USB-audio capability (2026-12-23)

A separate FM-1 firmware project, STRANGER SYNTH, declares `usb-audio-in` and `usb-audio-out` in its published `firmware.json`. Its README describes the FM-1 USB port as a host connection for a second FM-1 running SIX MACHINES or a USB-MIDI controller. This is relevant as a platform capability lead, but it does not establish that Moog55's selected firmware base or host adapter supports USB audio.

A user additionally observed iPhone WhatsApp voice-message audio being reproduced through the FM-1 while STRANGER SYNTH was installed and the phone was connected. The transport was not recorded, so this observation cannot yet be attributed to USB Audio Class, Bluetooth A2DP, BLE-MIDI, or a specific firmware audio route.

### Moog55 assessment

- Treat USB audio input/output as a potential FM-1 platform capability to investigate, not as a current Moog55 feature or acceptance claim.
- Keep USB audio, Bluetooth media audio (A2DP), BLE-MIDI, and USB-MIDI as separate protocols and capability flags.
- The observation may be relevant to a future external-audio input/module or host integration path, but only if the selected M-VAVE SDK/firmware base exposes a supported audio endpoint and its callback contract.
- Do not transplant STRANGER SYNTH implementation details or infer that its features are present in Felucca, fm1-base, the M-VAVE SDK, or Moog55.
- Before any architectural commitment, verify USB role/host-vs-device behavior, audio class descriptors, sample format/rate/channels, buffer size, callback ownership, and whether the audio stream can coexist with MIDI.

### Verification required before feature planning

1. Identify exact firmware image/version and FM-1 hardware revision used for the observation.
2. Reproduce the iPhone media-audio route with USB-C only, then with Bluetooth only.
3. Verify BLE-MIDI independently from Bluetooth media audio.
4. Inspect the selected Moog55 target SDK for an exposed USB-audio endpoint and document the exact callback/block contract.
5. Build and benchmark only after the SDK path is established; do not infer target feasibility from host tests or STRANGER SYNTH's manifest.

Sources:
- STRANGER SYNTH manifest: https://github.com/swtdr34mz-afk/STRANGER_SYNTH/blob/main/firmware.json
- STRANGER SYNTH project README: https://github.com/swtdr34mz-afk/STRANGER_SYNTH
