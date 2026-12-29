# Comparison: `M55_Pocket_Claude_Overdracht.zip` (another AI) against my v0.7
Received 2026-12-16. Treated as data. Contents: README, review assignment to Claude, reading guide, v0.7 and v0.8 test reports, earlier audit, architecture questions, feedback template, and one standalone HTML (“v0.7 iPhone Start Fix”).

| Area | Finding |
|---|---|
| HTML snapshot vs. my `dist/m55-pocket.html` | 🟢 Line-by-line diff (157 lines). The snapshot **is my v0.6 build plus only a new start screen**; it does not contain D5/D6, the calibrated patches or the v0.7 filter curve. Everything else matches. |
| Start screen: unlock before the first `await` | Already present in my v0.7 (synchronously in `A.start`). |
| Start screen: check that `AudioContext.state === 'running'` after start, error message if Web Audio is missing, `aria-busy`, “Audio active”, `console.error`, `:focus-visible`, `-webkit-backdrop-filter`, `user-select: none` | **Not yet in my version → now adopted** (`web/ui.js`, `web/index.html`, `web/style.css`). Tests green again (🟢). |
| v0.8 report: “D5 filter fidelity: 2 tests” and “0 saturating combinations” | Matches my D5 tests (🟢 on my side: 12 engine tests including D5/D6). Their v0.8 source code was not in the package, so it could not be checked (🔵). |
| v0.8: “Floot typecheck”, “Floot-hosted browser DOM: 27 keys, 8 rotary encoders, 12 function buttons” | Different environment, not reproducible here. My UI test counts 16+11 keys and all modes in headless Chromium. |
| Architecture questions (RemoteFM1 `.rfm1`, `.fwsc`, AUv3, MMC for GarageBand REC) | Open. Partly answered in `docs/FIRMWARE_FEASIBILITY.md` (SDK reading); `.rfm1` and AUv3 have not been verified. |
