# Song patch expansion — 2027-01-02

## Owner-approved scope

- Update only the sequencer data for the existing ALIEN DRONE, MONO GLIDE, PULSE VAR and ENGINE IN G patches. Their sound parameters, FX, macros and cable topology must remain unchanged.
- Add three new factory patches inspired by Shine On You Crazy Diamond, Autobahn and Cars.
- Preserve the earlier DISCO CIRCUIT, CHARIOTS FIRE and RAINGLASS GTR pattern corrections carried by the base branch.

## Existing patch pattern updates

| Existing patch | Track reference | BPM | Change |
|---|---|---:|---|
| ALIEN DRONE | Riders on the Storm | 104 | 16-step note/gate/accent pattern |
| MONO GLIDE | Oxygène Part IV | 118 | 16-step note/gate/accent pattern |
| PULSE VAR | Blue Monday | 130 | 16 active gates with supplied accents |
| ENGINE IN G | Da Funk | 111 | supplied mixed gate pattern and accents |

The file diff for each existing patch is restricted to `seq.bpm` and `seq.patterns[0]`. Other patch fields were not edited.

## New factory patches

| Index | ID | Display name | Track reference | BPM |
|---:|---|---|---|---:|
| 34 | `shine-on-you-crazy-diamond` | SHINE ON | Pink Floyd — Shine On You Crazy Diamond | 68 |
| 35 | `autobahn` | AUTOBAHN | Kraftwerk — Autobahn | 160 |
| 36 | `cars` | CARS | Gary Numan — Cars | 129 |

The shared factory directory previously contained 32 factory records at indices 1–12 and 14–33. Index 13 remains reserved for the separate RAM-only INIT/working patch and is not reused. The three new factory records therefore use 34–36, bringing the shared factory directory to 35 records.

The shared patch JSON schema maximum index was raised from 33 to 36. This is a schema-level expansion only; it is not evidence that every downstream firmware or device bank has already been updated or proven to enumerate 35 patches.

## Parameter mapping and limitations

- Oscillator wave indices follow the current M55 model: SIN=0, TRI=1, SAW=2, PUL=3. The Autobahn square request is approximated by a 50% pulse wave; the engine does not expose a distinct square enum.
- Oscillator detune cents are stored directly in `params.fine[1]`.
- Envelope times in milliseconds are converted to seconds in the existing ADSR fields.
- Filter envelope amounts are represented by `EG.OUT -> VCF.CV` cables with the supplied amount.
- Delay time 188 ms is stored as 0.188 seconds. Delay mix and feedback are represented in the existing delay fields.
- Shine On and Cars request chorus, but the current M55 shared patch format/runtime has no native chorus processor. Chorus is explicitly documented as unsupported, not silently simulated.
- The current `macros` field is an array of parameter IDs, not a structure for macro labels plus default values. The supplied macro names/values are retained in each new patch's `origin.reconstructed` notes; they are not represented as functioning macro default positions.
- No unsupported effects are claimed as implemented.

## Architecture / release boundary

The M55 repository's `tools/build_patches.js` validates `patches/*.json` and generates `web/patches.js`; it does not read `shared/patches/factory/*.json`. The shared factory directory therefore has its own integration/consumer boundary. The current Moog firmware path must be checked separately before calling the 35-record bank firmware-ready. Do not infer firmware bank capacity from this WebPlayer/shared JSON schema change.

## Tests added

- `tests/song-patch-expansion-contract.test.js` checks the seven song patterns, exact notes/gates/accents/BPM, 16-pattern structure, unique factory IDs/indices, 35 factory records, and new patch index/mapping details.
- `tests/run_all.sh` now invokes this test after `song-pattern-contract.test.js`.

## Validation status

- JSON records and schema were updated through GitHub.
- The new test has been added but has not yet been executed locally in this session.
- GitHub Actions for PR #222 was observed queued at the time of this note; no green CI result is claimed.
- Firmware enumeration, device storage, BLE/MIDI regression, and physical FM-1 testing remain unverified.

## Safety and release boundaries

- No PR merged.
- No firmware flashed.
- No release/deployment performed.
- No licence changed.
