# M55 Pocket webplayer ↔ firmware parity design

**Status:** approved by project owner on 2026-12-19  
**Date:** 2026-12-19  
**Working branch:** `feat/webplayer-firmware-parity-2026-12-19`  
**Baseline:** PR #88 head `a6ef6eec1df87a7cbb9b6aa83f6711842f0ef6a3`  
**Scope:** webplayer feature parity, iPhone browser playback, MIDI transport adapters, licensing/provenance controls.

## 1. Intent

The webplayer is not a reduced demo. It is the browser implementation of M55 Pocket and must expose the same user-facing synthesis, patch, sequencing, control and transport capabilities as the FM-1 firmware wherever the browser platform can support them.

A feature implemented in firmware is not considered ported until:
1. the webplayer exposes an equivalent control or workflow;
2. the browser engine applies the same semantic state change;
3. shared golden vectors or explicit parity tests verify the behavior; and
4. platform limitations are stated accurately.

Hardware-only behavior must have a browser simulation or an explicit, visible limitation. A firmware implementation alone does not count as webplayer parity.

## 2. User and product requirements

- Keep the recognizable M-VAVE FM-1 landscape interface, 240×240 display, physical control layout and exactly 27 piano keys.
- The webplayer must play audio directly in an iPhone browser, including Safari, without requiring Web MIDI, a special browser or a native companion app.
- iPhone browser playback is a first-class target, not a fallback. Touch controls, audio startup, orientation/layout, interruptions/resume and local patch persistence must be tested on real iOS.
- MIDI hardware integration is an optional additional capability. The primary browser route uses Web MIDI where the runtime exposes it. An iOS WebMIDI-capable browser app may be used as an optional second route; runtime feature detection, not browser branding or user-agent, decides whether the adapter is available.
- Desktop and Android Web MIDI remain supported targets.
- Preserve the current source-of-truth web files and regenerate the standalone `dist/m55-pocket.html` bundle from them. Never hand-edit the embedded bundle as the primary source.
- No merge, firmware flash or release without explicit owner approval.

## 3. Approaches considered

### A. Incrementally extend the existing webplayer (chosen)

Keep the existing `web/model.js`, `web/m55-worklet.js`, `web/audio.js`, `web/transport.js`, `web/fm1link.js`, `web/ui.js` and standalone build process. Create a firmware↔webplayer parity matrix, fill gaps in small feature slices, and add matching tests before each implementation.

**Trade-off:** requires careful mapping across existing modules, but minimizes regression risk and avoids a costly rewrite.

### B. Introduce a new shared cross-platform event/control core first

Refactor firmware and webplayer around a shared normalized event model before adding parity.

**Trade-off:** potentially cleaner long-term architecture, but broad and risky; existing C and JS engines already have independent DSP responsibilities and established tests. Do not start with this refactor.

### C. Rebuild the webplayer as a new application

Replace the existing browser UI/audio stack and port features into the new application.

**Trade-off:** unnecessary rewrite, risks losing the existing FM-1 interface and standalone player. Rejected.

## 4. Chosen architecture

### 4.1 Firmware/webplayer parity contract

Maintain a single tracked matrix with one row per user-visible capability. Each row records:
- firmware status and exact source/test evidence;
- webplayer status and exact source/test evidence;
- parity status: matched, partial, missing, hardware-only or blocked;
- implementation slice and acceptance test;
- platform support and validation evidence.

The matrix must include, at minimum:
- VCO1–3, waveform, tuning, pulse width, FM, mixer, noise, filter, resonance, VCA, glide and pitch bend;
- legacy ADSR and independent dual 911 EG-A/EG-B modes, trigger/retrigger, CV routing and modulation;
- patch cable graph, signal types, endpoints, amounts and cable add/remove behavior;
- all firmware patch banks, INIT, USER slots, save/load, schema migration and persistence semantics;
- drive, delay, reverb and every firmware-supported effect parameter;
- 16-pattern × 16-step sequencer, recording, accents, rests, timing, swing, gate, stop and panic;
- Moog 960 rows, stage modes, ranges, chaining, clock and CV semantics;
- arpeggiator modes, octave range, latch, tempo/rate, gate, swing, note ownership and stop behavior;
- all FM-1 encoders, buttons, octave controls, 27 keys, screen feedback and state indications;
- MIDI note/CC/pitch-bend/clock/transport, input/output routing, port selection, reconnect, cleanup, echo prevention and channel configuration;
- presets and state synchronization between physical FM-1, browser UI and DSP;
- firmware installer/flash operations only where a browser capability and a verified recovery path exist. Otherwise expose a clearly separate external/hardware workflow, never a fake browser success state.

Do not falsely equate stock FM-1 V16 with RemoteFM1 custom firmware. Their protocol profiles remain explicitly separate.

### 4.2 MIDI and event routing

Retain the current Web MIDI adapter for supported runtimes. Feature-detect `navigator.requestMIDIAccess`; do not infer availability from Chrome/Safari names or user-agent. Keep input and output selection explicit. Preserve the existing rules: no silent USB/BLE failover, no implicit broadcast, no automatic echo to the input endpoint, and every accepted Note On retains its original output/channel route for its matching Note Off.

The event contract separates:
- notes/gates and source ownership;
- parameters/encoder values;
- clock and transport;
- feedback (LED/display);
- snapshot/resync.

All browser, USB and BLE I/O stays outside the real-time audio callback. Use bounded queues and preserve critical Note Off/STOP/PANIC events.

Stock V16 and RemoteFM1 mappings remain profile-gated. Do not infer stock V16 panel encoder/button events that the manufacturer's documentation does not establish. MIDI-learn only maps messages actually observed.

### 4.3 iPhone browser-first playback

**Primary iPhone mode: Safari or any ordinary iOS browser, audio and touch only.**
- Use the existing Web Audio / AudioWorklet engine where runtime feature detection confirms support.
- Start or resume `AudioContext` directly from a clear user gesture. Never rely on autoplay.
- Do not require `navigator.requestMIDIAccess` to initialize audio or render the FM-1 interface.
- Keep the complete 27-key touch keyboard, knobs, buttons, screen and patch/sequencer editing functional without connected hardware.
- Test landscape layout, safe-area insets, touch gestures, screen sleep/backgrounding, audio interruption and resumption, and persistence after reload.
- If AudioWorklet is unavailable or fails to load, show a clear compatibility message and use a tested fallback only if one is implemented and its CPU/audio quality is acceptable. Do not silently run an untested fallback.

**Optional iPhone MIDI mode: a WebMIDI-capable browser app/runtime.**
- The same player URL and same UI remain in use.
- The MIDI adapter activates only if the runtime exposes a working `requestMIDIAccess` and ports.
- Present MIDI as an optional enhancement; its absence must never disable local audio playback.
- Verify candidate iOS browser apps individually on the owner's iPhone with actual USB-C and BLE-MIDI hardware. App Store descriptions are not a substitute for project testing.
- If the runtime exposes a proprietary bridge instead of Web MIDI, add a separate adapter only after its documented API and permissions are inspected. Keep it out of the DSP core.

The iOS browser target does not depend on Fullscreen API or screen-orientation locking; those are progressive enhancements. The app must remain usable when the browser refuses orientation lock or full-screen mode.

### 4.4 Testing and CI

Every feature slice follows test-first development:
1. add a failing behavior test;
2. confirm the expected failure;
3. implement the smallest matching change;
4. run the focused test and the complete host suite;
5. rebuild and verify the standalone HTML bundle;
6. run target firmware compilation when firmware/shared C is touched;
7. record physical-device tests separately from CI.

CI additions:
- Playwright browser tests for startup, touch keyboard, controls, patch editing, sequencer and standalone/offline load.
- A supported browser matrix (Chromium desktop; iOS Safari through owner/device-run evidence where CI cannot provide real iOS hardware).
- Browser feature probes for AudioContext, AudioWorklet, Web MIDI, service worker, fullscreen and orientation lock.
- No claim that Playwright desktop emulation proves real iPhone audio or MIDI behavior.

## 5. Licensing, copyright and provenance guardrails

This is an engineering risk-control plan, not legal advice. Do not publish a firmware release or redistribute a combined source/binary package until the license/provenance audit is complete.

### Findings from the current repository snapshot

- No root `LICENSE`, `COPYING` or `NOTICE` file was present on the inspected PR #88 branch. The repository's own firmware README also says release metadata/licence is unresolved.
- The repository's reference index identifies GPL-3.0 projects (including M-VAVE `fm1_open`, RemoteFM1 and other community projects) as research references. Their code must not be copied into this project unless the owner explicitly chooses and satisfies the applicable license obligations. Protocol facts and independently implemented behavior are not permission to copy source code.
- `firmware/build.sh` pins `charlesvestal/fm1-base` at commit `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`. The firmware documentation describes the BLE stack used from fm1-base as MPL-2.0 and explicitly says the GPL Felucca code and closed JieLi Bluetooth libraries are not used. Verify the pinned commit's license and exact source files before release.
- The firmware build downloads a JieLi compiler and AC79 SDK/package files through fm1-base setup. Their redistribution terms have not been established in this audit. Do not bundle those toolchain/SDK files or claim they are open-source.
- `reference/original_fm1_player.html` and `reference/original/fm1-system55-webplayer.original.html` are tracked. Their provenance and reuse rights are not established by a repository license file. Keep them out of release artifacts until the owner confirms authorship/permission and the files are checked for third-party content.
- No package.json or conventional JS dependency manifest was present at the inspected root. This is not a complete dependency/license inventory: firmware submodules, build-time downloads, fonts, icons, assets and embedded code still need a file-level audit.

### Required guardrails

- Keep M55 DSP, UI and transport implementations independently authored. Do not copy GPL source, vendor firmware, proprietary factory presets, logos, artwork or SDK binaries.
- Keep third-party source dependencies pinned to exact commits and record component name, version/commit, license, origin, modified status, and whether it is linked, compiled or redistributed.
- Add a third-party notices/SBOM inventory before release. Generate it from the actual build inputs, including submodules and downloaded SDK components; do not infer it from repository search alone.
- Preserve required MPL-2.0 notices/source availability for MPL-covered files and modifications if distributed, subject to the exact license text and dependency scope.
- Do not choose a root project license automatically. The owner must decide whether the original M55 Pocket work is proprietary/all-rights-reserved or openly licensed, after the dependency audit. Until then, treat the absence of a license as no general permission to reuse or redistribute project code.
- Use "Moog" / "System 55" only as accurate descriptive compatibility/inspiration references. Do not use Moog logos, imply endorsement/affiliation, or present the product as an official Moog product. Obtain legal review before commercial release or use of third-party marks/assets.
- Firmware package metadata must not invent an author, license, repository permission or redistribution right. Development builds remain private/non-distributable until metadata and dependency terms are resolved.

## 6. Non-goals

- No rewrite of the DSP engine or wholesale replacement of the current UI.
- No assumption that stock V16 emits proprietary panel events.
- No claim that ordinary iOS Safari supports Web MIDI.
- No dependency on a special WebMIDI browser for iPhone audio playback.
- No automatic USB+BLE merge/failover or implicit MIDI broadcast.
- No firmware flashing, bootloader modification or recovery claims in the webplayer without a separately validated installer/recovery design.
- No physical-device validation claims based on CI, browser emulation or documentation alone.

## 7. Acceptance criteria

1. A firmware↔webplayer matrix accounts for every current firmware feature and marks all gaps with evidence.
2. Every matched feature has a browser UI path and tests of the behavior, not merely a source-code symbol.
3. The webplayer boots and produces sound in current iPhone Safari after an explicit user gesture, without MIDI APIs or special browsers.
4. The same page remains usable if Web MIDI is absent; if Web MIDI exists, the optional adapter can enumerate, select, send and receive MIDI safely.
5. The 27-key FM-1 touch UI and landscape layout remain functional on iPhone.
6. All firmware/webplayer DSP parity tests remain green; standalone bundle exactly matches canonical sources.
7. Browser tests cover core UI and interaction flows; real iPhone Safari and optional WebMIDI-browser tests are recorded separately.
8. License/provenance inventory is complete and no unresolved GPL/proprietary assets or SDK binaries are redistributed.
9. No physical FM-1 flash or PR merge occurs without explicit owner approval.

## 8. Open release decision

The only owner decision intentionally deferred is the root project license: proprietary/all-rights-reserved versus a chosen open-source license. Until that is decided, keep the current no-license state and do not distribute the source or firmware package beyond uses permitted by the relevant third-party licenses and GitHub's platform terms.
