# M55 early project lineage and architecture audit: PRs #3–#60
Date: 2027-01-02
Repository: `d5vnphr62h-lang/moog55`
Control Room branch: `audit/control-room-baseline-2027-01-02`

## Scope and caveats

This note reconstructs the first M55 Pocket development period from the available GitHub PR metadata and descriptions. PRs #1, #2, #4, #5, #11 and #46–49, #51–53 returned 404 from the PR endpoint at the time of inspection. These are recorded as unavailable, not assumed nonexistent or deleted. Issue #46 is referenced by PR #50 but its contents were not fetched in this pass.

A PR merged into `main` is mainline integration. A PR merged into a feature branch is only branch-local integration. Closed-unmerged work is not present by virtue of closure. Test claims in PR descriptions are attributed to the author unless exact check-run/source verification is recorded separately.

## Early project and module-engine experiments

| PR | State / base | Scope and evidence |
|---|---|---|
| #3 | Open Draft; base `main` | Repository/platform feasibility audit for M55 Pocket. Documents bundle inventory, host tests, FM-1 SDK compile and release package checks. Audit-only. |
| #6 | **Merged to main** | First C/JS vertical slice: all 27-key MIDI 53–79 Note On/Off, isolated VCO/envelope/filter/VCA path, and measurable `EG.OUT → VCF.CV` modulation with cable-removal baseline. `tests/run_all.sh` reported PASS; C/JS parity max absolute error 3.96e-4 over 12,000 samples. Explicitly not historical circuit or hardware proof. |
| #7 | **Merged to main** | GitHub Pages deployment workflow for standalone WebPlayer. |
| #8 | Open, unmerged | Gemini contributor guide. |
| #9 | Open, unmerged | Explicit BLE-MIDI not-tested status. |
| #10 | **Merged to main** | iPhone/FM-1 session handoff. Differentiates audio output from MIDI input; marks BLE and bidirectional bridge as unverified. |
| #12 | Open Draft; main | Architecture proposal: RemoteFM1 reuse, typed modulation graph, portable C engine and safe firmware/recovery gates. Requires full modulation as acceptance criterion; no implementation. |
| #13 | Open Draft; main | Standalone RemoteFM1 MIDI/AudioWorklet test page, channel-16 A4, relative CC and Web MIDI logging. 82 commits, 31 files. |
| #14 | Open Draft; main | Source/licence audit of RemoteFM1 and FM-1 SDK. No licence decision or licence-file modification. |
| #15 | Open Draft; base #13 | Independent audit of handover, licences and C engine. Identifies C/C++ atomic struct ABI uncertainty, lack of full multi-instance graph, unsupported parameter event, event-drain peak load and silent cable removal in sanitize path. |
| #16 | Open Draft; base #13 | First executable System 55 module-graph DSP slice: separate 921B waveform outputs, topological graph compilation, independent module state and audible 921B→902 and 911→995→902 host routes. Not production AudioWorklet/C-engine integration; JS allocates per sample and is not realtime-safe. |
| #17 | Open, unmerged; base #16 | Source-checked 1974 System 55 catalogue and Gemini handoff. Documentation. |
| #18 | Open, unmerged; main | Repository map and proposed licensing policy. Must not be treated as owner-approved license mutation unless separately authorized. |
| #19 | Open, unmerged; main | Complete handoff for Claude/Gemini based on owner-supplied bundle/PDFs; no archived code imported. |
| #20 | Open, unmerged; main | Gemini 960/961/962 review triage. Distinguishes prototype from production evidence. |
| #21–24 | Open, unmerged; main | Focused Gemini audit briefs for fm1-base, audio/storage, M55 architecture contract. These are task briefs, not implementation. |
| #25 | Open Draft; main | Gemini C11 engine implementation task. Assignment only. |
| #26 | Closed-unmerged; main | Standalone 911-inspired envelope prototype. Host test reported PASS; not wired into main engine or patch schema. |
| #27 | Closed-unmerged; main | Standalone 984 four-input mixer. Strict C11 tests reported PASS; no target build. |
| #28 | Closed-unmerged; main | 902 VCA and 911→902→984 host chain. Strict C11 tests; no target or hardware validation. |
| #29 | Open Draft; main | Maintainer audit of Gemini C11 ZIP. Finds constructor-owned buffer leak, non-atomic queue indices, sample-offset events applied at block start, cable graph metadata not used by renderer, polyphonic voices reduced to one pitch, and 961 external clock unimplemented. No target/hardware proof. |
| #30 | Open, unmerged; main | Claude handoff prioritizing a working System 55 modular WebPlayer path before firmware. Documentation only. |
| #31 | Open, unmerged; main | Official FM-1 public API and Gemini repair ZIP audit. Establishes 240×240 display, 27 keys, seven encoder detents plus separate MASTER ADC knob, 14 button bits, SDK/task-context constraints and licensing boundary. |
| #32 | Open, unmerged; main | Gemini repair report audit. Confirms uploaded ZIP did not contain claimed repaired source/tests. Notes WebPlayer cables affected fixed modulation routes but were not a freely routable instance graph. |
| #33 | Open, unmerged; main | Moog-inspired LCD palette. Adapted existing `web/lcd.js` renderer; no DSP or MIDI change. |
| #34 | Open, unmerged; main | Consolidated conversation handoff; docs only. |
| #35 | Open, unmerged; main | POSIX feature macro fix for host benchmark. Reported host build/performance by Gemini, not independently rerun and not FM-1 SoC measurements. |
| #36 | Closed-unmerged; main | Stacked 984/902 and 911 C/JS module integration candidate. Not wired into production voice render path at that revision. |
| #37 | **Merged to main** | Consolidated 984 mixer, 902 VCA and first dedicated 911 contour into C render path and AudioWorklet helper. Added C/JS tests, double-precision elapsed-time accumulation and fixed fail-masking cleanup in `tests/run_all.sh`. This is the first mainline production integration of these primitives. |
| #38 | **Merged to main** | Stock MIDI learn and profile-safe V16 key LEDs. Separates absolute stock MIDI learn from RemoteFM1 relative-64 semantics and prevents stock V16 LED mirror leakage into RemoteFM1 profile. |
| #39 | Closed-unmerged; main | First MIDI learn/output safety port from #38. Stale base and UI/DSP conflict; superseded by clean rebases. |
| #40 | Closed-unmerged; main | Rebased MIDI learn/output safety candidate. Superseded by #41. |
| #41 | **Merged to main** | Clean mainline MIDI learn and MIDI OUT safety. Explicit input/output scanning, validated config, FM-1-only output, test note, sequencer/ARP output and Note ownership/cleanup. |
| #42 | **Merged to main** | Explicit MIDI input/output selection and V16 key LED mirror. Single selected input/output, no USB+BLE input merge or automatic failover; stock profile default, RemoteFM1 explicit. |
| #43 | Open Draft; main | Moog black/silver/orange/ochre palette; adapted renderer. |
| #44 | Closed-unmerged; main | MIDI note-routing hardening candidate. Captured output/channel per held note and reconnect cleanup; not merged because #45 cleanly ported selected changes. |
| #45 | **Merged to main** | Mainline MIDI routing contract: Note Off follows captured Note On output/channel; sequencer/ARP ownership; cleanup on output/channel changes, disable/reconnect; echo/ownership hardening. |

## #50–#60: dual envelopes, diagnostics and patch-bank foundation

| PR | State / base | Scope and evidence |
|---|---|---|
| #50 | Open Draft; main | Large implementation line for Issue #46: independent EG-A/EG-B contour model, opt-in schema-2 dual 911 path in C and AudioWorklet, extracted 904A filter kernel, first 12+4 WebPlayer preset bank. Schema 1 remains legacy ADSR; schema 2 requires separate EG-A/EG-B parameters. Exact integration and test evidence needs current-head revalidation. |
| #54 | Closed-unmerged; main | Automatic selection of the only FM-1 input on first use; no guess if multiple devices; preserves explicit “none”; platform detection avoids asserting WebKit from UA. Later MIDI selection work should be compared for feature preservation. |
| #55 | Closed-unmerged; main | Audit remediation branch for fail-closed test runner and Gemini follow-up. |
| #56 | Open Draft; main | Large audit-remediation candidate: fail-closed tests, C++ header compatibility, schema-2 dual 911 EG-A/EG-B, source-aware Note ownership in C/JS. Must be compared to later mainline/current integration before reuse. |
| #57 | Open Draft; base #56 | Consent-gated diagnostics telemetry and runtime-aware FM-1 MIDI pairing. Telemetry OFF by default; HTTPS relay; bounded allow-list, no raw IDs/credentials. |
| #58 | Open Draft; main | Passive iPhone diagnostics in live WebPlayer: Web MIDI/audio state, bounded event history, standalone/PWA integration. |
| #59 | Open Draft; main | Combined iOS diagnostics/telemetry and FM-1 plug-and-play selection. Retains explicit user-gesture Web MIDI connect and strict single matching FM-1 pair policy. |
| #60 | Open Draft; base #59 | Channel-aware MIDI Note ownership; C/JS cable parity (EG2 CV→LFO rate); first protected patch-bank module: 12 immutable factory patches, four user slots and separate INIT working buffer. SAVE only to user slots; corrupt/full slots fail closed. |

## Confirmed mainline milestones and what they do not prove

### Mainline C/JS modular foundation

PR #6 established a small deterministic vertical slice, not a fully routable System 55. PR #37 later integrated 984, 902 and 911 primitives into production render paths, but that does not prove every historical module or arbitrary cable route is implemented.

The early Gemini module graph (#16) was a separate host prototype. PR #29 documented material real-time and architecture defects in the supplied Gemini C11 candidate. Do not equate that prototype with the later production C engine.

### MIDI evolution

Mainline MIDI safety was consolidated through #38, #41, #42 and #45. These PRs establish a safer browser MIDI control path with explicit port selection and note ownership. They do not prove physical BLE-MIDI or USB-C bidirectional traffic on the owner's FM-1. #54's automatic first-use selection was closed unmerged; later source must be checked to ensure any desired first-use convenience was not lost when explicit port selection became the contract.

Three protocol profiles must remain separate in later work: stock FM-1 V16, RemoteFM1, and native M55 firmware controller profile. The existence of Web MIDI code does not prove iOS Safari Web MIDI support.

### Envelope model evolution

The 911/902/984 production primitives landed via #37. The later dual-envelope contract in #50/#56 is a distinct schema/runtime evolution: EG-A as filter contour and EG-B as amplitude contour, with schema-1 legacy compatibility. Later branches must be checked for schema migration and actual renderer wiring rather than assuming the dual-911 design is included because a single 911 primitive exists.

### Patch bank evolution

#60 introduces the first explicit 12 factory + 4 user slot bank and INIT workbuffer contract. Later bank versions change counts and indices. The bank contract and migration lineage must be followed explicitly; do not assume a later 35-patch bank simply extends the first one without index migration and persistence tests.

### Diagnostics and telemetry

#57/#58/#59 are parallel diagnostics lines with different scopes and bases. Passive local diagnostics (#58) and consent-gated telemetry (#57/#59) are not interchangeable. Telemetry must remain opt-in, bounded and privacy-safe. The current deployed/live WebPlayer state must be compared before claiming any of these branches are integrated.

## High-priority historical source comparisons

1. Compare #50/#56 dual EG-A/EG-B C and AudioWorklet implementation with current #196/#229 firmware renderer and current WebPlayer. Confirm schema compatibility, source ownership and independent envelope state per voice.
2. Compare #54's first-use auto-select behavior with #41/#42 and current #213/#215. Preserve explicit user selection and avoid ambiguous auto-selection with multiple devices.
3. Compare #57/#58/#59 telemetry/diagnostics against current diagnostics modules and verify what actually reached main or the deployed Pages bundle.
4. Trace #60's 12+4 patch bank into subsequent 14-, 32- and 35-factory bank migrations. Confirm all old saved indices and user slots remain valid.
5. Verify the #37 mainline engine primitives are actually present in each firmware candidate and WebPlayer renderer, not merely in main.
6. Reconcile #12's full typed modulation graph requirement with the actual current cable compatibility and renderer-effect coverage. The #225 audit shows typed legal tuples are not equivalent to effect implementation.
7. Recheck exact check-runs on the current main/selected candidate heads. Do not inherit host benchmark or old CI evidence from historical PR bodies.

## Governance

This is a read-only historical audit. No PR was merged, no product source was changed, no firmware was flashed, and no licence was changed by this Control Room action.
