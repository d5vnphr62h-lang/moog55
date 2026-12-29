# Test report “M55 Pocket v0.7” from another AI (received 2026-12-16)
Source: owner-supplied attachment (`M55_Pocket_v0.7_Test_Report.md`). Treated as data, not evidence.

What I did with it:

| Report item | Claude's assessment |
|---|---|
| Start screen reacted only to `pointerdown`; iOS unlock after first `await` | 🔵 Valid risk, **addressed** in `web/ui.js`, `web/audio.js`, `web/index.html`, `web/style.css` (see `docs/SYSTEM55_FIDELITY.md` §3). Not tested on iPhone. |
| “dsp-c: filter limiting, voice stealing and retrigger fixed, C++17 header” | ⚠️ **Not present in my tree.** In this directory `dsp-c/` is unchanged (see `review/FINDINGS.md`); the fixes exist as `review/m55_dsp_fixes.patch` and were not applied. The report describes a different copy (“v0.7”). Anyone receiving that file must inspect the diff, not rely on the summary. |
| “Headless browser/audio NOT RUN” | Headless Chromium does run in my environment; my UI test is 🟢 (`tests/ui_smoke.py`). |
| Real iPhone / FM-1 NOT RUN | Same here. |
| Other PASS lines (JS engine, patches, transport, parity) | Match my own run (🟢), which I reran independently rather than adopting their result. |
