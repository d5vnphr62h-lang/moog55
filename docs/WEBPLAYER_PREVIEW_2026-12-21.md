# M55 Pocket webplayer preview — 2026-12-21

## Scope

This branch is an isolated preview based directly on `main`. It does not include the A2 validator-hardening branch, StateSync prototypes, firmware changes, preset/storage changes, or any changes to `web/fm1link.js`.

## UI change

- The MIDI / FM-1 diagnostic monitor opens collapsed by default after the user selects **FM-1 / MIDI**.
- The compact monitor header remains available; the user can explicitly expand it with **OPEN**.
- This prevents the expanded diagnostic panel from covering the virtual 27-key keyboard during ordinary use.
- The collapse control exposes `aria-controls` and keeps `aria-expanded` synchronized in both the Web MIDI success and unsupported-browser paths.
- The standalone Pages artifact, `dist/m55-pocket.html`, has been updated alongside `web/ui.js`.
- The PWA service-worker cache key is bumped to `m55-pocket-v0.8.1` for the changed UI source.

## Deployment boundary

The Pages workflow builds an artifact for pull requests but its deploy job runs only for pushes to `main`. Therefore this Draft PR is a review/preview artifact, not a production deployment. No push to `main`, merge, or production Pages deployment is performed.

## Validation status

- Source and standalone bundle updated on this branch.
- Runtime tests and browser interaction tests have not been run in this environment.
- GitHub Actions PR checks are expected to provide build/host validation after the Draft PR is opened.
- No physical FM-1, USB/BLE, iPhone, or GarageBand test is claimed.

## Next review

Check the monitor's initial collapsed state, OPEN/MIN toggle and keyboard visibility at narrow phone viewport sizes. Confirm the standalone artifact matches the source build before any future release.
