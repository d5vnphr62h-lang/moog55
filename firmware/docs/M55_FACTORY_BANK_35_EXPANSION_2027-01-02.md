# M55 factory bank expansion to 35 patches — 2027-01-02

## Decision and scope

Owner approved the three additional song-inspired factory patches:
- SHINE ON — Pink Floyd, Shine On You Crazy Diamond
- AUTOBAHN — Kraftwerk, Autobahn
- CARS — Gary Numan, Cars

The existing 32 factory patches remain in their current order. INIT remains a separate RAM-only working patch. Eight persistent user slots remain available.

## Canonical bank layout

- Factory patches: 35, zero-based indices 0–34, source JSON indices 1–12 and 14–36.
- INIT: selection index 35, sourced from `patches/13-init.json`; RAM-only and not part of the factory table.
- USER 1–8: selection indices 36–43.
- Total selectable preset positions: 44 (35 factory + INIT + 8 user slots).
- The first three fm1-base object IDs and all eight user-patch storage addresses are unchanged.

## Canonical source and generated outputs

The canonical source is `patches/*.json`. The same source bank feeds:
- `tools/build_patches.js` → `web/patches.js` and `docs/PATCH_LIBRARY.md`.
- `firmware/generate_factory_patches.py` → native factory DSP and auxiliary tables `firmware/app/factory_patches.c` and `factory_aux.c`.

The firmware generator now requires 35 factory records plus the separate `13-init.json`. Generated C files are not edited manually.

The seven owner-supplied sequencer updates are present in the canonical root JSON bank as well as the earlier shared/WebPlayer branch:
- ALIEN DRONE, MONO GLIDE, PULSE VAR, ENGINE IN G
- RAINGLASS GTR, DISCO CIRCUIT, CHARIOTS FIRE

The three new song patches occupy indices 34–36.

## Firmware selection and persistence migration

- `M55_FACTORY_PATCH_COUNT`: 32 → 35.
- `M55_INIT_PATCH_INDEX`: 32 → 35.
- `M55_TOTAL_BUILTIN_PATCHES`: 33 → 36.
- `M55_FACTORY_AUX_COUNT`: 33 → 36.
- App preset names now include SHINE ON, AUTOBAHN and CARS before INIT and USER 1–8.
- Settings now write a BANK_V3 flag and accept 44 selectable positions.

Migration rules:
1. Original v1 bank (14 factory + INIT + USER 1–4): factory indices 0–13 unchanged; INIT 14 → 35; USER 1–4 indices 15–18 → 36–39.
2. v2 bank (32 factory + INIT + USER 1–8): factory indices 0–31 unchanged; INIT 32 → 35; USER 1–8 indices 33–40 → 36–43.
3. v3 records: indices 0–43 accepted without shifting.
4. Unknown flags, contradictory BANK_V2 + BANK_V3 flags, out-of-range indices and malformed record sizes are rejected.

The 960 override bit is preserved during migration. The existing settings record size is unchanged.

## Parameter mapping and explicit limitations

- Wave indices follow the current M55 model: SIN=0, TRI=1, SAW=2, PUL/RECT=3. AUTOBAHN's square request uses the pulse/rect waveform at 50% pulse width.
- Oscillator detune values are stored directly in cents.
- Envelope milliseconds are converted to seconds in the ADSR fields.
- Filter-envelope amount is represented by an EG.OUT → VCF.CV cable with the supplied amount.
- AUTOBAHN delay 188 ms is stored as 0.188 s; delay mix/feedback are mapped to the existing native FX fields.
- SHINE ON and CARS request chorus. There is no native chorus stage in the current M55 engine, so chorus is explicitly recorded as unsupported and is not simulated.
- The current macro field stores parameter IDs, not independent macro labels plus default values. Supplied macro names/values remain documented in each patch's `origin.reconstructed` field; they are not falsely presented as active macro default settings.

## Tests and evidence

Added/updated:
- `tests/patches.test.js`: expects 35 factory patches plus RAM-only INIT and checks the seven additional owner-supplied 16-step patterns.
- `firmware/app/tests/factory_bank_harness.c`: checks all 35 factory names, retrievability, finite/non-zero render and separate INIT auxiliary state.
- `firmware/app/tests/settings_migration_harness.c`: checks v1 legacy/current migration, v2-to-v3 migration, v3 round-trip acceptance, 960 override preservation and corrupt/out-of-range rejection.
- `.github/workflows/m55-fm1-host.yml`: runs the WebPlayer patch-library test, 35-patch native audio harness and settings migration harness.
- `firmware/README.md`: records the 35 + INIT + 8 user slot layout.

No local compilation or test execution is claimed in this note. GitHub Actions must complete against the final PR head. A passing host test is not physical FM-1 acceptance.

## Hardware and release boundaries

- No firmware was flashed.
- No merge or release was performed.
- No claim is made that physical FM-1 MIDI/BLE enumeration, audio performance, storage persistence or display behaviour has been verified for this new bank.
- Physical FM-1 acceptance remains separate and requires owner approval.
