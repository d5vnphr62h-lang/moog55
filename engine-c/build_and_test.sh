#!/bin/sh
set -eu
CC=${CC:-cc}
CXX=${CXX:-c++}
CFLAGS="-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"
CXXFLAGS="-std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror"

$CC $CFLAGS -I. m55_dsp.c modules/m55_984.c modules/m55_902.c test_m55_dsp_regression.c -lm -o test_m55_dsp_regression
./test_m55_dsp_regression

$CC $CFLAGS -Imodules modules/m55_984.c modules/m55_902.c modules/test_m55_902_984.c -lm -o test_m55_902_984
./test_m55_902_984

$CC $CFLAGS -Imodules modules/m55_911.c modules/test_m55_911.c -lm -o test_m55_911
./test_m55_911

$CC $CFLAGS -I. test_m55_voice_steal.c m55_dsp.c modules/m55_984.c modules/m55_902.c -lm -o test_m55_voice_steal
./test_m55_voice_steal

$CC $CFLAGS -I. test_m55_filter_stability.c m55_dsp.c modules/m55_984.c modules/m55_902.c -lm -o test_m55_filter_stability
./test_m55_filter_stability

# C++ can call the C API through an opaque C-owned engine handle. The C++ TU
# never allocates or inspects m55_engine_t, so no atomic ABI equivalence is assumed.
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM
$CC $CFLAGS -I. -c m55_dsp.c -o "$tmpdir/m55_dsp.o"
$CC $CFLAGS -I. -c modules/m55_984.c -o "$tmpdir/m55_984.o"
$CC $CFLAGS -I. -c modules/m55_902.c -o "$tmpdir/m55_902.o"
$CC $CFLAGS -I. -c tests/cpp_engine_fixture.c -o "$tmpdir/cpp_engine_fixture.o"
$CXX $CXXFLAGS -I. tests/cpp_engine_consumer.cpp "$tmpdir/cpp_engine_fixture.o" \
  "$tmpdir/m55_dsp.o" "$tmpdir/m55_984.o" "$tmpdir/m55_902.o" -lm -o "$tmpdir/cpp_engine_consumer"
"$tmpdir/cpp_engine_consumer"
echo "C++17 C-API compile/link/run OK (opaque C-owned engine)"
