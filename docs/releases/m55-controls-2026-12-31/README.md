# M55 FM-1 controls candidate — 2026-12-31

- Source/tested code commit: `965766cfd69f9d090d2be3fe1ec0afc64af84974`
- Draft PR: https://github.com/d5vnphr62h-lang/moog55/pull/203
- Branch: `work/m55-controls-redraw-2026-12-31`
- Firmware package: `m55pocket.fwsc` — 617,092 bytes, identity `FM-1_1200`
- SHA-256: `fc5ad5cbb44410513946d217066f5fbfa296b89fb1a81be81eed102d535fcfb6`

## Validation

All workflows completed successfully for the tested candidate:

- [M55 FM-1 host validation](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53054684151) — PASS, including HOME cursor/module toggle/always-on controls, SAVE prompt, octave indicator pixel assertion, K1–K4 HOME feedback, every module-page knob and LCD text, unused-knob blank/inert checks, C and AudioWorklet regressions, parity, panic/ownership, scheduler, USB host audio routing, screenshots, and release gate.
- [FM-1 target package and FM1Kit recovery audit](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53054684127) — PASS.
- [M55 host validation](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53054684104) — PASS, including standalone bundle rebuild and complete host test suite.
- [User-patch persistence and migration harness](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53054684156) — PASS.

## Evidence artifacts

- [FM-1 firmware package and SHA-256 manifest](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53054684127/artifacts/18365768807)
- [FM1Kit static package and recovery audit report](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53054684127/artifacts/18366658695)
- [Four HOME simulator screenshots](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53054684151/artifacts/18366202483)

The HOME screenshots are pinned-simulator captures, not photographs from a physical FM-1. No firmware was flashed; no PR was merged; nothing was published.
