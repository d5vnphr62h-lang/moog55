#!/bin/sh
set -eu
CC=${CC:-gcc}
COMMON='-std=c11 -O1 -g -Wall -Wextra -Wpedantic -Werror -fno-omit-frame-pointer'
$CC $COMMON -fsanitize=address,undefined -I. m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c test_m55_dsp_regression.c -lm -o test_m55_dsp_asan_ubsan
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./test_m55_dsp_asan_ubsan
$CC $COMMON -fsanitize=thread -pthread -I. m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c test_spsc_threads.c -lm -o test_spsc_tsan
TSAN_OPTIONS=halt_on_error=1 ./test_spsc_tsan

$CC $COMMON -fsanitize=address,undefined -Imodules modules/m55_911.c modules/test_m55_911.c -lm -o test_m55_911_asan_ubsan
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./test_m55_911_asan_ubsan

$CC $COMMON -fsanitize=address,undefined -Imodules modules/m55_904a.c modules/test_m55_904a.c -lm -o test_m55_904a_asan_ubsan
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./test_m55_904a_asan_ubsan

$CC $COMMON -fsanitize=address,undefined -Imodules modules/m55_921.c modules/test_m55_921.c -lm -o test_m55_921_asan_ubsan
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./test_m55_921_asan_ubsan

$CC $COMMON -fsanitize=address,undefined -I. test_m55_filter_stability.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_filter_stability_asan_ubsan
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./test_m55_filter_stability_asan_ubsan

$CC $COMMON -fsanitize=address,undefined -I. test_m55_voice_steal.c m55_dsp.c modules/m55_984.c modules/m55_902.c modules/m55_911.c modules/m55_904a.c modules/m55_921.c -lm -o test_m55_voice_steal_asan_ubsan
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./test_m55_voice_steal_asan_ubsan
