#!/usr/bin/env sh
set -eu
BASE_DIR=${1:?usage: check_fm1_base_patch.sh PATH_TO_FM1_BASE}
EXPECTED_SHA="e635cda7a27e30d6d20876a5ae2eefac511e4705"
ACTUAL_SHA=$(git -C "$BASE_DIR" rev-parse HEAD)
[ "$ACTUAL_SHA" = "$EXPECTED_SHA" ] || {
  echo "fm1-base SHA mismatch: expected $EXPECTED_SHA, got $ACTUAL_SHA" >&2
  exit 1
}
grep -Fq 'char b[96], *q;' "$BASE_DIR/device/main_fm1.c" || {
  echo "M55 log_frame buffer patch missing" >&2
  exit 1
}
grep -Fq 'put_dec_n' "$BASE_DIR/device/radio.c" || {
  echo "upstream bounded BLE diagnostic formatter missing" >&2
  exit 1
}
echo "fm1-base pin and M55 bounded-log patch: OK"
