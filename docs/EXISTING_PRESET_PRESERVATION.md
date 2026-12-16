# Existing M55 Pocket preset preservation

**Status: mandatory compatibility requirement for all subsequent M55 Pocket work.**

The project already has an established library of 13 patches. These are part of the instrument's existing work and must remain available as presets while the engine and module graph are redesigned.

## Required preset inventory

1. Lucky Man
2. Tomita Choir
3. Franken Swoosh
4. Pop Corn
5. Alien Drone
6. Mono Glide
7. Modular FX
8. Engine in G
9. Lead Seq
10. Epic Brass
11. Karn Evil 9 Seq
12. TD Schulze Seq
13. M55 Init

The earlier project archive included `patches/*.json` and `web/patches.js`. Patch data includes parameters, cables, effects, macros, sequencer data and arpeggiator data. Preserve those fields during migration. In particular, do not reduce a patch to a name plus a few oscillator/filter values.

## Non-negotiable migration rules

- Keep all 13 named presets discoverable in the preset browser and selectable from the FM-1 PRESETS control.
- Preserve the original patch JSON as the migration source of truth; do not overwrite or silently normalize away fields.
- When the module graph schema changes, add a versioned, deterministic patch migration. Keep the original patch recoverable.
- Map legacy patch parameters and cable routes to the new module instance IDs and typed ports. If a route cannot yet be represented, report it explicitly; do not silently drop it.
- Preserve sequencing, arpeggiator, effects, macros, voice mode and other patch-specific state.
- Add regression tests that load every legacy patch, validate its migrated graph, and verify that save/load round-trips preserve its meaningful state.
- A preset may be labelled partial or awaiting DSP support, but it must not disappear from the preset list.
- Do not claim sonic equivalence until audio regression or documented listening tests support it.

## Provenance notes

- Pop Corn is a reconstruction.
- Lucky Man is based on historically described sound material.
- Keep patch descriptions and provenance attached to the preset.

## Definition of done

All 13 presets appear in the FM-1 preset browser, load without data loss, retain their sequencing/arpeggiator/effect information, and can be saved and reloaded through the new graph format. Where a legacy feature is not yet implemented in DSP, the UI must identify that limitation rather than silently changing the sound.

This requirement applies to browser builds, RemoteFM1/AUv3 work, and any future standalone FM-1 firmware migration.