#!/bin/sh
# M55 Patch Preflight: repeatable host-side regression gate for patch work.
# Usage: sh tools/m55_patch_preflight.sh [--help]
# Requires: a POSIX shell and a C11 compiler (CC may override cc).
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
ENGINE="$ROOT/engine-c"
CC=${CC:-cc}
usage() {
cat <<'USAGE'
M55 Patch Preflight
  sh tools/m55_patch_preflight.sh
Runs the engine-c host regression suite: DSP regression, 902/984 and 911 module tests,
and 960 EXT1/EXT2 CV-to-VCO pitch renderer-effect checks. The broader cable matrix,
patch editor, sanitizer, filter stability and voice-steal tests are not run by this wrapper;
see tests/run_all.sh and the project preflight scope reconciliation.
Environment: CC=clang sh tools/m55_patch_preflight.sh
HOST ONLY: does not build or flash FM-1 firmware and cannot certify physical
audio, USB/BLE MIDI, screen, timing or persistence. See the hardware checklist.
USAGE
}
case "${1:-}" in --help|-h) usage; exit 0 ;; "") ;; *) echo "Unknown argument: $1" >&2; usage >&2; exit 2 ;; esac
if ! command -v "$CC" >/dev/null 2>&1; then echo "ERROR: C compiler '$CC' not found." >&2; exit 127; fi
if [ ! -x "$ENGINE/build_and_test.sh" ]; then echo "ERROR: missing executable $ENGINE/build_and_test.sh" >&2; exit 2; fi
cleanup() {
  rm -f "$ENGINE"/test_m55_dsp_regression "$ENGINE"/test_m55_cable_compat_matrix "$ENGINE"/test_m55_patch_editor "$ENGINE"/test_m55_902_984 "$ENGINE"/test_m55_911 "$ENGINE"/test_m55_960_cv_routes "$ENGINE"/test_m55_904a "$ENGINE"/test_m55_921 "$ENGINE"/test_m55_952_ctrl "$ENGINE"/test_m55_952_duo "$ENGINE"/test_m55_952_duo_san "$ENGINE"/test_m55_911_san "$ENGINE"/test_m55_952_ctrl_san "$ENGINE"/test_m55_filter_stability "$ENGINE"/test_m55_voice_steal "$ENGINE"/test_m55_filter_stability_san "$ENGINE"/test_m55_voice_steal_san
}
trap cleanup EXIT HUP INT TERM
echo "== M55 patch preflight: host regression =="
echo "Repository: $ROOT"
echo "Compiler: $("$CC" --version | sed -n '1p')"
echo "Target: host only; no device access and no flash writes"
(cd "$ENGINE" && CC="$CC" ./build_and_test.sh)
echo
echo "PASS: canonical engine-c host regression suite completed."
echo "NEXT: complete the hardware checklist separately before accepting a patch on FM-1."
