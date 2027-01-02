# Control Room operating model — project chats, repositories and validator
Date: 2027-01-02
Owner: project owner
Coordination point: Moog Control Room

## Purpose
The owner continues implementation and practical testing in the dedicated project chats. The Moog Control Room remains the central cross-project coordination, audit, dependency and release-readiness point. This does not replace the project chats or make ChatGPT the sole technical authority.

## Dedicated workspaces

| Project chat / workstream | Product repository | Control Room responsibility |
|---|---|---|
| Firmware | `d5vnphr62h-lang/moog55` | Track firmware baseline, ancestry, storage/bank, target builds, versioning and hardware acceptance |
| WebPlayer | `d5vnphr62h-lang/moog55` | Track browser UI/audio/editor, patch parity, WebPlayer bundle and browser/device validation |
| MIDI controller | M55-specific work in `moog55`; separate FM Tune work in `fm1une` | Track profile boundaries, routing, USB/BLE, source ownership, echo prevention and reconnect |
| DAW / AUv3 | M55-specific integration in `moog55`; generic host contracts in `fm1-interop-specs` | Track AUv3 instrument/effect boundaries, host integration and GarageBand acceptance |
| Patch authoring and validator framework | Primarily `moog55` for M55 patch data; other product repos own their own data | Track shared schema/validator dependencies, test coverage, patch-batch evidence and portability boundaries |

## Repository ownership

- **moog55** owns M55 engine, firmware, WebPlayer, M55 patch data, M55 MIDI profiles and M55-specific DAW adapters.
- **fm1une** owns the separate FM Tune product implementation. It is not the M55 firmware or WebPlayer.
- **fm1-interop-specs** owns generic interoperability methods, transport fixtures, evidence conventions and reusable validation campaigns. It does not own product-specific runtime mappings.
- External projects such as RemoteFM1IOS are references until compatibility, provenance and any required rights are independently established.

## Control Room duties

ChatGPT in the Control Room is responsible for:
1. Maintaining the authoritative cross-workstream map of repositories, branches, PRs, exact HEADs and dependencies.
2. Reviewing whether changes from project chats are actually present in candidate branches.
3. Auditing ancestry, integration gaps, conflicting implementations and feature regressions.
4. Reconciling findings from the owner, Claude, Gemini and other validators while preserving attribution and disagreements.
5. Recording decisions, evidence, test limitations and unresolved questions in durable repository documents.
6. Maintaining release gates and preventing a local green test from being misrepresented as end-to-end or hardware acceptance.
7. Tracking validator-framework evolution and identifying which patch/test batches need revalidation.

The Control Room does not silently take over project-chat implementation work. The owner remains the head developer and makes product/release decisions.

## Patch authoring and validator framework

Patch work is being developed in a dedicated project chat using a shared patch-authoring/validator framework. Treat this as a first-class cross-workstream dependency.

For every patch batch or candidate, record:
- source/original reference and attribution;
- intended category and display name;
- patch JSON/schema version and stable identifiers;
- validator framework version and exact commit;
- validator commands/checks expected to run;
- checks actually run and exact results;
- checks not run, blocked or unsupported;
- whether the patch is only a candidate, accepted source data, integrated into WebPlayer, integrated into firmware, or physically auditioned.

A validator test that is configured but not triggered is **NOT-RUN**, not PASS. A patch passing structural validation is not automatically musically accurate, audible on target, or integrated in a firmware bank. If CI branch filters prevent a test from running, record the gap and arrange a run on the intended candidate branch. Do not silently rewrite approved sequencer patterns while porting patch data.

## Evidence standard

Every material claim must identify:
- repository;
- branch;
- full commit SHA;
- workflow/test command and run link where available;
- environment/device/firmware/host details;
- validation level: L0 static/spec, L1 deterministic host fixtures, L2 project CI, L3 host/platform integration, L4 physical hardware, L5 end-to-end integration.

Use explicit statuses: PASS, FAIL, BLOCKED, UNSUPPORTED, NOT-RUN, INCONCLUSIVE or NOT-APPLICABLE. Evidence is commit-scoped and must be refreshed when the tested commit changes.

## Coordination rules

- Every project chat should link significant cross-workstream findings back to the Control Room.
- The Control Room should link its decisions back to the relevant project PRs and branches.
- A feature in an open PR is not integrated into another branch unless source/ancestry verification confirms it.
- Shared validator code or test methods may be reused through explicit contracts; product-specific patch semantics, DSP and MIDI profiles remain owned by their product repository.
- Conflicts between Claude, Gemini, ChatGPT and owner findings must be documented with source and rationale, not flattened into a single unattributed conclusion.
- The owner may delegate independent audits, but no audit comment itself authorizes code changes, merges, branch deletion, firmware builds for delivery, flashes, deployments or licence changes.

## Current firmware 1.05 reference

The Claude firmware audit reply is recorded in `docs/audit/CLAUDE_FIRMWARE_105_AUDIT_REPLY_2027-01-02.md`. The current Control Room workstream/repository map is `docs/audit/MOOG_CONTROL_ROOM_WORKSTREAM_REPOSITORY_MAP_2027-01-02.md`. Those documents are dated snapshots; recheck current PR heads and exact SHAs before acting.

## Status
Coordination policy and repository map only. No product code changed by this document.
