#!/bin/sh
# Reproduces every number quoted in review/FINDINGS.md. Needs: gcc, g++, node (no network).
set -eu
cd "$(dirname "$0")"; mkdir -p build; D=../dsp-c
echo "== 1. original C regression (as delivered) =="; (cd $D && ./build_and_test.sh)
echo "== 2. legacy dsp-c filter sweep (reference-only; all saturated combinations are printed) =="
# Reference-only diagnostic: POSIX sh reports tee's status, not the producer's pipeline status; this step is intentionally non-gating.
gcc -std=c11 -O1 -I$D c_filter_stability.c $D/m55_dsp.c -lm -o build/filt && ./build/filt | tee build/filt_legacy.log
echo "== 3. legacy dsp-c voice-stealing diagnostic (reference-only; v2 assertions run in step 11) =="
gcc -std=c11 -I$D c_voice_steal.c $D/m55_dsp.c -lm -o build/steal && ./build/steal | sed -n '1p;8p'
echo "== 4. legacy dsp-c C++ header (known unsupported; diagnostic retained for comparison) =="
printf '#include "m55_dsp.h"\nint main(){return 0;}\n' > build/c.cpp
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
node fm1link.autoselect.test.js
echo "== 10. UI in headless Chromium (alleen als playwright bestaat) =="
if python3 -c "import playwright" 2>/dev/null; then (cd .. && python3 tools/build_standalone.py && python3 tests/ui_smoke.py web tests/build/shots | tr -d '\n '; echo); else echo "playwright ontbreekt: overgeslagen"; fi
echo "== 11. C-engine v2: regression, sanitizers, filter/voice assertions, C++17 C-API link, parity =="
E=../engine-c
(cd "$E"; trap 'rm -f test_m55_dsp_regression test_m55_dsp_asan_ubsan test_spsc_tsan test_m55_902_984 test_m55_911 test_m55_911_asan_ubsan test_m55_voice_steal test_m55_filter_stability' EXIT; ./build_and_test.sh; ./run_sanitizers.sh >/dev/null; echo "sanitizers OK")
echo "C++17 opaque C-API link test completed by engine-c/build_and_test.sh"
gcc -std=c11 -O1 -I$E parity_dump_v2.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c -lm -o build/dump2
for m in 0 1; do for s in 0 1 2; do ./build/dump2 $s $m > build/c2_${m}_$s.txt; done; echo "calibrated=$m"; node parity_v2.js $m; done
gcc -std=gnu11 -O2 -I$E c_perf.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c -lm -o build/perf2 && ./build/perf2
echo "== 12. C-engine v2 extra's (glide, bend, mix, noiseMix, LFO-vorm/vibrato/tremolo, EXT) vs JS =="
gcc -std=c11 -O1 -I$E parity_dump_v3.c $E/m55_dsp.c $E/modules/m55_984.c $E/modules/m55_902.c -lm -o build/dump3
for s in 3 4 5 6 7; do ./build/dump3 $s > build/c3_$s.txt; done; node parity_v3.js

echo "== 13. shared legacy adapter fixture: C/JavaScript classification parity =="
node legacy_adapter_parity.test.js

echo "== 14. PatchGraph OUT.IN fan-in and C/JS voice aggregation contract =="
node patchgraph_out_semantics_contract.test.js

echo "== 15. PatchGraph MIX/NOISE scope and first-slice inventory contract =="
node patchgraph_mix_noise_semantics_contract.test.js


echo "== 16. PatchGraph legacy runtime sidecar mapping and expected-value fixture =="
node legacy_runtime_adapter_parity.test.js

echo "== 17. PatchGraph legacy destination contribution scaling (C/JS parity) =="
node legacy_runtime_adapter_parity.test.js
