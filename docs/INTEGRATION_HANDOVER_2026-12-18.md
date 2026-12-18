## Integration candidate: PR #56 + #59 + #60

This branch is created from the current `main` (including merged PR #63's anthracite 27-key keyboard) as a clean integration target.

### Included stack
- PR #56: fail-closed test runner, C++17 public header compatibility, opt-in dual 911 EG-A/EG-B path, source-aware note ownership, C/JS parity and non-destructive FM-1 hardware validation plan.
- PR #59: passive iOS-safe diagnostics, opt-in telemetry, Cloudflare Worker relay template, privacy controls and runtime tests.
- PR #60: channel-aware MIDI ownership, C/JS cable compatibility and 12 factory + 4 user patch-bank contract with separate INIT workbuffer.

### Hardware evidence boundary
Gemini's 18 Dec 2026 stock FM-1 + GarageBand test is native iOS CoreMIDI evidence only: USB-C notes worked with MPE enabled; BLE-MIDI notes worked; encoder/button CC behavior was not observed. It does not validate Web MIDI on iOS, encoder synchronization, or the webplayer's physical two-way control. These remain unverified.

### Integration gates before merge to main
1. Reconcile all PR changes against current main without reverting PR #63 keyboard styling.
2. Verify canonical source and standalone bundle parity; run `sh tests/run_all.sh` and CI on this branch.
3. Keep telemetry disabled by default. Before any live relay use, replace `OWNER/moog55-diag-logs` with the actual private repository, deploy the Worker and Durable Object migration, configure the GitHub token as a Cloudflare secret, and verify origin/rate/replay controls. No secrets or real device logs belong in this repository.
4. Keep stock FM-1 encoder/CC and iOS browser-Web-MIDI claims explicitly unverified.
5. Keep PR #63 merged and unchanged. Do not merge this integration branch automatically; open/maintain a review PR only after validation.

### Known product scope still open
Issue #48 remains open: 12+4 bank framework is not equivalent to completion of source-grounded adapted System 55 patch templates, EG-A/EG-B editor pages, graph editing or FM-1 internal-memory adapter.
