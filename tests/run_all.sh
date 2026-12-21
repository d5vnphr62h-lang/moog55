#!/bin/sh
# Reproduces every number quoted in review/FINDINGS.md. Needs: gcc, g++, node (no network).
set -eu
cd "$(dirname "$0")"
D=../dsp-c
BUILD_DIR=$(mktemp -d "${TMPDIR:-/tmp}/m55-run-all.XXXXXX")
export M55_TEST_BUILD_DIR="$BUILD_DIR"
# Guard the frozen reference tree. Print full status, but fail only when dsp-c/ is dirty.
guard_dsp_c() {
  phase="$1"
  if git -C .. rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    echo "== git status --short ($phase) =="
    git -C .. status --short
    dsp_status=$(git -C .. status --short -- dsp-c/)
    if [ -n "$dsp_status" ]; then
      echo "ERROR: dsp-c/ is not clean ($phase); refusing to continue/finish." >&2
      printf '%s\\n' "$dsp_status" >&2
      return 1
    fi
  else
    echo "git metadata unavailable; dsp-c/ status guard skipped ($phase)"
  fi
}
cleanup() {
  status=$?
  rm -rf "$BUILD_DIR"
  if ! guard_dsp_c after; then status=1; fi
  exit "$status"
}
trap cleanup EXIT
guard_dsp_c before

echo "== 1. original C regression (as delivered) =="; (cd $D && ./build_and_test.sh)
echo "== 2. C filter stability sweep (SATURATED lines are defects) =="
gcc -std=c11 -O1 -I$D c_filter_stability.c $D/m55_dsp.c -lm -o "$BUILD_DIR"/filt && "$BUILD_DIR"/filt | grep -c SATURATED || true
echo "== 3. C voice stealing (voice0 must keep note 50 after fix) =="
gcc -std=c11 -I$D c_voice_steal.c $D/m55_dsp.c -lm -o "$BUILD_DIR"/steal && "$BUILD_DIR"/steal | sed -n '1p;8p'
echo "== 4. C++ header =="; printf '#include "m55_dsp.h"\nint main(){return 0;}\n' > "$BUILD_DIR"/c.cpp
g++ -std=c++17 -I$D -fsyntax-only "$BUILD_DIR"/c.cpp 2>&1 | head -2 || true
echo "== 5. JS engine vs C reference (parity) =="
gcc -std=c11 -O1 -I$D parity_dump.c $D/m55_dsp.c -lm -o "$BUILD_DIR"/dump
for s in 0 1 2; do ./"$BUILD_DIR"/dump $s > "$BUILD_DIR"/c_$s.txt; done; node parity.js
echo "== 6. JS engine behaviour tests =="; node engine.test.js
echo "== 7. host CPU cost of C engine, 8 voices =="; gcc -std=gnu11 -O2 -I$D c_perf.c $D/m55_dsp.c -lm -o "$BUILD_DIR"/perf && ./"$BUILD_DIR"/perf
echo "== 8. patchbibliotheek: validatie + elke getekende kabel verandert het geluid =="
(cd .. && node tools/build_patches.js) && node patches.test.js
echo "== 9. transport (arp + sequencer, vaste klok) =="; node transport.test.js
node fm1link.test.js
node fm1link.integration.test.js
node fm1link.autoselect.test.js
echo "== 10. UI in headless Chromium (alleen als playwright bestaat) =="
if python3 -c "from playwright.sync_api import sync_playwright; import os; p=sync_playwright().start(); ok=os.path.isfile(p.chromium.executable_path); p.stop(); raise SystemExit(0 if ok else 1)" 2>/dev/null; then
  (cd .. && python3 tools/build_standalone.py && python3 tests/ui_smoke.py web "$BUILD_DIR/shots")
else
  echo "Playwright of Chromium-browserbinary ontbreekt: UI smoke expliciet overgeslagen"
fi
echo "== 11. C-engine v2 (engine-c): regressie, sanitizers, C++17-header, parity met calibratie uit en aan =="
E=../engine-c
(cd "$E"; trap 'rm -f test_m55_dsp_regression test_m55_dsp_asan_ubsan test_spsc_tsan test_m55_902_984 test_m55_911 test_m55_911_asan_ubsan' EXIT; ./build_and_test.sh; ./run_sanitizers.sh >/dev/null; echo "sanitizers OK")
g++ -std=c++17 -I$E -fsyntax-only "$BUILD_DIR"/c.cpp && echo "C++17 header OK"
gcc -std=c11 -O1 -I$E c_filter_stability.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c -lm -o "$BUILD_DIR"/filt2 && echo "saturated combos (v2): $("$BUILD_DIR"/filt2 | grep -c SATURATED || true)"
gcc -std=c11 -O1 -I$E parity_dump_v2.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c -lm -o "$BUILD_DIR"/dump2
for m in 0 1; do for s in 0 1 2; do ./"$BUILD_DIR"/dump2 $s $m > "$BUILD_DIR"/c2_${m}_$s.txt; done; echo "calibrated=$m"; node parity_v2.js $m; done
gcc -std=gnu11 -O2 -I$E c_perf.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c -lm -o "$BUILD_DIR"/perf2 && ./"$BUILD_DIR"/perf2
echo "== 12. C-engine v2 extra's (glide, bend, mix, noiseMix, LFO-vorm/vibrato/tremolo, EXT) vs JS =="
gcc -std=c11 -O1 -I$E parity_dump_v3.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c -lm -o "$BUILD_DIR"/dump3
for s in 3 4 5 6; do ./"$BUILD_DIR"/dump3 $s > "$BUILD_DIR"/c3_$s.txt; done; node parity_v3.js


echo "== 13. v1.2 registry ↔ native C cable-compatibility contract =="
node --test ../web/m55-v1-2/m55_v1_2_negative_tests.mjs ../web/m55-v1-2/m55_v1_2_engine_contract_tests.mjs
