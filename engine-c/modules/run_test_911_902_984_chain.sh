#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BIN="${TMPDIR:-/tmp}/m55_test_chain_$$"
trap 'rm -f "$BIN"' EXIT HUP INT TERM
${CC:-cc} -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/m55_911.c" "$ROOT/m55_902.c" "$ROOT/m55_984.c" \
 "$ROOT/test_m55_911_902_984_chain.c" -lm -o "$BIN"
"$BIN"
