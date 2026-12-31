#!/bin/sh
set -eu
CC=${CC:-cc}
CFLAGS="-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"
$CC $CFLAGS -I. m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c test_m55_dsp_regression.c -lm -o test_m55_dsp_regression
./test_m55_dsp_regression

$CC $CFLAGS -I. m55_dsp.c m55_patch_editor.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c test_m55_cable_compat_matrix.c -lm -o test_m55_cable_compat_matrix
./test_m55_cable_compat_matrix

$CC $CFLAGS -I. m55_dsp.c m55_patch_editor.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c test_m55_patch_editor.c -lm -o test_m55_patch_editor
./test_m55_patch_editor

$CC $CFLAGS -Imodules modules/m55_984.c modules/m55_902.c modules/test_m55_902_984.c -lm -o test_m55_902_984
./test_m55_902_984

$CC $CFLAGS -Imodules modules/m55_911.c modules/test_m55_911.c -lm -o test_m55_911
./test_m55_911

$CC $CFLAGS -Imodules modules/m55_904a.c modules/test_m55_904a.c -lm -o test_m55_904a
./test_m55_904a

$CC $CFLAGS -Imodules modules/m55_921.c modules/test_m55_921.c -lm -o test_m55_921
./test_m55_921

$CC $CFLAGS -Imodules modules/m55_911.c modules/m55_952_ctrl.c modules/test_m55_952_ctrl.c -lm -o test_m55_952_ctrl
./test_m55_952_ctrl

$CC $CFLAGS -I. test_m55_952_duo.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_952_duo
./test_m55_952_duo

# Run the focused 911/952 state-machine regressions under memory and UB sanitizers.
SAN_CFLAGS="$CFLAGS -fsanitize=address,undefined -fno-omit-frame-pointer"

# Run the DUO DSP regression suite under AddressSanitizer and UndefinedBehaviorSanitizer.
$CC $SAN_CFLAGS -I. test_m55_952_duo.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_952_duo_san
./test_m55_952_duo_san
$CC $SAN_CFLAGS -Imodules modules/m55_911.c modules/test_m55_911.c -lm -o test_m55_911_san
./test_m55_911_san

$CC $SAN_CFLAGS -Imodules modules/m55_911.c modules/m55_952_ctrl.c modules/test_m55_952_ctrl.c -lm -o test_m55_952_ctrl_san
./test_m55_952_ctrl_san

$CC $CFLAGS -I. test_m55_filter_stability.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_filter_stability
./test_m55_filter_stability

$CC $CFLAGS -I. test_m55_voice_steal.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_voice_steal
./test_m55_voice_steal

$CC $SAN_CFLAGS -I. test_m55_filter_stability.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_filter_stability_san
./test_m55_filter_stability_san

$CC $SAN_CFLAGS -I. test_m55_voice_steal.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_voice_steal_san
./test_m55_voice_steal_san
