#!/bin/sh
# Reproduces every number quoted in review/FINDINGS.md. Needs: gcc, g++, node (no network).
set -eu
cd "$(dirname "$0")"; mkdir -p build; D=../dsp-c
echo "== 1. original C regression (as delivered) =="; (cd $D && ./build_and_test.sh)
echo "== 2. C filter stability sweep (SATURATED lines are defects) =="
gcc -std=c11 -O1 -I$D c_filter_stability.c $D/m55_dsp.c -lm -o build/filt && ./build/filt | grep -c SATURATED || true
echo "== 3. C voice stealing (voice0 must keep note 50 after fix) =="
gcc -std=c11 -I$D c_voice_steal.c $D/m55_dsp.c -lm -o build/steal && ./build/steal | sed -n '1p;8p'
echo "== 4. C++ header =="; printf '#include "m55_dsp.h"\nint main(){return 0;}\n' > build/c.cpp
g++ -std=c++17 -I$D -fsyntax-only build/c.cpp 2>&1 | head -2 || true
echo "== 5. JS engine vs C reference (parity) =="
gcc -std=c11 -O1 -I$D parity_dump.c $D/m55_dsp.c -lm -o build/dump
for s in 0 1 2; do ./build/dump $s > build/c_$s.txt; done; node parity.js
echo "== 6. JS engine behaviour tests =="; node engine.test.js
echo "== 7. host CPU cost of C engine, 8 voices =="; gcc -std=gnu11 -O2 -I$D c_perf.c $D/m55_dsp.c -lm -o build/perf && ./build/perf
echo "== 8. patchbibliotheek: validatie + elke getekende kabel verandert het geluid =="
(cd .. && node tools/build_patches.js) && node patches.test.js
echo "== 9. transport (arp + sequencer, vaste klok) =="; node transport.test.js
node fm1link.test.js
node fm1link.integration.test.js
echo "== 10. UI in headless Chromium (alleen als playwright bestaat) =="
if python3 -c "import playwright" 2>/dev/null; then (cd .. && python3 tools/build_standalone.py && python3 tests/ui_smoke.py web tests/build/shots | tr -d '\n '; echo); else echo "playwright ontbreekt: overgeslagen"; fi
echo "== 11. C-engine v2 (engine-c): regressie, sanitizers, C++17-header, parity met calibratie uit en aan =="
E=../engine-c
(cd "$E"; trap 'rm -f test_m55_dsp_regression test_m55_dsp_asan_ubsan test_spsc_tsan test_m55_902_984 test_m55_911 test_m55_911_asan_ubsan test_m55_904a test_m55_904a_asan_ubsan test_m55_921 test_m55_921_asan_ubsan test_m55_graph' EXIT; ./build_and_test.sh; ./run_sanitizers.sh >/dev/null; echo "sanitizers OK")
g++ -std=c++17 -I$E -fsyntax-only build/c.cpp && echo "C++17 header OK"
gcc -std=c11 -O1 -DM55_ENGINE_V2 -I$E c_filter_stability.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c $E/modules/m55_911.c $E/modules/m55_904a.c $E/modules/m55_921.c -lm -o build/filt2 && echo "saturated combos (v2): $(./build/filt2 | grep -c SATURATED || true)"
gcc -std=c11 -O1 -I$E parity_dump_v2.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c $E/modules/m55_911.c $E/modules/m55_904a.c $E/modules/m55_921.c -lm -o build/dump2
for m in 0 1; do for s in 0 1 2; do ./build/dump2 $s $m > build/c2_${m}_$s.txt; done; echo "calibrated=$m"; node parity_v2.js $m; done
gcc -std=gnu11 -O2 -I$E c_perf.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c $E/modules/m55_911.c $E/modules/m55_904a.c $E/modules/m55_921.c -lm -o build/perf2 && ./build/perf2
gcc -std=gnu11 -O2 -I$E c_perf_fx.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c $E/modules/m55_911.c $E/modules/m55_904a.c $E/modules/m55_921.c -lm -o build/perf_fx && ./build/perf_fx
echo "== 12. C-engine v2 extra's (glide, bend, mix, noiseMix, LFO-vorm/vibrato/tremolo, EXT) vs JS =="
gcc -std=c11 -O1 -I$E parity_dump_v3.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c $E/modules/m55_911.c $E/modules/m55_904a.c $E/modules/m55_921.c -lm -o build/dump3
for s in 3 4 5 6 7 8; do ./build/dump3 $s > build/c3_$s.txt; done; node parity_v3.js
echo "== 13. native dual 911 C / AudioWorklet sample parity (10-second trace) =="
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -I$E/modules 911_parity_dump.c $E/modules/m55_911.c -lm -o build/911_parity_dump
./build/911_parity_dump > build/911_dual_c.txt
node 911_parity.js
echo "== 14. native 921A/921B oscillator module =="

echo "== 15. PatchGraph v1.1 JS contract fixtures (C11 fixtures run in engine-c/build_and_test.sh) =="
node graph.test.js
echo "== 16. protected factory source identity guard =="
node factory_preset_integrity.test.js
echo "== 17. protected factory dry-DSP baseline (review artifact, not golden) =="
node preset_baseline.js
