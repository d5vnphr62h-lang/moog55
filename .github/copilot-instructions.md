# GitHub Copilot Instructions — M55 Pocket
Read `COPILOT_TAKEN.md` first (tasks T1–T6 and acceptance criteria), then `FEEDBACK_AAN_ALLE_AIS.md` and `ROADMAP.md`.

- Write documentation, commit messages and PR text in **English**.
- One data source: `patches/*.json` → `web/model.js`. No decorative cables. The 27 keys remain piano keys, not menus. Keep the horizontal FM-1 layout.
- Never modify `dsp-c/`. New C code belongs in `engine-c/`; every JS↔C deviation gets a name, a flag and a parity scenario.
- Always test with `sh tests/run_all.sh` (requires gcc, g++, node; Playwright is optional). Paste the output into the PR. Mark 🟢 (executed) / 🔵 (inspected) / ⬜ (not done); never write PASS for a test you did not run.
- Do not flash firmware, present flash instructions as proven, or make hardware claims without testing on a physical FM-1.
- Do not invent sources or APIs: for the FM-1 SDK, always provide file + line number.
- One branch and one PR per task (`copilot/<task-id>`).
