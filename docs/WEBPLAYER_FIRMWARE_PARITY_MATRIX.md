# M55 Pocket — firmware ↔ webplayer parity matrix

**Baseline:** `feat/webplayer-firmware-parity-2026-12-19`  
**Evidence scope:** native FM-1 application, browser source, and committed automated tests inspected on 2026-12-19.  
**Important:** this is a source-and-test audit, not a physical FM-1 or iPhone validation report.

## Status vocabulary

- `matched` — equivalent user-facing behavior is present and automated parity evidence covers the stated scope.
- `partial` — both sides implement the capability, but controls, ranges, persistence, protocol coverage, or parity evidence differ.
- `missing` — the stated capability is not implemented in the inspected target.
- `hardware-only` — the behavior depends on physical hardware and has no browser equivalent.
- `blocked` — intentionally not implemented until a prerequisite or safe validation path exists.
- `not-yet-verified` — source exists, but the required platform/device evidence has not been collected.

## Capability matrix

| Capability | Firmware evidence | Webplayer evidence | Automated test evidence | Parity status | Platform limitation / known difference | Next implementation slice |
|---|---|---|---|---|---|---|
| Three VCOs: waveform, tuning, pulse width, FM and level | `firmware/app/app.c:edit_parameter`; `m55_patch_t` fields in `engine-c/m55_dsp.h`; `factory_patches.c` | `web/model.js:PARAMS`; `web/m55-worklet.js:oscillator`, `Engine.render` | `tests/engine.test.js` waveform, mix and cable behavior; `tests/parity_v3.js` C/JS feature trace | `partial` | FM index UI range differs: firmware panel edit 0–8 (patch validator accepts up to 16); browser control 0–1. Firmware panel does not expose the browser's fine-cent control. | Normalize parameter ranges/units and add shared golden vectors for each VCO control. |
| Mixer and noise source | `app.c:edit_parameter`; `factory_patches.c`; `m55_patch_t.mix/noise_mix/noise_mode` | `model.js:PARAMS`; `m55-worklet.js:mixer984`, `Engine.noise` | `tests/engine.test.js` — `mix[] scales VCO level; noiseMix feeds noise through the filter`; `tests/parity_v3.js` | `partial` | Firmware and browser expose related controls, but no complete control-by-control golden-vector suite exists. | Add shared test vectors for mixer law, white/pink noise and per-oscillator level. |
| VCF, resonance and modulation | `app.c:edit_parameter`; patch cable validation in `user_patches.c:patch_valid` | `model.js:vcf.cutoff/vcf.res/vcf.env/vcf.lfo`; `m55-worklet.js:Engine.render` | `tests/engine.test.js` filter stability/self-oscillation and cable behavior; `tests/parity_v2.js` / `parity_v3.js` | `partial` | Firmware panel resonance range is 0–0.98; browser parameter range is 0–0.96. Exact response curves and range endpoints are not yet a shared contract. | Unify cutoff/resonance ranges and add native-C/AudioWorklet sweep vectors. |
| VCA, master level, glide and pitch bend | `app.c:edit_parameter`; `m55_patch_t.vca_base_gain/master_gain/glide_s` | `model.js:vca.gain/vca.curve/kbd.glide/out.master`; `m55-worklet.js:vca902`, `Engine.noteOn` | `tests/engine.test.js` VCA law and glide; `tests/parity_v3.js` glide/bend trace | `partial` | Firmware VCA base-gain control reaches 0–2 and master edit reaches 0–1.5; browser VCA/master controls are 0–1. Firmware first PI32v2 app forces mono in `app.c:select_preset` pending target timing, while browser supports polyphony. | Agree parameter units/ranges and explicitly document/measure target polyphony before enabling it. |
| LFO waveform, rate, PMD and AMD | `app.c:edit_parameter`; `m55_patch_t.lfo_*` | `model.js:lfo.*`; `m55-worklet.js:lfoShape` and LFO modulation | `tests/parity_v3.js` LFO waveform/vibrato/tremolo feature trace | `partial` | Firmware panel ranges: rate 0.01–30 Hz and PMD/AMD 0–2; browser ranges: 0.05–40 Hz and 0–1. | Normalize rate/depth ranges and add edge-case golden vectors. |
| Legacy ADSR and independent dual 911 EG-A/EG-B | `app.c:edit_parameter`, `ensure_dual_eg`; `m55_patch_t.env_model/eg_a_params/eg_b_params` | `model.js:eg.model/ega.*/egb.*`; `m55-worklet.js:process911`, independent per-voice contour states | `tests/engine.test.js` dual-911 lifecycle/retrigger; `tests/911_parity.js` native-C/AudioWorklet sample trace; `tests/patches.test.js` editor/routing | `partial` | Core dual-911 DSP has a dedicated C/JS sample trace. The browser exposes delay controls; the firmware panel's EG-A/EG-B edit switch currently changes attack/decay/sustain/release only. | Add delay control to the firmware panel, then extend the shared parity trace to all contour fields and retrigger edge cases. |
| CV/audio/gate/trigger patch cables | `m55_patch_t.cables`; `user_patches.c:patch_valid`; `app.c` commits patch state to engine | `model.js:cableSet/cableRemove/connections`; `m55-worklet.js:cableCompatible` | `tests/patches.test.js` — every displayed patch/depth cable changes audio; `tests/engine.test.js` legal cable behavior | `partial` | Browser editor creates/removes visible virtual cables. Firmware accepts and renders patch data, but the inspected physical panel edit path does not expose an equivalent cable-creation workflow. | Define the firmware cable-edit interaction or mark it as browser-only in the device UI contract. |
| Drive, delay and reverb | `patch_state.h:m55_fx_config_t`; `app.c:edit_parameter/flush_fx_update`; `user_patches.c:aux_valid` | `model.js:fx.*`; `audio.js:setFx` audio graph | `tests/patches.test.js` — FX editor boundary test; no complete FX DSP impulse/parity trace found in `tests/run_all.sh` | `partial` | Delay-time and reverb-decay editor ranges now match firmware (0.01–1.2 s and 0.1–6 s). Firmware AUX validator permits feedback 0.95 while panel editing and browser control clamp at 0.90. Browser source explicitly says chorus/phaser and FX-page reorder are not implemented. | Add native/web FX DSP golden vectors and decide whether the 0.90 panel feedback ceiling or 0.95 storage ceiling is the intended public control contract. |
| Factory presets, INIT and USER slots | `factory_patches.c:m55_factory_patch_get` (12 factory patches); `app.c:select_preset/save_current`; four USER slots plus INIT | `web/patches.js`; `ui.js:loadPatch` and `localStorage` key `m55.user.*` | `tests/patches.test.js` validates patch library and cables; `tests/ui_smoke.py` iterates browser patches | `partial` | Firmware stores DSP + sequencer/ARP/960/FX in schema 3 with schema 1/2 migration (`user_patches.c`). Browser stores edited patch JSON locally. There is no common import/export schema or physical-device slot synchronization. | Specify one versioned patch interchange format and test round-trip migration across firmware and browser. |
| 16-pattern × 16-step pattern sequencer | `patch_state.h:M55_SEQ_PATTERN_COUNT/M55_SEQ_STEP_COUNT`; `app.c:seq_start/seq_tick/seq_record_note` | `model.js:seq.*`; `transport.js:Transport` | `tests/transport.test.js` — grid timing, gate, rests, accents, swing, stop/restart and 16 patterns; `tests/ui_smoke.py` | `partial` | Both sides implement the feature, but current evidence is separate behavior testing, not a shared native/web trace. Firmware has its own hardware input/recording path. | Add cross-runtime sequencer event vectors for timing, gate ownership, swing and panic. |
| Moog 960 sequencer | `patch_state.h:m55_s960_config_t`; `app.c:s960_tick` | `model.js:s960.*`; `transport.js:fire960`; `lcd.js:gS960` | `tests/transport.test.js` — row CV, clock, gate, SKIP, STOP, row-3 timing and 962-style chaining | `partial` | Browser tests cover the documented scheduler contract; firmware and browser still use separate schedulers and have no full event-by-event shared trace. | Add golden 960 stage/CV/deadline vectors and compare C vs JS. |
| Arpeggiator | `patch_state.h:m55_arp_config_t`; `app.c:arp_start/arp_tick/arp_stop` | `model.js:arp.*`; `transport.js:arpPattern/Transport`; `ui.js:setArp` | `tests/transport.test.js` — modes, held notes, latch, gate and note lifecycle | `partial` | Both implement seven modes, octave range, rate, gate, swing, tempo and latch; no shared native/web timing and note-ownership trace. | Add cross-runtime arp fixtures, especially overlapping key/MIDI note ownership and stop/panic. |
| Exact 27-key keyboard and note range | `app.c:app_input_only` loops platform-provided `NKEYS`, maps each index from MIDI note 53; the `NKEYS` definition is supplied by the external platform header and is not tracked in this repository tree | `ui.js:WHITE` (16 white) + `BLACK` (11 black); pointer/touch note handlers | `tests/engine.test.js` — notes 53 through 79; `tests/fm1link.test.js` — RemoteFM1 key indices 0–26; `tests/ui_smoke.py` | `partial` | Browser count is explicit (27). The physical app iterates `NKEYS`, but this repo does not vendor the header defining it; exact target constant and touch/velocity response need target-build/device confirmation. | Verify `NKEYS == 27` in the pinned platform build and run a physical key-by-key test. |
| FM-1 controls, 240×240 screen and feedback | Physical control handling and LCD/status drawing in `firmware/app/app.c`; `app_ui_init` initializes 240×240 LCD | `web/index.html` FM-1 chassis controls; `ui.js` button/encoder handlers; `lcd.js:draw` draws 240×240 screen and patch graph | `tests/ui_smoke.py` covers mode rendering and basic panel interactions | `partial` | Browser screen feedback is simulated locally. RemoteFM1 LED/display SysEx is not implemented; stock key LED output is a limited MIDI feature, not full screen synchronization. | Implement a separately gated, observed protocol adapter for feedback; never infer undocumented stock V16 messages. |
| MIDI note input/output, USB/BLE and port routing | `app.c:midi_input/send_key_midi_raw/send_owned_key_midi`; platform MIDI input supports USB/BLE/TRS sources; output sends USB + BLE | `fm1link.js:connect/decode/send`; Web MIDI port selection, explicit output, note ownership and MIDI learn | `tests/fm1link.test.js`; `tests/fm1link.integration.test.js`; `tests/ui_smoke.py` | `partial` | Firmware input path inspected here handles Note On/Off. Browser supports broader MIDI message decoding. Actual USB/BLE hardware behavior has not been tested in this audit; Web MIDI depends on runtime support. | Define message coverage and routing contract; add real-device USB/BLE tests and preserve exact Note On/Off route ownership. |
| Stock FM-1 V16 panel mapping vs RemoteFM1 | Firmware application receives standard MIDI note input; no complete stock V16 panel CC map established in the inspected app source | `fm1link.js:decode` keeps `stock` default and `remotefm1` opt-in; stock MIDI learn; RemoteFM1 panel map is explicitly labelled unverified | `tests/fm1link.test.js` — stock does not infer RemoteFM1; learned mappings; `tests/fm1link.integration.test.js` | `partial` | Stock V16 CC70–93 FX/master/expression mapping is not implemented as a verified fixed map. RemoteFM1 key/button/encoder mappings are not hardware-verified. | Capture actual V16 messages from hardware, then add a profile-specific mapping with fixtures; keep RemoteFM1 isolated. |
| Stock V16 CC70–93 FX/master/expression mapping | No corresponding verified CC70–93 handling in `firmware/app/app.c:midi_input` (Note On/Off only) | `fm1link.js:decode` has MIDI learn, modwheel CC1 and RemoteFM1 master CC7/39; no fixed stock CC70–93 mapping | `tests/fm1link.test.js` covers existing profile and learn behavior, not CC70–93 | `missing` | Do not assume a mapping from a RemoteFM1/custom-firmware profile is valid for stock V16. | Hardware-capture stock V16 CC70–93; document observed semantics and add tests before implementation. |
| iPhone Safari audio-only playback | Firmware DSP is independent of browser platform | `audio.js:A.start` creates/resumes AudioContext and loads AudioWorklet; audio engine does not require Web MIDI; `index.html` has explicit start gesture | `tests/ui_smoke.py` is headless Chromium desktop only; no physical iPhone test in inspected test suite | `not-yet-verified` | iOS Safari Web MIDI is unavailable; audio path appears separate, but real Safari AudioWorklet startup, interruption, background/resume, safe-area and touch behavior remain unverified. Current startup lacks the planned explicit capability/error contract. | Implement capability detection and guarded startup; add browser regression tests, then run the physical iPhone checklist. |
| Firmware installer and recovery from browser | Firmware build/package and device-side firmware code are separate from the browser player | No browser firmware installer/recovery workflow in inspected `web/index.html`, `web/ui.js` or `audio.js` | No browser installer/recovery tests in `tests/run_all.sh` | `blocked` | Do not display a simulated successful flash. A supported transport and verified recovery/rollback path are prerequisites. | Keep as an explicit external/hardware workflow until the transport and recovery path are proven. |

## Verified parameter mismatches to resolve

These are source-level differences, not subjective sound-quality claims:

| Parameter | Firmware control/validation | Browser control | Consequence |
|---|---:|---:|---|
| VCO FM index | `app.c:edit_parameter`: 0–8; `user_patches.c:patch_valid`: up to 16 | `model.js:vco*.fm`: 0–1 | Different effective range and control resolution. |
| VCF resonance | `app.c:edit_parameter`: 0–0.98 | `model.js:vcf.res`: 0–0.96 | Different maximum. |
| VCA base gain | Firmware panel 0–2 | `model.js:vca.gain`: 0–1 | Different amplitude range. |
| Master gain | Firmware panel 0–1.5 | `model.js:out.master`: 0–1 | Different output range. |
| LFO rate | Firmware panel 0.01–30 Hz | `model.js:lfo.rate`: 0.05–40 Hz | Different low/high limits. |
| LFO PMD/AMD | Firmware panel 0–2 | `model.js:lfo.pmd/lfo.amd`: 0–1 | Different modulation depth. |
| Delay time | Firmware panel 0.01–1.2 s | `model.js:fx.dly.time`: 0.05–1.0 s | Different range. |
| Reverb decay | Firmware validator 0.1–6 s | `model.js:fx.rev.decay`: 0.3–6 s | Browser cannot select the firmware's lowest decay values. |
| Dual 911 delay | Firmware data model stores `delay_s`; physical EG edit pages expose attack/decay/sustain/release | Browser exposes EG-A and EG-B delay controls | Firmware panel control is incomplete relative to browser. |

## Test inventory inspected

- `tests/engine.test.js`: oscillator/filter/VCA behavior, note range, voice lifecycle, cable effects, dual 911 and retrigger behavior.
- `tests/911_parity.js` + `tests/911_parity_dump.c`: native C vs AudioWorklet dual-911 sample trace.
- `tests/parity.js`, `tests/parity_v2.js`, `tests/parity_v3.js`: selected native C / JS feature traces; not a complete feature-parity suite.
- `tests/patches.test.js`: patch validation, audible cable routing, dual 911 editor/model routes.
- `tests/transport.test.js`: pattern sequencer, arpeggiator and Moog 960 behavior.
- `tests/fm1link.test.js` + `tests/fm1link.integration.test.js`: profile separation, MIDI learn, note routing, ports and key LED messages.
- `tests/ui_smoke.py`: desktop Chromium UI smoke test; not iOS Safari validation.
- `tests/run_all.sh`: complete host suite, native-C/JS parity checks and optional Playwright UI smoke test. Playwright is skipped locally when unavailable.

## Audit rulings

1. **Firmware polyphony remains disabled in the current physical app.** `firmware/app/app.c:select_preset` forces `poly_mode = false` until worst-case target render timing is measured and an owner-approved polyphony budget exists. Browser polyphony is not evidence that the hardware target can safely run it.
2. **Do not collapse stock V16 and RemoteFM1.** Stock is the default profile and unknown controls require MIDI learn/observed messages. RemoteFM1 remains opt-in and its panel map is not hardware-verified.
3. **Do not claim iPhone support from desktop CI.** The current smoke test runs headless Chromium; the physical iPhone validation remains a separate gate.
4. **No installer success state without a verified route.** Firmware packaging and browser-side flashing/recovery are separate capabilities.

## Next slices ranked by evidence

1. Resolve the parameter contract mismatches above and add shared native/web golden vectors.
2. Complete iPhone browser capability detection/startup and browser tests without making Web MIDI a prerequisite.
3. Add cross-runtime event traces for pattern sequencer, Moog 960 and arpeggiator.
4. Complete stock V16 MIDI mapping only from captured hardware messages; retain RemoteFM1 as a separate profile.
5. Define patch interchange/persistence semantics and complete FX parity.
6. Implement hardware feedback and firmware install/recovery only after protocol and recovery validation.


## Validation baseline (2026-12-19)

GitHub Actions **M55 host validation**, run [#677](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50412853802), completed successfully on commit `98a53df1ce14a6d1eeb2f6b952363b5171090d2e`.

- `python3 tools/build_standalone.py`: passed; generated `dist/m55-pocket.html` at 277.1 KiB.
- `git diff --exit-code -- dist/m55-pocket.html`: passed; committed standalone bundle was current.
- `sh tests/run_all.sh`: passed, including original C regression, C/JS parity scenarios, engine tests, patch tests, transport/960/ARP tests, FM1LINK tests, C-engine v2 regressions/sanitizers, C++17 header checks and the 10-second dual-911 C/AudioWorklet trace.
- Legacy C filter stability diagnostic reported 4 saturated combinations; the current `engine-c` v2 filter stability diagnostic reported 0. The legacy diagnostic is informational in `tests/run_all.sh` and did not fail the run.
- Headless Chromium `tests/ui_smoke.py` was skipped because Playwright is not installed in the current workflow. This is a known gap for Task 2; no UI or iPhone validation is claimed.
- No physical FM-1 or iPhone test was performed.


## Browser capability validation (2026-12-19)

GitHub Actions host validation run [#687](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50414700824) completed successfully on `8993577a1cd38c785f8fd4d538d44735916b65ca`.

- Pinned Playwright `1.56.0` and Chromium `141.0.7390.37` installed on Ubuntu 24.04.
- `python3 tools/build_standalone.py` rebuilt `dist/m55-pocket.html` at 281.1 KiB; the workflow's committed-bundle diff check passed.
- `sh tests/run_all.sh` passed. The headless Chromium UI smoke test ran (not skipped).
- `tests/ios_browser_capabilities.py`: 3 tests passed:
  - `test_audio_works_without_web_midi`
  - `test_missing_audio_worklet_fails_cleanly`
  - `test_suspended_audio_context_resumes_on_next_pointer_gesture`
- These are desktop Chromium contract tests with capability overrides. They do **not** constitute physical iPhone/Safari validation or physical FM-1 validation.


## Post-review AudioWorklet failure validation (2026-12-19)

GitHub Actions host validation run [#690](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50415700399) completed successfully on `6000a59c654f9aaf1e55ef2072ed429602be6db3`.

- The fourth browser regression forces `AudioWorklet.addModule()` to reject with a DOMException (`AbortError`) and verifies cleanup plus a stable `AUDIO_WORKLET_INIT_FAILED` message.
- The full browser set passed: audio-only without Web MIDI; missing AudioWorklet; suspended-context resume from a pointer gesture; failed worklet-module initialization and cleanup.
- The complete host suite, headless UI smoke and standalone bundle diff check passed.
- Physical iPhone/Safari and FM-1 validation remain not run.


## FX parameter-range update (2026-12-19)

The web editor now exposes the same delay-time and reverb-decay ranges as the physical firmware panel and persisted AUX validator:

- Delay time: `0.01–1.2 s` (`firmware/app/app.c:edit_parameter`, `firmware/app/user_patches.c:aux_valid`).
- Reverb decay: `0.1–6.0 s` (same firmware evidence).
- The FX editor boundary regression in `tests/patches.test.js` asserts both endpoints and the set/get behavior.

This closes the parameter-range mismatch only. It does not claim DSP parity: drive/delay/reverb impulse-response, modulation, latency and wet/dry behavior still need shared native/browser fixtures. Feedback remains an explicit discrepancy: firmware persistence allows 0.95, while the firmware panel and browser control cap it at 0.90.
