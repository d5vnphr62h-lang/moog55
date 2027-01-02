# Moog Control Room — Workstream and Repository Ownership Map
Date: 2027-01-02
Control Room branch: audit/control-room-baseline-2027-01-02

## Purpose
This document maps the four active Moog workstreams to the repositories and current branches/PRs where their work lives. It is an ownership and navigation map, not an integration claim. An open PR is not considered part of a product baseline merely because it exists.

## Repository roles

| Repository | Role | What belongs here |
|---|---|---|
| d5vnphr62h-lang/moog55 | Canonical Moog Modeler 55 product repository | M55 C/JS engine, FM-1 M55 firmware, Moog WebPlayer, Moog-specific MIDI profiles, patch bank, sequencer, DAW/AUv3 integration adapters and product evidence |
| d5vnphr62h-lang/fm1une | Separate FM Tune / FM1UNE product | Its own firmware-first pitch/tuner product, native MIDI host, FM Tune WebPlayer and its own parameter semantics. Reuse generic methods only; do not treat it as the M55 runtime |
| d5vnphr62h-lang/fm1-interop-specs | Cross-project interoperability and validation contracts | Generic USB/BLE MIDI transport fixtures, host compatibility, evidence format, validation levels, reusable test campaigns and boundary contracts |
| Quixotic7/RemoteFM1IOS | External reference project | AUv3 instrument/effect and RemoteFM1 reference material only; not an M55 implementation or accepted dependency |

## Workstream 1 — M55 firmware / FM-1

**Owner repository:** moog55

Primary current lines:
- PR #194, branch integration/m55-ui-seq-2026-12-31, HEAD 2cdf74415c0ad3104b3563caeac24b5b8a08c952 — firmware integration, HOME/UI and sequencer line. Draft; ancestry gaps remain against #186/#190/#187.
- PR #229, branch feat/m55-factory-bank-35-2027-01-02, HEAD b90826b2ea8fb7547352fb0fba5857e6b8c4c46c — 35 factory patches and settings v3 migration. Draft; separate base from #194.
- PR #218 — Patch Matrix Phase 1 read-only navigation.
- PR #216 — Patch Matrix control and acceptance design.
- PR #223 — HOME long-press Bluetooth connection mode.
- PR #204 — production C engine 911 contour integration; Draft.

Task ownership:
1. Firmware app/runtime and target build: moog55.
2. Patch bank, settings migration, internal-memory persistence: moog55.
3. Patch Matrix firmware UI and physical controls: moog55.
4. Sequencer engine and physical FM-1 interaction: moog55.
5. Exact-head host/target/package evidence and SHA-256 manifest: moog55.
6. Physical FM-1 acceptance evidence: record in moog55 and use generic campaign/evidence format from Interspecs.

Do not claim the #194 and #229 changes form one integrated firmware until ancestry, source and exact-head validation prove it.

## Workstream 2 — Moog WebPlayer

**Owner repository:** moog55

Primary current lines:
- PR #195, branch feature/webplayer-expanded-editor-2026-12-31, HEAD 6c0468c15c49b4891880b33ec57651e744030577 — 32-patch bank, 8 user slots and patch editor.
- PR #224 — WebPlayer bank expansion and three song patches.
- PR #215 — controller profile and visual controls.
- PR #214 — connection controls and event log.
- PR #213 — native M55 FM-1 MIDI controller profile.
- PR #233 — contextual sequencer BPM control.
- PR #210 — microphone/audio-file input gap audit.
- PR #207 — HUD and iOS immersive fallback.
- PR #198 — HOME layout and visible patch routes.

Task ownership:
1. Web UI, editor, HOME, patch graph and responsive layout: moog55.
2. WebAudio/AudioWorklet M55 runtime and C/JS parity: moog55.
3. WebPlayer patch-bank presentation and storage semantics: moog55.
4. Browser MIDI adapter and connection UX: moog55.
5. WebPlayer-to-firmware parity fixtures: moog55; generic transport test patterns may be reused from Interspecs.

WebPlayer should follow the actual M55 firmware contracts. It must not silently define a different patch schema, MIDI profile, bank order or sequencer behaviour.

## Workstream 3 — FM-1 MIDI controller and transport

**Product-specific M55 ownership:** moog55
- PR #74/#75: universal controller architecture and RemoteFM1 panel corrections.
- PR #143–#145: selective RemoteFM1 protocol port, runtime adapter and production opt-in.
- PR #213/#215/#217: native M55 controller profile, WebPlayer integration and controller contract.
- PR #223: Bluetooth connection-mode interaction.
- PR #197: Moog-specific RemoteFM1 and AUv3 interoperability audit.

**Separate FM Tune implementation:** fm1une
- PR #77, branch fix/midi-router-disconnect-resync-2027-01-02, HEAD d6187db9481a4584629780b17a5e237f03459dbb — native MIDI host/router and disconnect resync.
- PR #70 — firmware router and pitch profiles with channel-safe note ownership.
- PR #68/#67 — native iOS CoreMIDI host and WebPlayer bridge.
- PR #78 — FM Tune WebPlayer parameter registry and MIDI CC semantics.
- PR #76 — full FM1UNE audit.

These FM1UNE branches are not M55 controller implementations. Reuse only generic transport lifecycle, concurrency, evidence and test methods unless an explicit product-owned port is reviewed.

**Generic ownership:** fm1-interop-specs
- PR #18 — MIDI host compatibility and transport boundary.
- PR #16 — Android BLE-MIDI peer / Phase A.
- PR #19 — central validation hub and test catalogue.
- PR #13 — Phase A measurement metrics.

Task ownership:
1. M55-specific message mappings, channel profiles, encoder/button/key semantics: moog55.
2. FM Tune-specific mappings and pitch profiles: fm1une.
3. Generic USB/BLE lifecycle, transport fixtures, host compatibility and evidence model: Interspecs.
4. Physical FM-1 enumeration and USB/BLE acceptance: product repo records the result; Interspecs supplies reusable campaign structure.
5. Keep stock V16, RemoteFM1, M55 custom firmware and browser/native host adapters distinct.

## Workstream 4 — Moog 55 DAW / AUv3

**Current ownership:** moog55 for M55-specific product integration; fm1-interop-specs for generic host/transport acceptance.

Current starting points:
- moog55 PR #197 — Moog-first RemoteFM1/AUv3 interoperability audit.
- fm1-interop-specs PR #21 — Remote Controller and AUv3 interoperability audit.
- External reference: Quixotic7/RemoteFM1IOS — inspect as a reference only.

There is no verified standalone M55 DAW repository or complete, accepted M55 AUv3 product implementation identified in this snapshot. Do not invent a separate DAW repository or call the external RemoteFM1 project an M55 DAW.

Task ownership:
1. M55 AUv3 instrument/effect architecture and M55-specific parameter/audio/MIDI adapters: moog55.
2. Host compatibility, MIDI transport and evidence templates: Interspecs.
3. GarageBand host acceptance, MIDI routing, audio input/output, automation, lifecycle and device combinations: evidence recorded against exact M55 commit, AUv3 build, iOS version, host app and hardware.
4. Separate AUv3 instrument (MIDI/control in, generated audio out) from AUv3 effect (host audio input, processed output).
5. External RemoteFM1 code remains a reference candidate; rights, technical compatibility and integration must be independently assessed.

## Shared contracts and dependency boundaries

| Contract / shared concern | Canonical owner | Consumers |
|---|---|---|
| M55 patch schema, stable IDs, factory bank and preset semantics | moog55 | Firmware, WebPlayer, DAW adapter |
| M55-specific MIDI mappings and controller profiles | moog55 | Firmware, WebPlayer, DAW adapter |
| Generic USB/BLE transport lifecycle and test fixtures | fm1-interop-specs | moog55, fm1une |
| Validation levels and evidence format | fm1-interop-specs | All product repositories |
| FM Tune pitch/detector/DSP semantics | fm1une | FM Tune firmware and WebPlayer only |
| M55 DSP and sequencer semantics | moog55 | M55 firmware, WebPlayer, DAW adapter |

No runtime dependency should be added from moog55 to fm1une or Interspecs merely to reuse test methods. Product-specific MIDI profiles must remain separate.

## Recommended audit/task split

1. **Firmware auditor:** moog55 PR #194/#229/#218/#216 and related target/storage/patch-bank work. Report exact ancestry, migration and hardware acceptance gaps.
2. **WebPlayer auditor:** moog55 PR #195/#213/#215/#224/#233 and related UI/audio/patch work. Check parity with firmware contracts and browser/device limitations.
3. **MIDI auditor:** moog55 #74/#75/#143–145/#213/#217/#223, fm1une #68/#70/#77/#78, and Interspecs #16/#18/#19. Separate product mappings from generic transport.
4. **DAW/AUv3 auditor:** moog55 #197 and Interspecs #21, plus external RemoteFM1IOS reference. Identify what exists, what is only proposed and what needs physical GarageBand acceptance.
5. **Integration coordinator:** maintain cross-workstream dependency matrix; do not merge or claim integration until the exact source and tests are verified on one candidate head.

## Evidence and change controls

- Every result must name repository, branch, exact commit SHA, workflow/test, environment and validation level.
- Use L0 spec/static, L1 deterministic host fixtures, L2 project CI, L3 host/platform integration, L4 physical hardware, L5 end-to-end integration. Passing one level does not imply a higher level.
- Mark findings PASS, FAIL, BLOCKED, UNSUPPORTED, NOT-RUN, INCONCLUSIVE or NOT-APPLICABLE.
- Preserve Gemini-originated findings separately from ChatGPT and Claude conclusions.
- No PR merge, firmware flash, release/deployment, licence change or product-code modification without separate owner approval.
- Keep this map current as branches/PR heads change; the SHAs above are a 2027-01-02 snapshot, not permanent branch identities.
