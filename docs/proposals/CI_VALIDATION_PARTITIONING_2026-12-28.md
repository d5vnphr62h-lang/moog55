# M55 CI validation partitioning — proposal

**Date:** 2026-12-28  
**Baseline:** main at 1d26a9df839d86fc3f7d576098d504b62ca99c76  
**Status:** DESIGN PROPOSAL — not implemented.  
**Scope:** .github/workflows/ci.yml, test scripts and GitHub required-check policy.

## 1. Objective

Separate patch/schema validation and C-DSP/parity checks from browser/UI smoke tests so a patch-only change does not fail merely because a browser binary is unavailable. Preserve the current full validation contract while the split is introduced.

This is not a proposal to reduce test coverage or to make a green CI result possible by skipping relevant tests.

## 2. Verified baseline

Current .github/workflows/ci.yml:

1. Checks out the repository.
2. Rebuilds the standalone player with python3 tools/build_standalone.py.
3. Requires git diff --exit-code -- dist/m55-pocket.html.
4. Runs sh tests/run_all.sh.

Current tests/run_all.sh combines several responsibilities:

- Legacy dsp-c/ C regression, filter-stability and voice-steal checks, C++ header check and JS/C parity.
- Patch generation/validation and patch tests.
- Sequencer/ARP transport tests.
- FM1LINK unit, integration and auto-select tests.
- Optional Playwright UI smoke (currently skipped with an explicit message if the Python Playwright package is absent).
- Active engine-c/ C regression, sanitizers, C++17 header, filter stability, parity v2/v3 and host performance checks.

Therefore, the supplied paths-filter snippet cannot safely classify the current test suite as simply “DSP/patches” versus “UI/bundle”. In particular, tests/** currently contains mixed responsibilities, and bundle integrity is a separate required check in the workflow rather than a cleanly isolated UI test.

## 3. Proposed responsibility boundaries

| Job | Responsibility | Must run when |
|---|---|---|
| patch-schema | JSON structure, patch validator, cable compatibility, factory-patch generation contract and patch regression fixtures | patches/**, web/model.js, patch generator/validator or related tests change |
| dsp-c-parity | Legacy reference checks where applicable, active engine-c/**, C/JS numerical parity, DSP regression, sanitizers and DSP performance checks | engine-c/**, dsp-c/**, web/m55-worklet.js, DSP/parity scripts or their shared headers change |
| transport-midi | Sequencer/ARP transport, MIDI ownership, FM1LINK decoder, integration and reconnect tests | web/transport.js, web/fm1link.js, firmware event adapter, or matching tests change |
| bundle-integrity | Rebuild standalone bundle and require no uncommitted generated diff | Any source included in dist/m55-pocket.html, build tooling, or dist/** changes |
| ui-browser-smoke | Browser rendering, layout and interaction smoke in a known browser environment | web/index.html, CSS, UI/LCD code, bundle or browser tests change |

The categories must be derived from an actual test-to-source map. They must not be inferred solely from directory names.

## 4. Safe migration sequence

### Stage 0 — inventory before splitting

- Map every command in tests/run_all.sh to its exact test files and source dependencies.
- Identify tests that cross categories (for example, patch-model changes that affect AudioWorklet parity or bundle output).
- Record baseline command, toolchain, expected output and exit status on the exact commit.
- Keep the existing workflow unchanged during this inventory.

### Stage 1 — split scripts, preserve the umbrella command

- Extract focused scripts such as tests/run_patch_schema.sh, tests/run_dsp_parity.sh, tests/run_transport_midi.sh, and tests/run_ui_smoke.sh.
- Keep tests/run_all.sh as an umbrella script that invokes every required focused script in deterministic order.
- Do not delete, weaken or silently skip any existing test.
- Verify that running the umbrella script produces the same test coverage and failure behavior as before the split.

### Stage 2 — split workflow jobs

- Add separate jobs for the focused scripts and for standalone-bundle integrity.
- Use dorny/paths-filter@v3 only after the source/test dependency map exists.
- Include all relevant source paths, generated inputs, test scripts and build tooling in each filter. A change to a shared helper must activate every dependent job.
- Grant only the permissions required by the filter action. For pull-request API inspection, explicitly evaluate whether pull-requests: read is needed for the event type and repository settings.
- Keep the complete umbrella tests/run_all.sh job required until the split jobs have demonstrated equivalent coverage on representative changes.

### Stage 3 — browser smoke policy

- Install and pin a supported Playwright/browser environment before making browser smoke a reliable required check.
- Until then, expose browser smoke as an explicit SKIPPED / ENVIRONMENT UNAVAILABLE result, not as a passing browser test.
- continue-on-error: true may be a temporary containment measure, but it also masks genuine browser regressions. Prefer a separate non-required job with a clear environment status, then remove the non-blocking state when the runner is reliable.
- Do not let a missing Chromium/WebKit binary change the result of DSP/patch validation.

### Stage 4 — branch protection and required status

- GitHub required checks are configured by stable check names, not dynamically per PR category. A conditionally skipped job can therefore leave a required check pending or create an unsafe bypass depending on the workflow structure.
- Prefer an always-running validation-gate job that evaluates the path-filter outputs and the results of all jobs required for the changed paths.
- The gate must fail if a required relevant job failed or was unexpectedly skipped; it may succeed when a job was legitimately irrelevant to the changed files.
- Keep one stable required gate on branch protection. The internal jobs remain independently visible.
- Do not configure only dsp-and-patches as a universal required check if UI/bundle changes could then bypass their required validation.

## 5. Path-filter design considerations

The user's proposed initial filters are a useful starting inventory, not a complete dependency map.

Potential filter families:

- Patch schema: patches/*.json, web/model.js, patch tooling and patch-specific tests.
- DSP/parity: engine-c/**, dsp-c/**, web/m55-worklet.js, C/JS parity harnesses and shared numerical fixtures.
- Transport/MIDI: web/transport.js, web/fm1link.js, transport/MIDI tests and relevant firmware adapters.
- Bundle: all source/build inputs consumed by tools/build_standalone.py, plus dist/**.
- UI: web/index.html, styles, UI/LCD scripts and browser smoke fixtures.

Do not use a blanket tests/** filter as the final classification. It is safe but over-broad; it will trigger DSP validation for unrelated UI tests and can undermine the intended isolation.

## 6. Acceptance criteria

1. A patch-only PR runs patch validation and any dependent DSP/parity tests; it does not depend on a browser binary.
2. An engine-C change runs C regression, sanitizer and parity tests.
3. A transport/MIDI change runs the transport and FM1LINK suites.
4. A UI/CSS change runs bundle integrity and browser smoke when the pinned browser environment is available.
5. A change to any bundle input causes the standalone bundle rebuild/diff check to run.
6. The umbrella tests/run_all.sh continues to cover all required suites during migration.
7. Test counts, commands and exact commit SHA are recorded; skipped tests are not reported as passed.
8. Branch protection has one stable aggregate required check that cannot allow relevant failures to be skipped.
9. A deliberate failing fixture in each job proves that the job is actually enforcing its responsibility.
10. No path-filter omission can make a changed source dependency escape its test job.

## 7. Non-goals and risks

- No immediate rewrite of .github/workflows/ci.yml.
- No deletion or weakening of legacy dsp-c/ reference tests.
- No removal of bundle integrity from required validation.
- No claim that Playwright/WebKit is available on the current runner until verified.
- No changes to protected firmware workflows, target build, FM1Kit audit or release policy.

Decision requested later: approve the test responsibility map and staged extraction before any workflow implementation. This proposal itself does not change CI.
