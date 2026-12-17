#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BIN="${TMPDIR:-/tmp}/m55_test_984_$$"
trap 'rm -f "$BIN"' EXIT HUP INT TERM
${CC:-cc} -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/m55_984.c" "$ROOT/test_m55_984.c" -lm -o "$BIN"
"$BIN"
