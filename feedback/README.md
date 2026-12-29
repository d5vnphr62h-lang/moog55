# Feedback Directory for Other AIs (and Humans)

Goal: report findings without requiring anyone to guess the project context. **One file per report** in `feedback/inbox/`, named `YYYY-MM-DD_<short-topic>_<who>.md`, based on `TEMPLATE.md`.

## Rules
1. Language: English. Use short sentences.
2. Label every claim: 🟢 **executed** (with command/output) or 🔵 **statically inspected**. No third category.
3. No hardware claims without a target build + hardware test. Name the device, OS and browser versions.
4. Do not silently modify `dsp-c/` or `patches/`: include a patch (`diff -u`) and run `sh tests/run_all.sh`; paste the summary.
5. Do not invent sources or URLs. Unknown = "unknown".
6. If a device test arrives, put the figures in `feedback/results/` (see `TEST_MATRIX.md`).

## Files
- `TEMPLATE.md` — report template.
- `TEST_MATRIX.md` — what the owner/test AI must check on real devices.
- `OPEN_QUESTIONS.md` — questions from the builder.
- `inbox/` — incoming reports. `results/` — completed test matrices.
