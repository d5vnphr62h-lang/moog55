# Isolated validation fixture — 17-preset bundle

Base commit: `440a947d42e776f10116b230745e0513a9c5450a`. The 17 supplied JSON objects (bundle-local indices 16–32) are staged in `patches/` solely so the unmodified repository validator reads them.

The 15 original files from `patches/` are preserved byte-for-byte under `validation/baseline-patches/`; this branch's `patches/` contains exactly the 17 temporary fixtures. Generated `web/patches.js` and `docs/PATCH_LIBRARY.md` are written only on this isolated branch and uploaded as a short-lived Actions artifact.

The workflow is restricted to pushes on this validation branch. It runs the inventory assertion and then invokes the repository's `node tools/build_patches.js` command.

Storage contract remains 12 factory + 4 user persistent slots, with INIT RAM-only. This workflow does not import presets into FM-1 storage, change the production branch, merge a PR, or flash firmware.

A successful run proves repository-validator acceptance and generator completion only; it is not DSP, audio, firmware, or hardware evidence.
