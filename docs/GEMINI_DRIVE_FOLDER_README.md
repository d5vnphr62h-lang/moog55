# M55 Pocket — Gemini Drive handoff folder

This folder is intended as a **read-mostly collaboration handoff**, not as the canonical Git repository. GitHub remains the source of truth for branches, commits, code review and merge history.

## Files to place in the owner's Google Drive folder

Use this folder structure:

```
Moog 55 — Gemini Handoff/
├── GEMINI_START_HERE.md
├── GEMINI_MOBILE_HANDOFF.md
├── PRIOR_CHAT_IDEAS_BACKLOG.md
├── SYSTEM55_1974_CATALOG.md
├── LICENSING_POLICY.md
└── REPOSITORY_MAP.md
```

Recommended source files:
1. `docs/GEMINI_START_HERE.md` — project rules, branch/PR references and collaboration protocol.
2. `docs/GEMINI_MOBILE_HANDOFF.md` — single-file mobile snapshot with selected source code and the key project context.
3. `docs/PRIOR_CHAT_IDEAS_BACKLOG.md` — earlier recorded requirements, ideas and implementation priorities. The two unique ChatGPT shared chats still need transcript-level verification.
4. `docs/SYSTEM55_1974_CATALOG.md` — primary-source-checked historical module complement and semantics.
5. `docs/LICENSING_POLICY.md` — MPL-2.0 project policy and upstream licence boundaries (available on PR #18 branch).
6. `docs/REPOSITORY_MAP.md` — repository structure and PR dependencies (available on PR #18 branch).

Direct source links:
- [GEMINI_START_HERE.md](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/GEMINI_START_HERE.md)
- [GEMINI_MOBILE_HANDOFF.md](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/GEMINI_MOBILE_HANDOFF.md)
- [PRIOR_CHAT_IDEAS_BACKLOG.md](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/PRIOR_CHAT_IDEAS_BACKLOG.md)
- [SYSTEM55_1974_CATALOG.md](https://github.com/d5vnphr62h-lang/moog55/blob/docs/gemini-start-here-and-system55-catalog/docs/SYSTEM55_1974_CATALOG.md)
- [LICENSING_POLICY.md](https://github.com/d5vnphr62h-lang/moog55/blob/docs/repository-map-and-license-policy/docs/LICENSING_POLICY.md)
- [REPOSITORY_MAP.md](https://github.com/d5vnphr62h-lang/moog55/blob/docs/repository-map-and-license-policy/docs/REPOSITORY_MAP.md)

## How Gemini should use this folder

- Read `GEMINI_START_HERE.md` first.
- Treat the handoff files as a dated snapshot, not as the live source of truth.
- Before proposing code changes, inspect the linked live GitHub repository and relevant PRs.
- Do not edit the Drive copy and assume GitHub changed. Any implementation must be made in a focused GitHub feature branch and reviewed through a PR.
- Do not merge PRs, change the MPL-2.0 policy, change the FM-1 panel contract, remove the 13 patches or modify frozen `dsp-c/`.

## Upload and refresh

The ChatGPT Google Drive connector is not available in the current environment (the plugin is disabled by administrator policy), so ChatGPT cannot create files in the supplied Drive folder directly. The owner can save the Markdown files from GitHub to iPhone Files and upload them to this Drive folder. When refreshed, replace the previous dated snapshot and keep the GitHub source URLs in each document.

The Google Drive folder is:
https://drive.google.com/drive/folders/1TbcQK84wFZtsPeXr_ebP5JRHBuqK4FPt
