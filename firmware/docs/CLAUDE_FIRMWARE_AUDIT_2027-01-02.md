# Claude firmware audit, 2 Jan 2027

Read-only audit from git history and source. No firmware tests run by Claude. No physical-device claim.
Index of short notes: issue #168.

## A. Firmware line map

| Line | Head | Contains | Checks |
|---|---|---|---|
| `claude/m55-integration-2026-12-31` | `0999e0b2` | baseline (= #203 `d6cfbc0d` + docs), 33 patch files | green at #203 |
| #218 Patch Matrix phase 1 | `d486be09` | baseline + matrix | all green |
| #229 factory bank 35 + settings migration | `b90826b2` | baseline + matrix + bank (36 patch files) | all green incl. FM1Kit |
| #223 HOME long-press Bluetooth | `a1cec6a5` | baseline + BLE, **no matrix, no new bank** | all green |
| #231 sequencer BPM UX | `f4bede18` | on top of #223 | host/persistence green |
| #220, #225, #235, #236 | #236 `48db4a36` | matrix route tests/audit, **not in #229** | #236 host red |
| #226 bank 35 (earlier variant) | `af1d145f` | **not in #229** | see PR |
| #222, #230, #232, #234 song work | #232 `c2fbfe69` | **not built on current firmware** (old base, 13 patches, web/shared code) | none for firmware |
| #194 UI/seq | `2cdf7441` | old line, does not contain the baseline | host only |
| `main` | `d9aaad41` | no current firmware | - |

**No single head contains matrix + new bank + Bluetooth.**
Trial merges (`git merge-tree`, no tests): #229 + #231 clean, #229 + #236 clean.

### Assignments
1. Create one candidate branch `firmware/m55-next` from #229, merge #231 (brings #223), then the tests of #236 once green. Exact-head CI incl. FM1Kit. One package + SHA-256.
2. Then close as superseded (keep branches): #194, #226 (after checking nothing unique is wanted).
3. Every new firmware PR targets that one branch. No new stacks.
4. Owner: which build did you flash on 2 Jan (commit or SHA-256)? Record it here; without it no test result can be tied to code.
