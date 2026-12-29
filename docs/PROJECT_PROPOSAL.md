# M55 Pocket — Project Proposal and Contributor Baseline

**Document status:** Owner-facing project baseline; documentation proposal on a dedicated branch.  
**Baseline date:** 2026-12-29  
**Repository:** [d5vnphr62h-lang/moog55](https://github.com/d5vnphr62h-lang/moog55)  
**Related implementation candidate:** [Draft PR #178 — first-flash integration](https://github.com/d5vnphr62h-lang/moog55/pull/178), exact reported HEAD `6f1b66b9ec935f8f11c334d622f3125467153767`.  
**Companion reference:** [FM-1 Firmware Module Reference](FM1_FIRMWARE_MODULE_REFERENCE.md)

## Read before you flash

- **Nothing here authorizes a flash.** The owner decides, per package.
- **Recovery is not proven.** Mask-ROM recovery is an open question ([#170](https://github.com/d5vnphr62h-lang/moog55/pull/170)); the Android rollback route in [#179](https://github.com/d5vnphr62h-lang/moog55/pull/179) is untested on the owner's phone and device.
- **The FM-1 exists with two flash-chip variants.** The loader guard ([#170](https://github.com/d5vnphr62h-lang/moog55/pull/170), ported in [#173](https://github.com/d5vnphr62h-lang/moog55/pull/173)) reads the JEDEC ID and must not erase or program an unknown part; the UBOOT recovery path is intended to stay reachable. See `firmware/patches/fm1-base-loader-dual-jedec.patch` on the integration branch.
- **Pinned platform:** `fm1-base` commit `e635cda7a27e30d6d20876a5ae2eefac511e4705` plus the local BLE log-buffer patch ([#163](https://github.com/d5vnphr62h-lang/moog55/pull/163), [#172](https://github.com/d5vnphr62h-lang/moog55/pull/172)). Do not move the pin without re-checking both patches.

## 1. Executive project definition

M55 Pocket is a historically informed, patchable reconstruction of the **Moog Modular System 55**, adapted to the M-VAVE FM-1 platform.

The project has **two first-class product targets**:

1. **Native FM-1 firmware** — a standalone application running on the physical FM-1. This is the hardware product and the authoritative implementation of FM-1 runtime behaviour, physical controls, display, storage, MIDI and audio integration.
2. **WebPlayer** — a browser-based M55 instrument and development/preview environment. It provides an accessible way to play, edit, inspect and test M55 patches, and acts as a companion implementation. It is not firmware, does not replace the native target, and must not be described as a flashable application.

Both targets implement the same M55 instrument concept and should converge on shared, documented semantics: module identities, parameter meaning, patch structure, signal types, control behaviour and test scenarios. Where the platform APIs differ, platform adapters are expected. Where implementation details or capabilities differ, the difference must be recorded rather than hidden behind claims of parity.

**The WebPlayer and firmware are parallel deliverables, not a sequence in which the WebPlayer is the product and firmware is merely a later port.** The firmware is not an optional future add-on.

## 2. Product objectives

- Reconstruct the characteristic architecture and patching approach of the original 1974 Moog System 55, with source provenance and explicit reconstruction labels.
- Deliver a playable, standalone FM-1 instrument with native audio rendering, physical input, full display use, persistent user patches and MIDI connectivity.
- Maintain a WebPlayer with a corresponding FM-1-oriented interface and patch workflow.
- Make the instrument genuinely modular: cables and module ports must represent real audio, CV, gate, trigger or other defined signal paths. Decorative or non-functional cables are prohibited.
- Keep one canonical patch representation wherever practical, with target-specific adapters and explicit schema/version handling.
- Preserve the FM-1's physical interaction model: 27 playable piano keys, eight encoders, buttons, landscape orientation and a 240×240 logical display.
- Maintain testable behaviour and an evidence trail so collaborators can work on individual modules without guessing or duplicating prior investigations.

## 3. Historical target and scope

The historical reference is the **Moog Synthesizer 55**, not an undifferentiated combination of Systems 15, 35, later clone products and modern modular conveniences.

Primary source baseline:
- Bob Moog Foundation, [Moog Synthesizer 55 brochure (1974)](https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf).
- [921A Oscillator Driver / 921B VCO specifications (1974)](https://moogfoundation.org/wp-content/uploads/1974-921A-1.pdf).
- [Model 911 Envelope Control Voltage Generator specifications](https://modularsynthesis.com/moog/911/911%20Envelope%20Generator%20specifications.pdf).

The source-checked inventory is maintained in [SYSTEM55_1974_CATALOG.md](SYSTEM55_1974_CATALOG.md). It distinguishes original module panels, console panels, the separate keyboard-controller cabinet, stated features and unresolved electrical details.

Historical fidelity is not a licence to invent circuit behaviour. A feature absent from the source material must be marked unverified or treated as a deliberate reconstruction. Later clone specifications can inform research but must not silently overwrite the 1974 target.

## 4. Product architecture

### 4.1 Shared conceptual layer

The shared conceptual layer defines:

- stable module type IDs and independently addressable module instances;
- parameter names, units, ranges, defaults and scaling;
- explicit input/output jacks with stable `MODULE.PORT` identifiers;
- patch-cable connectivity between compatible ports, including AUDIO, CV, GATE and TRIGGER signal types;
- cable depth/level, polarity, signal scope (voice, global, event/control), fan-in/fan-out and connection-removal semantics;
- patch schema, cable data and migration rules.

**Patching is a core product feature, not a diagram decoration.** A cable saved in JSON must correspond to a real route in the DSP engine; removing it must remove that route. The owner-approved target is fully free patching: no hidden, normalled or automatic default audio paths. An unconnected audio input receives no signal. The current WebPlayer model still contains fixed/default audio routes and does not expose every visually drawn node as a user-patchable endpoint; this is a known gap, not completed behaviour. The [module reference](FM1_FIRMWARE_MODULE_REFERENCE.md) lists the current endpoint maps, examples and per-module connectivity gaps.
- module and patch capability status;
- common behavioural test vectors.

The canonical patch bank lives in [`patches/`](../patches/). Individual patch JSON files describe complete patch instances: module IDs, parameter values, cables, patch provenance, macro assignments, sequencer data and arpeggiator data. They are **patch documents, not standalone per-module definition files**. Module definitions and DSP behaviour are implemented in source code; do not assume that a separate JSON file exists for every module.

### 4.2 Native firmware target

The current native target is built on the pinned `fm1-base` platform dependency. The build fetches that dependency at a pinned upstream revision and synchronizes the canonical `engine-c/` DSP sources into the firmware build. Generated copies under `firmware/app/dsp/` are not the source of truth and must not be edited manually.

Key areas:
- [`firmware/`](https://github.com/d5vnphr62h-lang/moog55/tree/integration/m55-first-flash-2026-12-29/firmware) — native FM-1 app, build scripts, integration and platform documentation.
- [`firmware/app/app.c`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/app/app.c) — FM-1 application integration, physical input, event ownership, UI and persistence.
- [`firmware/README.md`](https://github.com/d5vnphr62h-lang/moog55/blob/integration/m55-first-flash-2026-12-29/firmware/README.md) — firmware feature inventory, build procedure and evidence limitations.
- [`engine-c/`](../engine-c/) — canonical portable C DSP implementation.
- [`engine-c/modules/`](../engine-c/modules/) — extracted module kernels and helpers.

The native target currently has a first integrated firmware candidate with a C renderer, physical key input, USB/BLE/TRS MIDI paths, panel controls, display/status feedback, user-patch persistence, pattern sequencing, Moog 960 mode and arpeggiator. The precise state and limitations are documented in the firmware README and companion module reference.

### 4.3 WebPlayer target

The WebPlayer remains a maintained, independently usable target:
- [`web/`](../web/) — browser UI, AudioWorklet, module model, display rendering, transport and MIDI bridge.
- [`web/model.js`](../web/model.js) — module/parameter model, patch conversion, cable mapping and validation.
- [`web/m55-worklet.js`](../web/m55-worklet.js) — browser DSP runtime.
- [`web/lcd.js`](../web/lcd.js) — FM-1 logical display rendering.
- [`web/transport.js`](../web/transport.js) — browser arpeggiator, pattern sequencer and 960 transport.
- [`dist/m55-pocket.html`](../dist/m55-pocket.html) — generated standalone browser build.

The WebPlayer can expose capabilities earlier than firmware, or retain browser-specific facilities. Such differences must be listed in the parity matrix. A browser test does not prove a native firmware feature, and a firmware host-simulator test does not prove browser behaviour.

### 4.4 Shared DSP and patch data

The intended direction is a shared, portable DSP and patch contract:
- `engine-c/` is the canonical C DSP source used by the firmware build.
- The WebPlayer has a JavaScript AudioWorklet implementation.
- `patches/*.json` is the canonical authored patch bank and must not be silently forked into unrelated parameter tables.
- Generated C factory tables and generated firmware copies are build products.
- JS/C/firmware parity is established per module and per behaviour using tests, not by assuming that shared names imply identical implementation.

The legacy `dsp-c/` directory is a frozen v0.3.1 reference and must not be modified unless the owner explicitly changes that rule.

## 5. FM-1 product constraints

- Exactly **27 playable piano keys**, F3–G5 (MIDI 53–79). Keys are never repurposed as menus.
- Landscape-first physical interface and logical **240×240** display.
- Eight physical encoders: MASTER, SELECT, PRESETS, ALGORITHM and KNOB1–KNOB4.
- Preserve established button semantics and protect sound-changing K1–K4 edits behind the agreed edit interaction.
- No SD-card dependency; use FM-1 internal storage.
- The app must remain standalone; DAW/AUv3 integration is a separate research/adapter track, not a dependency for the FM-1 product.
- Do not claim physical USB, BLE, MIDI, audio, storage, CPU or recovery behaviour from source inspection or host simulation alone.

Display history:

- **Night build — PR #163 / V0.9: OWNER-CONFIRMED half-screen observation.** The owner identifies this as the firmware flashed overnight. Package **M55_Pocket_V0.9.fwsc**; recorded SHA-256: **3639a2703831460f8e986587f7fdb9f142329aca0aebdbfcbc3020df0ef00391**. The hardware test note on [PR #163](https://github.com/d5vnphr62h-lang/moog55/pull/163#issuecomment-8169305438), dated 2026-12-29 00:34:55Z, records that approximately half the display was visible and identifies this exact package label and checksum. It also records the Edit → Locked transition as intentional protection, not a defect.
- **Morning build — likely PR #169, roadmap issue #168: package identity not yet owner-confirmed.** The owner's recollection is that the firmware flashed in the morning was probably built in the context of #168. The matching PR #169 target package is from exact head **49c1bd0675bd06a52c9a766741d644079e301e6a**, Actions run [#373](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52483818065), artifact **M55-Pocket-FM1-dev-package** (artifact ID **18128796738**). The ZIP contains **m55pocket.fwsc** (616,895 bytes); SHA-256 independently computed from the extracted firmware bytes: **18c5f640099405ba39948632c0a64122d4c34a31e680f7b6a37a8242e810dae4**. The embedded manifest reports the same hash. This is the strongest current candidate for the morning flash, but remains **OWNER-UNCONFIRMED** as the exact installed file.
- **Full-screen observation:** the owner has confirmed by photo that the later M55 Pocket firmware uses the full FM-1 display area. The current evidence strongly suggests this was the morning build from the #168/#169 line, but the owner has not yet confirmed that the specific #169 artifact/hash above is the exact file flashed. Therefore the display behaviour is **OWNER-CONFIRMED**, while its attribution to this exact package remains **UNVERIFIED**.
- **PR #170 loader step:** separate from the #169 package above. Its target build run #52389557776 is not the artifact source for the morning candidate identified here.
- **PR #178 build artifact — not identified as owner-installed:** Actions run [#369](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52439746697), source commit **6f1b66b9ec935f8f11c334d622f3125467153767**, produced **m55pocket.fwsc** with firmware identity **FM-1_1200**. Its file SHA-256 was independently computed as **e9666f4ab7fccf6f44cb42abd8d36dcbbb3f52782012079b7d9e170f2ff6416e**. This verifies the artifact's identity, but the owner has not identified it as either installation.

Keep package identity, physical display behaviour and installation history as separate evidence fields. A display observation does not validate all controls, audio, MIDI, persistence or runtime performance.
## 6. Module model and current capability

The project catalogue covers the original System 55 module families, including:
- oscillator system: 921, 921A and 921B;
- noise source: 903A;
- mixer and signal utilities: 984 (M55 four-input summing stage), 994 multiples and 995 attenuator;
- filters: 904A, 904B and 914;
- envelope and amplitude: 911, 911A, 902;
- sequencer and trigger utilities: 960, 961 and 962;
- control/console panels: 992 and 993.

Modern M55/FM-1 conveniences include keyboard handling, LFO, FX, output/master, pattern sequencer and arpeggiator. These must be labelled as modern additions or implementation abstractions, not falsely presented as original System 55 modules.

The module-by-module firmware behaviour, exact source links, patch JSON examples and known gaps are maintained in [FM1_FIRMWARE_MODULE_REFERENCE.md](FM1_FIRMWARE_MODULE_REFERENCE.md).

## 7. Current implementation snapshot — 2026-12-29

This is a branch/PR-based status snapshot, not a declaration that all work is merged or released.

### Native firmware

- [Draft PR #178](https://github.com/d5vnphr62h-lang/moog55/pull/178) is the current first-flash integration candidate, exact reported HEAD `6f1b66b9ec935f8f11c334d622f3125467153767`.
- **Two voices (952 DUO)**, an explicit owner requirement, is integrated from [#171](https://github.com/d5vnphr62h-lang/moog55/pull/171) with slot-addressed voices ([#177](https://github.com/d5vnphr62h-lang/moog55/pull/177)): lowest held key → voice 1, highest → voice 2; keys in between are silent. Set on the 952 page (OFF → MONO → DUO). Render time on the device is **not measured**. Contract and test matrix: `docs/M55_952_DUO_*.md` on the integration branch.
- #178 also covers the HOME edit guard, 952 page labels, safe mode change while keys are held, and a 10 s SAVE timeout. The follow-up commits on #176/#177 are superseded; do not cherry-pick them on top. #175 (patch-editor data layer) is not included.
- **Open owner remark:** the firmware interface does not yet resemble the WebPlayer.
- Its PR description reports successful exact-head host validation (runs #1386 and #1387), persistence validation (#144), PI32v2 target package builds (#368 and #369), and FM1Kit static package/recovery audit on run #369.
- The reported package SHA-256 is `e9666f4ab7fccf6f44cb42abd8d36dcbbb3f52782012079b7d9e170f2ff6416e`.
- These are build, host-simulator, persistence-harness and static-package results. They do **not** prove installation, boot, audio performance, USB/BLE runtime, physical MIDI, recovery on the owner's device or GarageBand.
- PR #178 remains Draft / HOLD. Its own description says no merge and no flash. The Android rollback candidate in [PR #179](https://github.com/d5vnphr62h-lang/moog55/pull/179) remains unproven on the owner's phone/device.
- A separate control-surface enhancement exists in [Draft PR #181](https://github.com/d5vnphr62h-lang/moog55/pull/181). It introduces family/instance navigation using ALGORITHM and SELECT, but its runtime changes await exact-head CI and physical encoder/button validation. Do not silently treat PR #181 as part of PR #178.
- The display-full-area code is present in the integration history; the module diagram and graph presentation remain distinct from proof of the complete historical module set.

### WebPlayer

- The browser application, AudioWorklet, module model, patch library, FM-1-oriented UI, MIDI bridge, pattern sequencer, arpeggiator and Moog 960 mode are present in the repository.
- Host-side tests and CI/headless UI checks exist. Their exact scope must be read from the current workflow and PR being reviewed.
- Do not infer native firmware parity from WebPlayer feature presence. The firmware README and module reference list differences such as effect algorithms, voice mode, timing, graph editing and external MIDI clock.

### Module graph and patching

- The project has a working parameter/patch model and explicit module kernels for selected modules, but the complete historically grounded, freely patchable System 55 graph is not yet complete.
- The owner-approved audio-path design is **fully free patching**: no hidden, normalled or automatic default audio connections. Every audio path must be explicit in patch data; an unconnected audio input receives no signal. See [Draft PR #134](https://github.com/d5vnphr62h-lang/moog55/pull/134).
- Do not confuse a module appearing in a patch JSON or UI catalogue with a complete DSP implementation. Each advertised port and cable must be implemented and tested.

### Preset bank

In the #178 code: **14 factory patches + INIT + 4 user slots = 19 positions** (`M55_FACTORY_PATCH_COUNT` 14, `M55_USER_PATCH_COUNT` 4). The 14 include the owner's two requested patches, PULSE VAR and SOLAR BRASS VAR ([#166](https://github.com/d5vnphr62h-lang/moog55/pull/166), via #169). The firmware README on the integration branch still describes 12 factory patches and needs updating. Earlier 12-patch descriptions are historical.

### Resource baseline

At the [#172](https://github.com/d5vnphr62h-lang/moog55/pull/172) HEAD (not re-measured for #178): image 581,564 B, static RAM 40,924 B, pool 273,860 / 344,064 B (70,204 B free).

### Superseded PRs (closed 2026-12-29, branches kept)

#150, #160, #165, #172 and #173 are contained commit-for-commit in #178. #170, #171, #174, #176 and #177 are integrated there in a later form. Start from #178; do not restart work from these branches. Still open and **not** fully in #178: #169 (two newer English translation commits), #175 (patch-editor data layer), #179, #180/#181 (control surface, on top of #178), #182/#183 (documentation).

## 8. Evidence and status vocabulary

Every claim must be labelled at the correct evidence level:

| Label | Meaning |
|---|---|
| **CI-PROVEN** | Exact commit SHA passed the named CI job. State the run URL and SHA. |
| **HOST-TESTED** | Executed in host simulator/test harness; not physical hardware evidence. |
| **SOURCE-INSPECTED** | Read from source, documentation or a static audit; not runtime proof. |
| **OWNER-CONFIRMED** | The owner directly observed the specified behaviour on a physical device; scope only to that observation. |
| **HARDWARE-PENDING** | Requires a physical FM-1 test. |
| **UNVERIFIED** | Insufficient evidence or conflicting evidence. |

Do not use a generic “tested” or “working” label when a narrower status is possible. Record commit SHA, command/workflow, test output and target when applicable.

## 9. Contributor workflow

1. Read this proposal, the [module reference](FM1_FIRMWARE_MODULE_REFERENCE.md), [1974 catalogue](SYSTEM55_1974_CATALOG.md), [firmware README](../firmware/README.md), current roadmap and relevant open PRs.
2. Check the live branch heads and PR state before editing. The integration candidate and its component PRs are separate branches; do not assume one contains every other open change.
3. Pick one bounded task and create a dedicated branch from the correct, explicitly identified base.
4. Before implementation, locate existing module code, JSON patch examples, tests and previous research. Extend the existing work instead of creating duplicate abstractions.
5. For a module change, update its module reference, capability matrix, source links, tests and at least one patch JSON example where relevant.
6. Run the exact relevant tests and report their raw output. If tests cannot be run, say so.
7. Submit a Draft PR with exact base/head SHAs, changed files, tests, evidence status and known gaps.
8. Wait for owner review. Do not merge or retarget PRs without explicit approval.

## 10. Governance and non-negotiable safeguards

- No merge to `main` or any other branch without explicit owner approval.
- No firmware flashing, deployment or physical restore without explicit owner authorization and the required backup/recovery gates.
- No license or copyright changes without explicit owner approval.
- Do not modify the frozen `dsp-c/` reference.
- Do not overwrite another contributor's branch or files; do not replace a whole branch with a partial snapshot.
- Do not delete tests, patches, existing features or safety checks to obtain a green build.
- Do not claim that a host build or package audit proves physical operation.
- Keep firmware, WebPlayer, native iOS/AUv3 and DAW integration as distinct targets with explicit boundaries.
- Preserve source notices and file-level licence restrictions. A dependency's licence is not permission to copy arbitrary files from it.

## 11. Definition of project completion

M55 Pocket is complete only when:
- the FM-1 firmware is reproducibly built for the supported target and has a verified recovery/backup path;
- the physical FM-1 runs the firmware with audio, all 27 keys, encoders, buttons, display, internal storage and MIDI tested;
- the WebPlayer remains a functional companion with documented behaviour and compatibility;
- the historical module catalogue, ports and signal semantics are source-grounded;
- every advertised module and cable has real DSP/control behaviour in the relevant target;
- module and patch semantics are covered by regression tests and cross-target parity tests;
- factory and user preset policies are consistent across JSON, WebPlayer, firmware and persistence;
- all remaining differences and unsupported modules are documented honestly.

A successful browser build, host simulator, target package or static package audit is a milestone, not a product release.
