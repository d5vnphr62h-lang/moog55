#!/bin/sh
set -eu
CC=${CC:-cc}
CFLAGS="-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"
$CC $CFLAGS -I. m55_dsp.c modules/m55_984.c modules/m55_902.c test_m55_dsp_regression.c -lm -o test_m55_dsp_regression
./test_m55_dsp_regression

$CC $CFLAGS -Imodules modules/m55_984.c modules/m55_902.c modules/test_m55_902_984.c -lm -o test_m55_902_984
./test_m55_902_984

$CC $CFLAGS -Imodules modules/m55_911.c modules/test_m55_911.c -lm -o test_m55_911
./test_m55_911

# Strict, allocation-free patchgraph validator; C fixtures are generated from the shared JSON source.
node ../tests/generate_patchgraph_fixtures.js ../tests/fixtures/patchgraph_v1_1.json ../tests/build/patchgraph_fixture.h
$CC $CFLAGS -I. -I../tests/build m55_graph.c test_m55_graph.c -o test_m55_graph
./test_m55_graph
