# M55 FM-1 controls candidate — 2027-01-01

- Tested code commit: `551aaed6fe22188a5f37f521fa1e132495fd8545`
- Draft PR: https://github.com/d5vnphr62h-lang/moog55/pull/203
- Branch: `work/m55-controls-redraw-2026-12-31`
- Firmware package: `m55pocket.fwsc` — 617,092 bytes, identity `FM-1_1200`
- SHA-256: `76c73dafa2d5b5793f4cc86b341591b858b0969dc0336abea888a0b3aa4e9793`

## Validation for tested code commit

- [M55 FM-1 host validation](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53055676202) — PASS. Includes HOME module cursor, ALGORITHM type jump, module on/off and always-on behavior, HOME K1–K4 feedback, SAVE prompt, octave indicator pixel assertion, every module-page K1–K4 engine/LCD feedback, unused-knob blank/inert checks, C and AudioWorklet regressions, USB host routing, screenshots, and release gate.
- [FM-1 target package](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53055676175) — target build PASS; FM1Kit static package/recovery audit is still QUEUED and is the remaining validation gate.
- [M55 host validation](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53055676245) — PASS, including standalone bundle rebuild and complete host test suite.
- [User-patch persistence and migration harness](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53055676244) — PASS.

## Evidence artifacts

- [FM-1 firmware package and SHA-256 manifest](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53055676175/artifacts/18366373786)
- [Four current HOME simulator screenshots](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53055676202/artifacts/18367960112)
- The screenshots show the revised 46×32 three-row module overview, current K2 value, SELECT-next-module state, and SAVE prompt/slot in the inter-row status strip. They are pinned-simulator captures, not photographs of physical FM-1 hardware. They supersede the earlier HOME captures linked in the previous revision of this index.

No firmware was flashed; no PR was merged; nothing was published.
