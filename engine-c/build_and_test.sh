#!/bin/sh
set -eu
CC=${CC:-cc}
CFLAGS="-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"
$CC $CFLAGS -I. m55_dsp.c modules/m55_984.c modules/m55_902.c test_m55_dsp_regression.c -lm -o test_m55_dsp_regression
./test_m55_dsp_regression
