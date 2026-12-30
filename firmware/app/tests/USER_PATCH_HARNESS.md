# M55 user-patch persistence harness

## Purpose

This is an isolated host-only test harness for the production implementation in
`firmware/app/user_patches.c`. The test translation unit includes that source
file directly and supplies only the fm1-base storage API and factory-aux lookup
as deterministic test doubles. It does not duplicate the persistence logic.

## Run locally

From the repository root:

```sh
cc -std=c11 -O0 -g -Wall -Wextra -Werror -pedantic \
  -Ifirmware/app/tests/mocks -Ifirmware/app -Iengine-c \
  firmware/app/tests/user_patches_harness.c \
  -lm -o /tmp/m55-user-patches-harness
/tmp/m55-user-patches-harness
```

GitHub Actions runs this command on the isolated
`audit/m55-user-patch-harness` branch.

## Coverage

| Test | Contract |
|---|---|
| M55-SLOT-01 | Four independent slots; distinct patch and auxiliary sentinels, including 0/100% accent values, survive a simulated process restart. |
| M55-MIG-01 | Schema-1 ADSR conversion, canonical INIT auxiliary metadata, and schema-4 rewrite on next SAVE. |
| M55-MIG-02 | Schema-2 DSP/auxiliary preservation, legacy ADSR conversion, binary-to-percent accent migration, and schema-4 rewrite on next SAVE. |
| M55-MIG-03 | Schema-3 dual-911 DSP preservation, binary-to-percent accent migration, and schema-4 rewrite on next SAVE. |
| M55-CORR-01 | Wrong magic/schema/record length, invalid DSP/auxiliary data (including accent values above 100%), and unknown record size are rejected. |
| M55-POWER-01 | App-layer save-error propagation and preservation of the previously stored object in the mock. This is not a physical power-cut or fm1-base A/B-sector test. |
| M55-API-BOUNDARY | Invalid slot and null pointer handling. |
| M55-MIG-01-FAIL-CLOSED | Schema-1 migration fails closed if the factory INIT auxiliary lookup fails. |

## Known candidate defect under test

The schema-1 path now propagates the result of `m55_factory_aux_get()` and
rejects the migration if canonical INIT auxiliary state cannot be loaded.
The harness contains a negative regression test for this failure path and
requires it to pass.

This correction is limited to the isolated audit branch. It does not change
the original candidate branch.

## Pinned fm1-base storage dependency tests

A separate Actions job checks out fm1-base at the exact dependency pin used by
the candidate build:

`aa9042691c1a51c9c0360a708e9f94196cbd4e8b`

It runs the dependency's four storage tests:

- `storage`: simulated NOR A/B records, torn writes, CRC/corruption and recovery.
- `storage-bounce`: the same storage contract with `APP_STORE_BOUNCE=1`,
  including byte-for-byte comparison of the output.
- `storage-pool`: pool migration, interrupted moves, previous-copy behavior
  and randomized saves/power cuts.
- `storage-pool-bounce`: pool tests with `APP_STORE_BOUNCE=1`.

These are dependency-level tests against the pinned fm1-base source. They do
not replace the M55 app-layer harness and do not prove physical FM-1 flash
behavior.

## Explicit exclusions

- The M55 mock store does not itself prove fm1-base NOR-flash A/B commit
  atomicity, torn-write recovery, CRC behavior, or power-cut recovery; the
  separate pinned dependency job covers its host test model only.
- The harness does not replace the existing engine panic/event-queue tests.
- No firmware hardware behavior, audio output, MIDI transport, or physical
  flash operation is exercised.
