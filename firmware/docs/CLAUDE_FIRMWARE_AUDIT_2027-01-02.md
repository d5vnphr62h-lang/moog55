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

## 2. from patches to songs (source reading, #229 `b90826b2`)

Already there: every patch carries **16 patterns of 16 steps** (`patch_state.h`), with BPM, rate, gate, swing, plus ARP and 960. User slots and migration exist.

Missing for songs: an order list that plays patterns one after another.

**Song mode, smallest version (ChatGPT, after the single candidate branch exists):**
1. `chain[32]` of pattern numbers + `chain_len` in `m55_seq_config_t`; 0 = today's behaviour.
2. Advance only at the pattern end in `seq_tick`, using a **separate play position**. Do not store it in `playback_aux.seq.pattern`: `sync_playback()` copies the whole `seq` on every live edit and would jump the song back.
3. Keep the owner rules: preset change does not stop or rewrite a running song; STOP stops; SAVE stores the shown patch only.
4. This changes the user record: new schema + migration test (schema 5 to 6) before any UI.
5. UI proposal on paper first, owner approves.

Limits to accept for v1: one note per step, no ties, no patch change inside a song. Max 16 different patterns.
Do not type melodies of existing songs into factory data as part of this; the repo is public and that carries rights risk.

## 3. "firmware as DAW", what is and is not there (source reading)

- No handling of incoming MIDI clock/start/stop found in `firmware/app`: the sequencer cannot follow a DAW or another device.
- While a host streams USB audio to the FM-1, the synth output gain is 0 (`app.c`, `usb_host_audio_active`). Recording or playing along over that connection needs a design decision. The firmware as USB audio **source** was not found in the app code.
- Suggested meaning of "DAW" for now: **song mode on the device** (note 2), then MIDI clock in/out, then audio questions.

**Assignment:** write a one-page scope for MIDI clock (follow / send / off) against fm1-base; no code until the owner picks.

## 4. open red check and merge risks

- #236 (`48db4a36`): host check **red**. `assert_external_cv_vco_route` fails: EXT1 to VCO1 1V/oct with amount 1.0 leaves the oscillator phase identical to baseline. Not diagnosed: engine defect or test setup (event applied too late in the render). The 960 feeds EXT1/EXT2, so settle this before song work. Do not weaken the assertion to get green.
- Merging #231 (BLE) into #229 is textually clean, but HOME now acts **on release**. Re-check after merge: HOME cancels SAVE, HOME from Patch Matrix, long press does not also go HOME.
- #229 changes settings/bank indices. The owner's saved settings and 8 user slots must survive flashing: keep the migration harness green and add "save on old build, flash new, load" to the hardware checklist.
- 140 PRs are open. After the candidate branch exists: close superseded ones in batches, each with one line naming where the content lives now. Keep branches.

## 5. two different firmware files, do not mix them up (2 Jan, from repo records; file contents not re-hashed by Claude)

| SHA-256 | What | Contains |
|---|---|---|
| `db6bd7b5…0e1a28` | 35-patch bank build, code head `47e4550c` (#229 line), per `M55_FACTORY_BANK_EXPANSION_2027-01-02.md` | live-edit fix, Patch Matrix line, 35 patches; **no** Bluetooth gesture |
| `d9edfdff…fda6b5` | M55 Pocket 1.01 Beta, commit `22378caf` (29 Dec), as reported by the owner's ChatGPT session | **old**: none of A-D, E4, live-edit fix or new patches |

**Owner to confirm which file is on the device.** Test results only count against that build.
