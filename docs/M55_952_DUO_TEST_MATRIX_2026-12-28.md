# Model 952 DUO — verification matrix

**Status:** active implementation checklist; tests are not claimed PASS until run against an exact commit SHA.

| ID | Scenario | Expected invariant | Evidence |
|---|---|---|---|
| DUO-01 | OFF / mono baseline | Existing factory and user patch defaults unchanged | C + persistence |
| DUO-02 | First distinct note | A gated; B idle | C + DSP |
| DUO-03 | Second distinct note | A=low, B=high; both gated | C + DSP |
| DUO-04 | Third note between extremes | A/B unchanged | C |
| DUO-05 | New lower extreme | A changes; B remains unchanged | C + DSP isolation |
| DUO-06 | New upper extreme | B changes; A remains unchanged | C + DSP isolation |
| DUO-07 | Release low/high | Remaining pair recomputed without releasing other channel | C + DSP |
| DUO-08 | Release middle | Current extremes unchanged | C |
| DUO-09 | Duplicate source ownership | No duplicate voice; no premature Note Off | app harness |
| DUO-10 | USB/BLE/TRS/local overlap | One source release cannot clear another | app harness |
| DUO-11 | 911 dual EG | EG-A/B remain independent on both voices | DSP regression |
| DUO-12 | Legacy ADSR | Both voice envelope states independent | DSP regression |
| DUO-13 | Panic / CC123 / disconnect | Both channel gates cleared; no stale queued Note On | app harness |
| DUO-14 | Queue exhaustion | Panic barrier restores consistency | app harness |
| DUO-15 | Schema migration | Schemas 1–4 load with 952 OFF defaults; new schema round-trips DUO | persistence |
| DUO-16 | C/JS trace parity | Same note transitions produce matching channel pitches/gates | parity |
| DUO-17 | Sanitizers | No ASan/UBSan findings | host CI |
| DUO-18 | Resource report | Actual target sizeof values and package RAM/pool deltas recorded | host + target CI |
| DUO-19 | Render cost | Mono vs DUO host benchmark; no host result presented as target WCET | host benchmark |
| DUO-20 | Target package | PI32v2 package builds on exact HEAD | target CI |
| DUO-21 | FM1Kit audit | Package/recovery audit completes and passes on exact package | target CI |
| DUO-22 | Physical target | Audio, note separation, CPU/XRUN, USB/BLE, recovery | HARDWARE-PENDING |

## Notes

- The LOW/HIGH allocation is a working 952-inspired policy, not a fully confirmed original-952 algorithm.
- One held note drives channel A only in v1. The later 953's duplicated single-note CV behaviour is not silently attributed to the 952.
- The test oracle must inspect both channel identities, gates, pitches and envelope states; a UI label or voice counter alone is insufficient.
- For every CI-PROVEN claim, record exact commit SHA and workflow run ID.
- Do not merge or flash this branch as part of these tests.
