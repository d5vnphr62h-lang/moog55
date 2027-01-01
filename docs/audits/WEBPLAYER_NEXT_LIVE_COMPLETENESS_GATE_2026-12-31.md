# WebPlayer next-live completeness gate — 2026-12-31

**Target PR:** #195 — `feature/webplayer-expanded-editor-2026-12-31`  
**Audited WebPlayer head:** `0f23e71648c5c4e25c370e67d727fb55de32198d`  
**Firmware integration base:** PR #196, `claude/m55-integration-2026-12-31`  
**Status:** audit/gate document. This is not a claim that the listed gaps are implemented or physically validated.

## 1. Release rule

The next public/live WebPlayer version must not be declared complete merely because the existing modules are visible and the host suite is green. Every item discussed as part of the intended M55/FM-1 instrument must be classified as:

1. implemented in the WebPlayer and covered by functional tests;
2. implemented only partially, with the missing behaviour made explicit and not presented as complete;
3. deliberately deferred because the behaviour is not yet functionally specified or proven for either runtime; or
4. superseded by a later owner decision.

No decorative module, cable, jack or control may imply functionality that the DSP and transport do not execute. Firmware and WebPlayer evidence must be recorded separately. Host CI is not physical FM-1 evidence.

## 2. Current checkpoint and proven scope

PR #195 is Draft and unmerged at the audited head above. The exact-head pull-request workflows are:

- M55 host validation, run `53005864065`: SUCCESS.
- M55 FM-1 host validation, run `53005864079`: SUCCESS.

These two runs are associated with the exact audit head `0f23e71648c5c4e25c370e67d727fb55de32198d`, not merely the earlier parent head `95f08cacf4f2fa594a21de98c352e8438f33123e`.

The PR description reports standalone rebuild/bundle consistency, full host suite, 120/120 typed cable compatibility tuples, patch-editor transaction tests, all 32 factory-patch render checks, AudioWorklet regressions, parity checks and the release gate. These are host/CI results only.

Current WebPlayer bank contract:

- 32 persistent factory patches;
- INIT is a separate RAM-only working patch;
- eight browser-local user slots;
- the six owner-approved sequencer patterns remain unchanged;
- display aliases RAINGLASS GUITAR → canonical RAINGLASS GTR and SOLAR BRASS → canonical CHARIOTS FIRE remain presentation-only.

## 3. Module completeness register

Status meanings:
- **WEBPLAYER-HOST-PROVEN:** current WebPlayer implementation and host tests cover the stated scope; does not mean physical FM-1 proof.
- **PARTIAL:** some DSP/control behaviour exists, but the complete historical module or fully patchable graph behaviour is not implemented.
- **NOT IMPLEMENTED:** no functional module is established; do not expose as active.
- **DEFERRED / UNPROVEN:** retain as a tracked research item, but do not claim it in the next live version until its contract and runtime evidence exist.

| Module / family | Current evidence and gap | Next-live disposition |
|---|---|---|
| 921 / 921B oscillator paths | Three oscillator paths, waveforms, tuning, FM/PWM and sync-related controls exist in the WebPlayer model/engine. This is not the full historical 921A driver plus six-921B bank, rear-bus distribution or complete AC/DC FM semantics. | Keep the three implemented VCOs; document them as a reconstruction. Do not label the full 921A/921B bank complete. |
| 921A driver / full 921B bank | No complete driver/bank model or six independently represented 921B instances established. | DEFERRED / UNPROVEN. Do not draw active ports or claim historical completeness. |
| 903A noise | White/pink noise source and level control exist; full independent historical panel, levels and arbitrary graph output routing are not established. | Keep current source, label scope accurately; complete typed output/graph routing with free-audio graph. |
| 984 mixer | Four-input summing helper/inline mix path exists. Arbitrary user-patchable MIX.IN channels and MIX.OUT graph execution are not established. | PARTIAL. Complete explicit graph ports and tests before claiming freely patchable mixer. |
| 904A VCF | Four-pole low-pass kernel exists and is used in the active render path; it is not yet an independently routed arbitrary graph node. | PARTIAL. Preserve current sound while implementing explicit graph input/output and parity. |
| 904B HPF | No separate production module or proven WebPlayer implementation. | DEFERRED / UNPROVEN; do not expose as active. |
| 914 fixed filter bank | No complete module implementation or target-cost evidence. | DEFERRED / UNPROVEN; do not expose as active. |
| 911 envelopes | Legacy ADSR and EG-A/EG-B concepts and C/JS work exist. Historical 911 switch/trigger/contour semantics and exact active production call path must be checked at the current integration head. | PARTIAL until independent dual-envelope behaviour, trigger/retrigger/release and C/JS parity are demonstrated in the current WebPlayer build. |
| 911A dual trigger delay | No complete two-channel historical 911A module or patchable ports. | DEFERRED / UNPROVEN; do not expose as active. |
| 902 VCA | Gain-law helper and envelope/modulation gain path exist. No complete independently instantiable, freely patchable 902 audio input/output graph node. | PARTIAL; finish explicit audio graph integration. |
| 995 attenuator | No complete independent module, typed ports or state. | DEFERRED / UNPROVEN; do not expose as active. |
| 994 multiples | No complete independent dual-multiple module or explicit output fan-out panel. | DEFERRED / UNPROVEN; do not expose as active. |
| 960 sequential controller | Independent three-row/eight-stage Moog 960 mode exists in WebPlayer; the six approved song patterns are separate Pattern Seq data. Digital reconstruction is not an analog CV output or proof of all historical clock/switch semantics. | Keep separate from Pattern Seq; test row/stage/clock/STOP/SKIP/CHAIN and ensure the UI and patch data remain independent. |
| 961 trigger/interface converter | No complete module with distinct audio-threshold, voltage-trigger and switch-trigger conversions. | DEFERRED / UNPROVEN; do not expose as active. |
| 962 sequential switch | No complete three-input signal switch with trigger advance/reset. The 960 is not a substitute. | DEFERRED / UNPROVEN; do not expose as active. |
| 992 / 993 routing panels | No complete independent routing-panel state/ports and selectable route semantics. | DEFERRED / UNPROVEN; do not expose as active. |
| LFO | Waveform/rate and pitch/amplitude modulation exist; not a general independently instantiable LFO bank with all historical ports. | Keep current modern LFO scope; verify every displayed endpoint against the actual DSP. |
| Keyboard / note control | 27-key input and keyboard/transport interaction exist in the WebPlayer. Native note ownership and 952 behaviour must not be inferred solely from UI presence. | Test all 27 notes, source ownership, Note Off, panic and mode changes. |
| 952 mono retrigger / DUO | Firmware integration work exists in the firmware branch. Equivalent WebPlayer behaviour is not established by the current PR #195 summary. | Mark as a WebPlayer parity gap unless exact code/tests prove it. Do not imply parity. |
| Pattern Sequencer | 16 patterns × 16 steps; six owner-approved song patterns are retained in the firmware integration lineage. | Keep; verify exact six patterns, all step tuples, tempo, accent, rests, record/play/stop and persistence in the live bundle. |
| Arpeggiator | Existing WebPlayer transport includes arp functions. Full parity with firmware modes/ownership and external clock is not established by this PR. | Keep only tested WebPlayer scope; external MIDI clock sync remains explicitly unsupported unless proven. |
| FX | WebPlayer effects exist, but the firmware native drive/delay/reverb algorithms are not bit-identical to browser WaveShaper/convolver behaviour. | Keep as WebPlayer sound features; document algorithm/parameter differences. Do not claim C/JS/firmware equivalence without parity evidence. |
| Output / master | Existing output path exists, but its audio graph is still part of the fixed renderer. | Must become an explicit graph endpoint under the approved free-patching contract. |

## 4. Blocking architecture conflict: fully free patching

The owner-approved decision recorded in PR #134 is **fully free patching**:

- no hidden, normalled or automatic default audio connections;
- every audio route must exist explicitly in patch data;
- an unconnected audio input receives no signal;
- mixer, filter, VCA and output routes must be real graph edges, not merely drawn cables.

PR #195's current editor notes explicitly preserve existing implicit/default signal paths and state that fully free audio routing is a separate project. Its current endpoint maps expose modulation routes but do not expose the full MIX.IN/MIX.OUT, VCF.IN, VCA.IN/VCA.OUT and OUT.IN audio graph. The visible Cabinet/Matrix editor therefore does not yet satisfy the approved free-patching target.

**This is a release blocker, not a closed item.** The next live version must either implement the approved explicit audio graph with controlled factory-patch migration and C/JS parity, or remain unreleased as a complete modular WebPlayer. Do not silently reinterpret the owner's free-patching decision as deferred or superseded.

Required graph acceptance:
1. no audio cables means no audible path to OUT;
2. explicit VCO/NOISE → MIX → VCF → VCA → OUT route produces audio;
3. direct VCO → VCA → OUT demonstrably bypasses MIX/VCF;
4. removal of each cable removes only its intended effect;
5. multiple-input summing, fan-in, gain staging, clipping, voice/global scope and feedback/cycle rules are explicit;
6. C and JS render the same deterministic fixtures within stated tolerances;
7. graph compilation happens outside the audio callback; callback remains bounded and allocation-free;
8. all 32 factory patches are explicitly migrated and render-regression checked; INIT and user slots remain safe;
9. cabinet and matrix display only real DSP-backed ports and reflect the same graph state.

## 5. Sequencer scope

**Required in next live WebPlayer:**
- Pattern Seq and Moog 960 remain separate instrument-level modes;
- six approved song patterns and their exact note/gate/accent tuples remain intact;
- pattern selection, tempo/rate, step editing, record, playback, stop, rests and accent behaviour are tested;
- 960 row/stage controls, chain/skip/stop and configuration persistence are tested independently.

**Not approved for automatic inclusion:** 64-step patterns, multi-track expansion (2/4/8 tracks), probability, ratchet, song arrangement, overdub and scale quantization. These remain research proposals from PR #167. They require C transport parity, deterministic ownership/recovery, target resource measurements and a separate owner decision. Do not add them merely because they were discussed.

## 6. MIDI and control-surface scope

- Keep stock FM-1 V16, RemoteFM1 and M55-custom profiles distinct.
- Existing StateSync v1 work in PRs #110–#112 covers only the 15 CC40–54 parameters and is not complete patch FullState. It must not be described as full WebPlayer/firmware synchronization.
- FullState/RESYNC for cables, envelopes, oscillator wave/FM, FX, sequencers, arp, preset identity/storage and UI state remains a separate unresolved protocol slice.
- The FM-1 physical control-surface proposal in #181 and HOME/SELECT work in #186/#196 must be reconciled with the WebPlayer controls. Host simulator success does not prove physical encoder direction, button feel, TFT refresh or screen readability.
- Preserve the 27-key keyboard as musical input; do not repurpose keys for navigation.

## 7. Other release gates and known documentation defect

- Rebuild `dist/m55-pocket.html` from canonical WebPlayer sources and require zero bundle drift.
- Verify canonical `patches/*.json` generates both `web/patches.js` and `docs/PATCH_LIBRARY.md`. At the exact audit head, `patches/` contains 33 JSON files (32 factory records plus RAM-only INIT), but `docs/PATCH_LIBRARY.md` contains only 31 `##` patch sections: indices 01–13 and 16–33. Entries 14 and 15 (`PULSE VAR` and `SOLAR BRASS VAR`) are absent. This is a confirmed source/documentation mismatch; the file's generated header is not evidence that the checked-in output matches the current generator inputs. Regenerate it from the actual generator, determine why entries 14 and 15 are omitted, and add an exact generation-drift check for both `web/patches.js` and `docs/PATCH_LIBRARY.md`. Do not hand-reconstruct it.
- Re-run all host tests and exact-head CI after every code change.
- Verify touch/layout and audio behaviour in supported browsers separately. iOS Safari Web MIDI/WebUSB must not be claimed; feature detection and platform-specific limitations remain explicit.
- Physical FM-1 screen, encoders, CPU/XRUN, audio, USB and BLE are hardware-pending. No host test substitutes for these.
- Keep PR #195 Draft and unmerged; no firmware flash or release is implied by this audit.

## 8. Explicit disposition summary

### Keep and regression-test
Current three-VCO WebPlayer, noise, existing filter/envelope/LFO/VCA path, FX, 16×16 Pattern Seq, independent 960, arp, 32 factory patches, INIT, eight user slots, Cabinet/Matrix editing for currently supported DSP endpoints.

### Implement before calling the next version complete
Approved fully free audio graph; all displayed audio jacks must map to real DSP endpoints; canonical patch migration; full documentation/bundle generation consistency; verification that every visible module/control is functional in the WebPlayer; reconciliation of firmware additions (including 952/DUO) against WebPlayer behaviour.

### Keep visible as research/backlog only, not active modules
Full 921A/six-921B bank, 904B, 914, 911A, 961, 962, 992, 993, 994 and 995, plus any unproven independent module instances or ports. They may only become active after source-backed contracts, DSP implementation, graph integration, deterministic tests and resource evidence.

### Keep deferred pending separate approval and resource evidence
64-step patterns, multi-track sequencing, probability, ratchet, song arrangement and other sequencer expansion proposals.

## 9. Definition of next-live completion

The next WebPlayer is ready to go live only when:
- every item in Sections 3–8 has an explicit status and no unresolved item is presented as working;
- the approved free-patching graph is implemented and tested, or the owner explicitly changes that requirement;
- all existing and added WebPlayer functions pass exact-head host tests and standalone bundle consistency;
- the canonical patch library and documentation are generated from one source;
- the WebPlayer/firmware differences are documented without treating the failed firmware flash as evidence against the WebPlayer;
- physical hardware claims are withheld until separately tested.

This audit does not authorize merging PR #195, flashing firmware, or claiming physical-device validation.


## 10. Exact-head follow-up verification (2026-12-31)

The audit document was rechecked against PR #195's current head. GitHub Actions now reports both workflows completed successfully on the exact audit commit `0f23e71648c5c4e25c370e67d727fb55de32198d`:

- M55 FM-1 host validation: run `53005864065`, SUCCESS.
- M55 host validation: run `53005864079`, SUCCESS.

The canonical patch directory contains 33 JSON files: 32 factory patches plus `13-init.json`. The checked-in `docs/PATCH_LIBRARY.md` has 31 patch headings and omits the records at indices 14 and 15. Those source files exist and identify themselves as `PULSE VAR` and `SOLAR BRASS VAR`. Therefore the previous wording about a stale 13-entry section plus appended 16–33 section is refined: the concrete defect is a 31-section generated-document mismatch, with factory entries 14 and 15 absent. Root cause in the generator/output pipeline remains to be established.

The PR description still describes the current implementation as preserving normalled/default audio paths and calls fully free audio routing a separate project. That description conflicts with the owner-approved Option 2 decision in PR #134. The code and editor must not be represented as satisfying free patching until explicit audio graph implementation and acceptance tests prove it.
