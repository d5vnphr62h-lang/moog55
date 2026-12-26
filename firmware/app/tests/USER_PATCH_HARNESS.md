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

GitHub Actions runs the same command on the isolated
`audit/m55-user-patch-harness` branch.

## Coverage

| Test | Contract |
|---|---|
| M55-SLOT-01 | Four independent slots; distinct patch and auxiliary sentinels survive a simulated process restart. |
| M55-MIG-01 | Schema-1 ADSR conversion, canonical INIT auxiliary metadata, and schema-3 rewrite on next SAVE. |
| M55-MIG-02 | Schema-2 DSP/auxiliary preservation, legacy ADSR conversion, and schema-3 rewrite on next SAVE. |
| M55-CORR-01 | Wrong magic/schema/record length, invalid DSP/auxiliary data, and unknown record size are rejected. |
| M55-POWER-01 | App-layer save-error propagation and preservation of the previously stored object in the mock. This is not a physical power-cut or fm1-base A/B-sector test. |
| M55-API-BOUNDARY | Invalid slot and null pointer handling. |

## Known candidate defect under test

The schema-1 path calls `init_legacy_aux()`, which discards the boolean
result from `m55_factory_aux_get()`. If the factory lookup fails, the loader
currently has no demonstrated valid auxiliary state but can still return
success. The regression assertion `M55-MIG-01-FAIL-CLOSED` is expected to
fail on the current candidate until production code handles this failure
safely. This is an intentional red test, not a harness compilation failure.

## Explicit exclusions

- The mock store does not prove fm1-base NOR-flash A/B commit atomicity,
  torn-write recovery, CRC behavior, or power-cut recovery. Those require the
  pinned fm1-base storage test suite or the real host platform implementation.
- The harness does not replace the existing engine panic/event-queue tests.
- No firmware hardware behavior, audio output, MIDI transport, or physical
  flash operation is exercised.
