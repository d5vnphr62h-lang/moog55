#!/bin/sh
set -eu
CC="${CC:-cc}"
OUT="${TMPDIR:-/tmp}/m55_test_911"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$(dirname "$0")" \
  "$(dirname "$0")/m55_911.c" "$(dirname "$0")/test_m55_911.c" \
  -lm -o "$OUT"
"$OUT"
