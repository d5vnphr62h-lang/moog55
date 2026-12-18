# M55 Pocket diagnostic telemetry relay

## What is committed

- `web/m55-telemetry.js`: browser-side, opt-in telemetry.
- `web/diag-config.js`: endpoint configuration; intentionally empty by default.
- `infra/diagnostics-relay/worker.js`: Cloudflare Worker that validates and stores reports using GitHub's Contents API.
- `infra/diagnostics-relay/wrangler.toml`: deployment template.

No GitHub token or other credential is present in the webplayer.

## Storage target

Create a **separate private GitHub repository** named `moog55-diag-logs`. Do not store device session logs in the public source repository. Create a fine-grained GitHub token restricted to that private repository with **Contents: Read and write** only. Store it as the Cloudflare Worker secret `GITHUB_TOKEN`; never put it in this repository or the browser configuration.

## Deploy the relay

1. Install Wrangler and authenticate to the Cloudflare account that will host the Worker.
2. In `infra/diagnostics-relay/wrangler.toml`, replace `OWNER/moog55-diag-logs` with the actual private logs repository owner/name.
3. From `infra/diagnostics-relay/`, run `wrangler secret put GITHUB_TOKEN` and paste the fine-grained token into the secure prompt.
4. Deploy with `wrangler deploy`. Copy the resulting HTTPS Worker URL.
5. Deploy the Durable Object binding and migration declared in `wrangler.toml` with the Worker. The Worker enforces a Durable Object rate limit of 20 accepted reports per source-IP hash per 10-minute window and 500 globally per 10-minute window. It also reserves a SHA-256 digest before storage to block concurrent replay and records successful digests for 24 hours. Cloudflare's edge-level rate-limit rule remains useful defense in depth, but is not the only rate control. The Worker caps each report at 60 KB, validates the exact GitHub Pages Origin, and stores only an allow-listed schema.
6. Set `window.M55_DIAG_RELAY_URL` in `web/diag-config.js` to the Worker HTTPS URL. Leave it empty to disable uploads.
7. Commit the configuration and publish the webplayer. The user must turn **Auto-upload** on once in the DIAG panel and accept the disclosure.

The browser sends only to the Worker. GitHub authentication happens server-side. The logs repository is private; reports are not readable from the public GitHub Pages site.

## Consent, privacy and fallback

- Automatic upload is OFF by default and is enabled only after an explicit confirmation.
- The report includes session ID, timestamp, OS/browser/engine category, runtime capability flags, selected firmware profile, MIDI port counts, audio state, event counts and a bounded recent-event sample. MIDI event bytes can reveal played notes; the consent prompt says this explicitly.
- It excludes the full URL, raw user-agent string, cookies, credentials, raw MIDI port IDs and GitHub tokens. The Worker independently rebuilds an allow-listed payload before writing it.
- The user-facing **Copy JSON** report also redacts the full page URL, raw user-agent string and MIDI port ID suffixes before it can be shared. The in-memory diagnostic view may retain these values for local troubleshooting.
- Uploads are asynchronous; a failure does not block audio or the MIDI UI. Up to five reports are retained for retry. If localStorage is unavailable, the queue falls back to memory and will not survive a page reload.
- Permanent client errors are removed from the retry queue. The Worker maps permanent upstream GitHub 4xx failures (for example 401/404/422) to HTTP 422, maps GitHub rate limiting to HTTP 429 with Retry-After when available, and maps transient 408/409/425/5xx/network failures to retryable server errors. Lifecycle uploads use `fetch` with `keepalive`; there is no `sendBeacon` success claim because it cannot confirm server storage.
- Revoking consent clears the queue and aborts the active browser request where possible. If the relay has already received the request, aborting cannot undo a completed server-side write.
- The Worker uses a GitHub Contents API commit per report. The Durable Object stores hashed client keys, report digests, and short-lived counters/reservations; it does not persist raw IP addresses or raw report bodies. The IP-derived key is pseudonymous data, not a guarantee of anonymity. GitHub API limits still apply.

## What is not yet live

The code is prepared, but telemetry cannot reach GitHub until the private logs repository exists, the Worker is deployed, its secret is configured, and the HTTPS URL is set in `diag-config.js`. Those account-side actions require the repository/Cloudflare owner. The public webplayer will not silently pretend that an unconfigured relay is working.
