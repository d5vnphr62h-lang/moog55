# M55 Pocket stacked PR audit — 2026-12-20

This is a point-in-time review of the open implementation stack. It records GitHub state and CI evidence, not physical hardware acceptance. No PR was merged as part of this audit.

## Dependency order

| PR | Branch | Base | State at audit | Validation / review notes |
|---|---|---|---|---|
| [#91](https://github.com/d5vnphr62h-lang/moog55/pull/91) | `feature/904a-module-extraction-2026-12-19` | `feature/native-dual-eg-2026-12-18` | Open, draft | Host and FM-1 host checks passed. No independent review approval recorded. |
| [#92](https://github.com/d5vnphr62h-lang/moog55/pull/92) | `feature/921a-921b-oscillator-module-2026-12-19` | #91 branch | Open, draft | Push and PR host checks passed; FM-1 host check passed. No independent review approval recorded. |
| [#93](https://github.com/d5vnphr62h-lang/moog55/pull/93) | `feature/midiweb-ios-webmidi-bridge-2026-12-19` | #92 branch | Open, draft | Host and FM-1 target package + FM1Kit audit passed on earlier commits. Latest push and PR host validations passed on commit `bfb595beb5b566674e58e61019348b087b34c989`, including standalone bundle parity and the full host suite. FM-1 target package run [#167](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50555703891) also built successfully and its FM1Kit static package/recovery audit passed. No physical iPhone/Android/FM-1 test. |
| [#102](https://github.com/d5vnphr62h-lang/moog55/pull/102) | `feature/dual-911-web-parity-2026-12-19` | #93 branch | Open, draft | Push and PR host checks passed. GitHub API returned `mergeable: null` / `mergeable_state: unknown` when checked; this is not evidence of a conflict. One Claude review note says no listening or device test was performed. |
| [#103](https://github.com/d5vnphr62h-lang/moog55/pull/103) | `feature/921b-hard-sync-2026-12-19` | #102 branch | Open, draft | Push/PR host checks, FM-1 host checks and target package build passed. No physical test. |
| [#104](https://github.com/d5vnphr62h-lang/moog55/pull/104) | `feature/fm1-panel-midi-control-2026-12-19` | #103 branch | Open, ready for review | FM-1 host validation passed. M55 custom output is ch.1 musical keys, ch.15 panel buttons/encoders and CC7/39 MASTER. Physical USB/BLE interoperability remains unverified. |
| [#105](https://github.com/d5vnphr62h-lang/moog55/pull/105) | `fix/m55-sixteen-preset-slots-2026-12-19` | #104 branch | Open, draft | FM-1 host validation passed. Patch-bank semantics documented; no device test. |
| [#106](https://github.com/d5vnphr62h-lang/moog55/pull/106) | `feature/m55-midi-cc-input-2026-12-19` | #105 branch | Open, draft | FM-1 host validation passed. Target package #154 and FM1Kit static package/recovery audit passed. Eight-voice FX host stress benchmark passed. Physical CPU/stack/audio timing remains unmeasured. |

## PR #93 WebPlayer additions

- Persistent, separate audio and MIDI status plus a visible MIDI connection action.
- Collapsible session event console, kept above the keybed and below the mobile HUD; records MIDI IN/OUT bytes, port state, virtual Note On/Off, panel controls, parameter/master changes, patch/transport actions, audio state and worklet/runtime errors.
- Copy export includes platform/browser family, secure-context and Web MIDI policy/capability, selected port names, AudioContext state/sample rate, event counts and timestamps. No stable port IDs, full user-agent string or automatic upload. If Clipboard API fails, a selectable textarea remains for manual copying.
- AudioContext suspension/interruption is visible in the HUD; an explicit `AUDIO HERVATTEN` button resumes only after a user gesture. There is no automatic background resume.
- A one-time warning flags channel-15 RemoteFM1-shaped panel traffic when the profile is still STOCK. No auto-profile change and no custom M55 CC output.
- iOS CoreMIDI/WKWebView bridge protocol is documented as a future native-host contract only; Safari/Chrome iOS do not gain Web MIDI from this work.

## Firmware package evidence

Target package run [#154](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50542180794) built an `FM-1_1200` development package (616,895 B; SHA-256 `1f7d59cc063cf634c535abd94867e8e455890a5daee6219b664298cab54d19a4`). Linker usage: image 180,528 B; `.data + .bss` 40,204 / 98,304 B; `PLAT_POOL` 227,672 / 344,064 B; RAM code 3,752 / 32,768 B. FM1Kit 0.8.0 reports `passes: true`, including identity, chip-key checksums, both flash-chip variants, saved-data sector separation and Transporter recovery placement. It emits a non-blocking note about installing other firmwares with Felucca's fixed update check.

Host FX stress run [#157](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50554988550) rendered 10 seconds of 48 kHz audio with eight active voices and delay/reverb: drive off 8.4x realtime (11.87% of one host core), drive on 8.3x (12.00%), ratio 1.011x. This is a host baseline only, not a PI32v2 timing measurement. Host `sizeof(m55_engine_t)` is 151,764 B and must not be used as target memory usage.

## Review readiness

- PR #104, #105 and #106 currently have no submitted GitHub reviews or inline review threads. PR #91–#93 are also draft implementation branches; the current evidence is CI and static review, not independent human approval.
- PR #102 has passing host checks but GitHub returned `mergeable: null` / `mergeable_state: unknown` when queried. Do not treat the wrapper's boolean `false` as proof of a conflict; re-query GitHub after it calculates mergeability.
- PR #104 is marked ready for review; #91–#93 and #102–#106 otherwise remain draft/open as shown in the table. The stack is intentionally unmerged.

## Remaining release gates

1. Run the final host suite after the latest PR #93 profile-warning and standalone-bundle changes; verify the generated `dist/m55-pocket.html` matches the builder.
2. Keep the final PR #93 target package build and FM1Kit audit attached to its current head if firmware source changes again; the existing target run validates the earlier engine base.
3. Obtain a real iPhone Safari/Chrome and Android Chrome test, plus USB-C and BLE-MIDI on the physical FM-1. Confirm which browser/app runtime exposes Web MIDI on iOS.
4. Test stock V16 separately from custom M55 firmware. Keep the WebPlayer profile `STOCK` on stock V16; select `REMOTEFM1` only after compatible custom firmware is installed. No automatic profile switching or custom M55 CC output is enabled.
5. Measure target CPU cycles, stack high-water and audio underruns with the physical FM-1. Host benchmarks and static package checks do not replace this.
6. Confirm a whole-flash backup and recovery path for the owner's individual device before any future flash. No flash has been performed or authorized here.
7. Complete release metadata (author, licence, install, repository and screenshot) before describing the development package as release-ready. No licence was changed.

**Merge policy:** keep the stack intact for independent review. Do not merge any PR without explicit owner approval.
