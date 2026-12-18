# FM-1 patch graph editor

This editor changes only user patch cables in the active working patch. It does not modify the 12 factory assets.

## Control sequence

1. Press **SEL** once to open the cable list.
2. Turn **SELECT** to choose a visible connection. A selected connection can be removed only when its kind is `patch`; normalled audio and gate routes are protected.
3. Press **SEL** again to enter graph-edit mode. The selected patch cable remains selected for possible removal.
4. Turn **SELECT** to choose a source endpoint and **ALGORITHM** to choose a destination endpoint.
5. Turn **KNOB 1** to set the signed modulation amount (-100% to +100%). The display reports the derived signal type and rejects incompatible pairs.
6. Press **PLAY/STOP** to add the selected route. Press **REC** to remove the selected patch cable. Press **SEL** a third time to open the design-template importer; press **SEL** again to exit.

## Guardrails

- Source and destination endpoints come from the same maps used by the engine adapter.
- Signal type is derived by the engine's `cableType` compatibility function; unsupported routes cannot be added.
- Duplicate routes are rejected.
- The engine's 12-cable limit is enforced before mutation.
- Added cables are stored in the patch model, drawn by the LCD graph, and passed to `toEngine()`. There is no decorative-only cable.
- Schema-1 patches expose the legacy EG endpoint; schema-2 patches expose EG-A/EG-B independently. 960 CV sources are offered only when the patch uses the 960 sequencer.
- Save remains a separate explicit action through the FM-1 SAVE button and the 12+4 bank contract.

## Design-template import

In the importer, PRESETS or SELECT chooses one of the three source-grounded templates, ALGORITHM chooses USER 1–4, PLAY imports into that explicitly selected slot, REC cancels, and SEL exits. An occupied slot requires confirmation. The templates remain outside the factory bank and never pre-fill a user slot.

## 911 editor access

For schema-2 patches, the ENV button alternates between EG-A and EG-B. SELECT changes the page within the selected envelope. EDIT mode also exposes EG-A and EG-B as independent modules. Schema-1 patches retain the legacy ADSR page.

## Validation boundary

These controls are host-side patch editing only. They do not prove that stock FM-1 firmware emits encoder CC messages, that an iOS browser exposes Web MIDI, or that patch data can be written to FM-1 internal memory. Those remain separate hardware/host validation tasks.
