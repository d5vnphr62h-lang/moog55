#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$ROOT"
mkdir -p tests/build tests/build/shots
echo "== Generate WebPlayer assets from shared patch data =="
node tools/build_patches.js
echo "== WebPlayer JavaScript DSP =="
node tests/engine.test.js
echo "== WebPlayer patch model and bank =="
node tests/patches.test.js
node tests/shared_contract.test.js
node tests/audio-graph.test.js
echo "== WebPlayer Cabinet / Cable / Matrix =="
node tests/cabinet.test.js
echo "== WebPlayer transport =="
node tests/transport.test.js
node tests/song-pattern-contract.test.js
echo "== WebPlayer MIDI link =="
node tests/fm1link.test.js
node tests/fm1link.integration.test.js
node tests/fm1link.autoselect.test.js
echo "== Standalone bundle build =="
python3 tools/build_standalone.py
if [ "${REQUIRE_WEBPLAYER_BROWSER_TESTS:-0}" = "1" ]; then
  python3 -c "import playwright" >/dev/null 2>&1 || { echo "ERROR: Playwright required but unavailable" >&2; exit 1; }
  python3 tests/ui_smoke.py web tests/build/shots
  echo "== Test the exact standalone HTML artifact =="
  python3 tests/ui_smoke.py dist/m55-pocket.html tests/build/standalone-shots
else
  echo "Browser UI test not run: set REQUIRE_WEBPLAYER_BROWSER_TESTS=1 in browser CI."
fi
