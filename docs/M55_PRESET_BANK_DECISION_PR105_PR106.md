# M55 preset-bank decision — PR #105 / PR #106

**Decision:** Option A — preserve four persistent user patches.

**Status:** Contract decision recorded; merge remains on HOLD pending review, CI on final heads and the stock-V16 physical baseline. This decision does not authorize a merge or firmware flash.

## Canonical bank contract

- Persistent storage contains exactly **16 patches**: factory patches 1–12 and user patches 1–4.
- INIT is a separate RAM working buffer. It is not a persistent patch and does not consume a stored slot.
- When INIT is exposed as a selectable UI item, the UI has **17 positions**:
  - 1–12: Factory 1–12
  - 13: INIT (RAM-only)
  - 14–17: User 1–4
- Zero-based firmware selection indices: factory 0–11, INIT 12, user 13–16.
- User 4 is valid, must save/reload independently, and must not be rejected as an out-of-range legacy slot.
- The four existing user-storage object bases remain unchanged: 0x97000, 0x99000, 0x9B000 and 0x9D000. Do not infer that the object-base ordinal equals the UI position.

## PR synchronization

- **PR #105** owns the persistent-bank/storage contract and must retain four user objects.
- **PR #106** owns MIDI CC input and its integrated acceptance evidence; its bench template must encode the same bank contract.
- FullState, RESYNC and generation-ID behavior are **not implemented** by this decision. When implemented, their schema and validation must use the canonical 16-persistent + INIT-RAM model, reject stale generations, and never serialize INIT as a seventeenth persistent patch.
- Until those protocol features exist, their test fields remain null / UNTESTED. A template value is not implementation evidence.

## Tri-state bench semantics

- `null`: not tested or not evidenced. It forces HOLD but is not a failure and is not added to `blocking_items`.
- `false`: a required positive criterion was tested and failed; or a defect/veto was observed. It forces HOLD and adds the exact JSON path to `blocking_items`.
- `true`: the criterion was demonstrated by a reproducible test and has a source/build reference. It is not a PASS by itself.
- A section marked `UNTESTED` must not contain any true result flags. A section marked `PASS` must have every required field populated and backed by evidence.
- `gate.verdict` may become `CONDITIONAL_PASS` only when all required checks are non-null and conformant, required source/build metadata is present, and no veto is active. Merge and flash authorization remain separate decisions.
- Veto fields describe defects: true means a defect was observed. In particular, `panic_required` is true only when an unexpected panic was needed or recovery failed; an intentionally exercised, correctly recovered queue-saturation fallback is recorded as expected behavior, not as a veto.

## Firmware provenance separation

The stock V16 baseline and an M55 implementation run are separate test subjects. Record the observed V16 MIDI channels without imposing the M55 channel contract on V16. Run PR #106 channel-15/channel-16, CC40–54, source ownership, queue-priority, RESYNC and preset tests only against an identified M55 build. Never combine evidence from the two firmware identities into one PASS.

## Release gate

Keep both PRs open and unmerged, and keep the physical FM-1 on stock V16, until:
1. PR #105 and #106 show the same canonical bank contract;
2. host CI passes on the final PR heads;
3. the stock-V16 baseline is completed and evidence is attached;
4. M55-specific host and bench acceptance is completed for implemented features; and
5. remaining unimplemented RESYNC / generation / MASTER-pair requirements are either implemented and tested or explicitly excluded from the release scope by the head developer.

No merge, license change or flash is authorized by this decision.
