# Report: PR #122 — Modules 911A/904B/961/962
Date: 2026-12-22 · Author: Claude · Version: `6a3fccc3635d459fba3103650189d7af36bc97f3`

## Summary
All four modules pass on a real checkout. They were not yet included in CI; that is being added now (next commit).

## Findings
| # | Severity | 🟢/🔵 | Finding | Evidence | Proposal |
|---|---|---|---|---|---|
| 1 | — | 🟢 | C99/C11 PASS, including ASan+UBSan | `gcc -std=c99/c11 -Wall -Wextra -Werror -pedantic` (GCC 13.3) on `tests/c/test_isolated_911a_904b_961_962.c` | — |
| 2 | — | 🟢 | Python 14/14 PASS | `python3 -m pytest` (3.13), 5+4+2+3 | — |
| 3 | medium | 🔵 | Workflow `m55-isolated-module-validation.yml` does not cover these four modules | Workflow file inspected | Add coverage |

## What I Could NOT Test
- No hardware test and no historical source check.
- I did not verify findings about PR #120 from a supplied report (921B Sync semantics, four waveform outputs, 984 mixer, strict-JSON preflight). These remain open.

## Status
Draft, `not_released`, `allowed_in_production: false`. Do not merge.

## Addendum: CI (Finding 3 Resolved)
🟢 Commit `93584a5ec126a412c74a1df711f86844a7dbf318` adds the four modules to `m55-isolated-module-validation.yml`. Jobs `python-tests` and `c99-and-c11` succeeded: https://github.com/d5vnphr62h-lang/moog55/actions/runs/51017890160
