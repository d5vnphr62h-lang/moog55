#!/bin/sh
# Reproduces every number quoted in review/FINDINGS.md. Needs: gcc, g++, node (no network).
set -eu
cd "$(dirname "$0")"
mkdir -p build
D=../dsp-c

echo "== 1. original C regression (as delivered) =="
(cd "$D"; ./build_and_test.sh)

echo "== 2. C filter stability sweep (SATURATED lines are defects) =="
gcc -std=c11 -O1 -I"$D" c_filter_stability.c "$D/m55_dsp.c" -lm -o build/filt
./build/filt > build/filt.out
sat_count=$(awk '/SATURATED/ { n++ } END { print n+0 }' build/filt.out)
echo "saturated combinations: $sat_count"

echo "== 3. C voice stealing (voice0 must keep note 50 after fix) =="
gcc -std=c11 -I"$D" c_voice_steal.c "$D/m55_dsp.c" -lm -o build/steal
./build/steal > build/steal.out
sed -n '1p;8p' build/steal.out

echo "== 4. legacy dsp-c C++17 header compatibility (H1 syntax fix) =="
printf '#include "m55_dsp.h"\nint main(){return 0;}\n' > build/c.cpp
g++ -std=c++17 -I"$D" -fsyntax-only build/c.cpp
echo "legacy dsp-c C++17 header syntax: OK"

echo "== 5. JS engine vs C reference (parity) =="
gcc -std=c11 -O1 -I"$D" parity_dump.c "$D/m55_dsp.c" -lm -o build/dump
for s in 0 1 2; do ./build/dump "$s" > "build/c_$s.txt"; done
node parity.js

echo "== 6. JS engine behaviour tests =="
node engine.test.js

echo "== 7. host CPU cost of C engine, 8 voices =="
gcc -std=gnu11 -O2 -I"$D" c_perf.c "$D/m55_dsp.c" -lm -o build/perf
./build/perf

echo "== 8. patchbibliotheek: validatie + elke getekende kabel verandert het geluid =="
(cd ..; node tools/build_patches.js)
node patches.test.js
node patch_bank.test.js

echo "== 9. transport (arp + sequencer, vaste klok) =="
node transport.test.js
node fm1link.test.js
node fm1link.integration.test.js
node diag.test.js
node telemetry.test.js
node --check ../web/m55-telemetry.js
node telemetry-runtime.test.js
node relay-runtime.test.js

echo "== standalone webplayer build + committed bundle drift check =="
(cd ..; python3 tools/build_standalone.py)
if command -v git >/dev/null 2>&1; then
  (cd ..; git diff --exit-code -- dist/m55-pocket.html) || {
    echo "dist/m55-pocket.html is stale; rebuild and commit the standalone bundle"
    exit 1
  }
fi
if [ -f fm1link.autoselect.test.js ]; then
  node fm1link.autoselect.test.js
else
  echo "fm1link.autoselect.test.js ontbreekt op deze basisbranch: overgeslagen"
fi
node --input-type=module --check < ../infra/diagnostics-relay/worker.js

echo "== 10. UI in headless Chromium (alleen als playwright bestaat) =="
if python3 -c "import playwright" 2>/dev/null; then
  if python3 tests/ui_smoke.py web tests/build/shots > build/ui-smoke.out 2>&1; then
    tr -d '\n ' < build/ui-smoke.out
    echo
  else
    cat build/ui-smoke.out
    exit 1
  fi
else
  echo "playwright ontbreekt: overgeslagen"
fi

echo "== 11. C-engine v2 (engine-c): regressie, sanitizers, C++17-header, parity met calibratie uit en aan =="
E=../engine-c
(
  set -eu
  cd "$E"
  trap 'rm -f test_m55_dsp_regression test_m55_dsp_asan_ubsan test_spsc_tsan test_m55_902_984 test_m55_911 test_m55_911_asan_ubsan' EXIT
  ./build_and_test.sh
  if ./run_sanitizers.sh > ../tests/build/sanitizers.log 2>&1; then
    echo "sanitizers OK"
  else
    cat ../tests/build/sanitizers.log
    exit 1
  fi
)
g++ -std=c++17 -I"$E" -fsyntax-only build/c.cpp
echo "C++17 header (v2) OK"

gcc -std=c11 -O1 -I"$E" engine_c_cable_compatibility.c "$E/m55_dsp.c" "$E/modules/m55_911.c" "$E/modules/m55_984.c" "$E/modules/m55_902.c" -lm -o build/cable_compatibility
./build/cable_compatibility

gcc -std=c11 -O1 -I"$E" c_filter_stability.c "$E/m55_dsp.c" "$E/modules/m55_911.c" "$E/modules/m55_984.c" "$E/modules/m55_902.c" -lm -o build/filt2
./build/filt2 > build/filt2.out
sat_count=$(awk '/SATURATED/ { n++ } END { print n+0 }' build/filt2.out)
echo "saturated combos (v2): $sat_count"

gcc -std=c11 -O1 -I"$E" parity_dump_v2.c "$E/m55_dsp.c" "$E/modules/m55_911.c" "$E/modules/m55_984.c" "$E/modules/m55_902.c" -lm -o build/dump2
for m in 0 1; do
  for s in 0 1 2; do ./build/dump2 "$s" "$m" > "build/c2_${m}_${s}.txt"; done
  echo "calibrated=$m"
  node parity_v2.js "$m"
done

gcc -std=gnu11 -O2 -I"$E" c_perf.c "$E/m55_dsp.c" "$E/modules/m55_911.c" "$E/modules/m55_984.c" "$E/modules/m55_902.c" -lm -o build/perf2
./build/perf2

echo "== 12. C-engine v2 extra's (glide, bend, mix, noiseMix, LFO-vorm/vibrato/tremolo, EXT) vs JS =="
gcc -std=c11 -O1 -I"$E" parity_dump_v3.c "$E/m55_dsp.c" "$E/modules/m55_911.c" "$E/modules/m55_984.c" "$E/modules/m55_902.c" -lm -o build/dump3
for s in 3 4 5 6; do ./build/dump3 "$s" > "build/c3_$s.txt"; done
node parity_v3.js
gcc -std=c11 -O1 -I"$E" parity_dump_911.c "$E/m55_dsp.c" "$E/modules/m55_911.c" "$E/modules/m55_984.c" "$E/modules/m55_902.c" -lm -o build/dump911
./build/dump911 > build/c_911.txt
node parity_911.js
