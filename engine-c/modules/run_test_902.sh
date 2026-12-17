#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BIN="${TMPDIR:-/tmp}/m55_test_902_$$"
trap 'rm -f "$BIN"' EXIT HUP INT TERM
${CC:-cc} -std=c11 -Wall -Wextra -Werror -pedantic -O2 "$ROOT/m55_902.c" "$ROOT/test_m55_902.c" -lm -o "$BIN"
"$BIN"
