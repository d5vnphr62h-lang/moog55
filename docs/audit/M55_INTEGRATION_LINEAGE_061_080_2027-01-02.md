# M55 integration lineage: PRs #61–#80
Date: 2027-01-02
Repository: d5vnphr62h-lang/moog55
Control Room branch: audit/control-room-baseline-2027-01-02

## Scope
This range covers the first explicit patch bank, the #56/#59/#60 integration stack, native FM-1 firmware, Moog 960, stereo rendering, mobile installer/package audit and dual-envelope parity. PR #71, #73 and #76 returned 404 from the PR endpoint in this pass; this is recorded as unavailable, not inferred to be absent.

## PR inventory

| PR | State / base | Scope and evidence |
|---|---|---|
| #61 | Closed-unmerged; base #60 | 12 factory + four user slots + INIT workbuffer. Superseded by #62 then by patch-bank work in #60/#67. |
| #62 | Closed-unmerged; base #60 | Rebased patch-bank duplicate. Closed because #60 already had an independent bank implementation; avoid duplicate divergent implementations. |
| #63 | Merged to main | Anthracite/graphite 27-key keybed, with other controls intentionally unchanged. Source and standalone bundle updated. |
| #64 | Merged into staging branch integration/pr56-pr59-pr60-2026-12-18 | #56 audit-remediation staging only; not a merge to main. |
| #65 | Closed-unmerged; staging | Superseded by #67; its #59→#60 lineage was imported once and #63 styling preserved. |
| #66 | Merged into integration branch integration/m55-stack-56-59-60-2026-12-18 | Verified #56/#59/#60 stack, not mainline. #59 includes the same dual-911/C-engine/test changes as #56 on core files, with later diagnostics/test-runner updates; #60 is stacked on #59. |
| #67 | Open, unmerged; base main | Integration branch for #56/#59/#60 plus editable patch graph. Explicitly preserves #63 anthracite keybed. Adds diagnostics/telemetry, channel-aware ownership, C/JS cable parity, 12 factory + 4 user bank and physical LCD patch-graph controls. |
| #68 | Merged to main | Anthracite across the full WebPlayer/FM-1 control surface; updates source and standalone bundle. LCD amber/orange visualization preserved. |
| #69 | Merged to main | Escapes untrusted MIDI port labels at HTML sinks; hostile-label regression and standalone sync. Explicitly does not adopt #54 first-use auto-selection. |
| #70 | Merged to main | Runtime platform/browser hints and platform tests. iPhone Chrome, desktop Chrome and Android Chrome are prioritized, but UA is not used to infer Web MIDI or rendering engine; runtime API remains authoritative. |
| #72 | Open Draft; base main | First native M55 FM-1 firmware prototype. Includes 12-patch bank, INIT, physical parameter editing, four persistent full-state user slots, native 16-step sequencer, physical-key ARP and drive/delay/reverb. Explicitly not full WebPlayer parity. Uses pinned fm1-base and Felucca BSP commits; no GPL Felucca firmware/closed Bluetooth libraries claimed. |
| #74 | Open Draft; base main | Universal FM-1 MIDI control architecture across WebPlayer, native M55 firmware, stock V16 and RemoteFM1/AUv3. Establishes profile-specific adapters, normalized control, ownership, echo prevention and resync. Stock V16 encoder/button MIDI transmission is not established; iOS browser Web MIDI is not assumed. |
| #75 | Open Draft; base main | Corrects RemoteFM1 panel channel decoding: keys channel 16; buttons, encoder CC16–22 and MASTER CC7/39 channel 15. Gemini audit PASS WITH CONDITIONS; no physical USB/BLE or GarageBand proof. |
| #77 | Open Draft; base #72 | First native Moog 960 runtime, separate from 16-step pattern sequencer. Three rows × eight stages, NORMAL/SKIP/STOP, 8/16/24-stage chaining and two internal CV buses. Bounded scheduler; target/hardware claims require exact validation. |
| #78 | Open Draft; base #77 | First stereo render path and WebPlayer parity. Additive stereo C API, separate L/R buffers, pitch-based pan and AudioWorklet parity. Existing delay/reverb remain centred mono returns. |
| #79 | Open Draft; base #78 | iPhone firmware package installation/audit path using existing FM-SWITCH/FMIKit workflow; macOS package audit job. Documentation and CI plumbing, not physical flash approval. |
| #80 | Open Draft; base #50 | Sample-by-sample C/AudioWorklet dual-911 parity harness; deterministic gate/trigger sequence and independent EG-A/EG-B parameters. Test-only, no DSP behavior change. |

## Key ancestry and integration findings

### #56/#59/#60 staging → #67
#67 documents a careful import of #59→#60 once, rather than double-applying #56. All 27 files changed by #56 are also changed by #59; 26 are byte-identical and the remaining difference is the later expanded test runner. This is an explicit duplicate-work reconciliation.
#66 is a staging integration into a dedicated branch, and #67 is the PR that proposes the resulting stack to main. Neither should be described as mainline integration unless #67 is actually merged. #67 also includes Issue #48 editable patch graph work.

### UI palette evolution
#63 changes only the 27-key keybed to anthracite. #68 changes the complete control surface. Both preserve the Moog LCD amber/orange visual language. Later product UI should retain the user's chosen physical FM-1 visual match.

### MIDI safety and control profiles
Mainline #41/#42/#45 provide selected ports, safe note ownership and explicit output routing. #69 adds escaping of untrusted port labels. #70 adds platform hints without treating user-agent as capability proof.
#54's automatic first-use selection was not adopted by #69. #74/#75 distinguish stock V16 from RemoteFM1; native M55 firmware later gets its own profile. The existence of an adapter or channel decoder is not evidence that the physical FM-1 transmits those messages in the stated direction. USB-C/BLE captures and device acceptance remain separate.

### Native firmware transition
#72 is the first major native FM-1 firmware prototype. It is not full WebPlayer parity and has its own four persistent user slots, sequencer and ARP. #77 adds a distinct Moog 960 engine, not a replacement for the pattern sequencer. #78 adds stereo rendering while leaving effects returns centred mono. #79 establishes a mobile package-audit/install path but does not authorize or prove a physical flash.

### Dual-envelope contract
#50 introduced the schema-2 EG-A/EG-B architecture. #80 adds sample-level C/AudioWorklet parity, but it is a separate stacked test branch. #56/#59/#67 carry dual-911 integration and source-aware ownership in their branch line. Current firmware and WebPlayer need source-level verification before dual-envelope parity is claimed.

## Specific open questions for source-level follow-up
1. Confirm which #72 native firmware features survived into #169/#178/#196: native ARP, physical parameter edit, 12 factory patch bank, four persistent slots and the first native effects.
2. Trace #77's three-row 960 semantics into #190/#196. Confirm skip/stop, chaining, CV bus behavior, scheduler timing and WebPlayer parity.
3. Trace #78 stereo output and panning into current firmware and WebPlayer. Do not assume it remains because later builds render stereo buffers.
4. Confirm whether #79's iPhone package audit and interrupted-update resume path remain in the current target workflow and whether FM1Kit version/evidence still match.
5. Verify #80 dual-envelope parity harness is included and actually executed on the selected exact head.
6. Reconcile #67 editable patch graph with #181/#186 HOME visualization and #218 Patch Matrix Phase 1; ensure all normalled routes and physical control semantics are represented.
7. Recheck #74/#75 RemoteFM1 protocol details against upstream source and keep them separate from native M55 and stock V16.

## Governance
Read-only historical audit. No PR was merged, no product source was changed, no firmware was flashed, and no licence was changed by this Control Room action.