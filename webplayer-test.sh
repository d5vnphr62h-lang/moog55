#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$ROOT"
echo "== Generate WebPlayer assets from shared patch data =="
node tools/build_patches.js
git diff --exit-code -- web/patches.js docs/PATCH_LIBRARY.md
echo "== WebPlayer JavaScript DSP =="
node tests/engine.test.js
echo "== WebPlayer patch model and bank =="
node tests/patches.test.js
echo "== WebPlayer Cabinet / Cable / Matrix =="
node tests/cabinet.test.js
echo "== WebPlayer transport =="
node tests/transport.test.js
echo "== WebPlayer MIDI link =="
node tests/fm1link.test.js
node tests/fm1link.integration.test.js
node tests/fm1link.autoselect.test.js
echo "== Standalone bundle build =="
python3 tools/build_standalone.py
git diff --exit-code -- dist/m55-pocket.html
if [ "${REQUIRE_WEBPLAYER_BROWSER_TESTS:-0}" = "1" ]; then
  python3 -c "import playwright" >/dev/null 2>&1 || { echo "ERROR: Playwright required but unavailable" >&2; exit 1; }
  python3 tests/ui_smoke.py web tests/build/shots
else
  echo "Browser UI test not run: set REQUIRE_WEBPLAYER_BROWSER_TESTS=1 in browser CI."
fi
