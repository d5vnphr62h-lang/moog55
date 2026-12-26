#!/bin/sh
set -eu
cd "$(dirname "$0")"
node remotefm1-panel.test.js
node remotefm1-panel-sync.test.js
node remotefm1-session.test.js
node remotefm1-runtime-adapter.test.js
