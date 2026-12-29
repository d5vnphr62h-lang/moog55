#!/usr/bin/env sh
set -eu

FW_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$FW_DIR/.." && pwd)
BASE_DIR="$FW_DIR/.deps/fm1-base"
BASE_REPO="https://github.com/tidelands/fm1-base.git"
BASE_SHA="e635cda7a27e30d6d20876a5ae2eefac511e4705"

if [ ! -d "$BASE_DIR/.git" ]; then
  mkdir -p "$FW_DIR/.deps"
  git clone --no-checkout "$BASE_REPO" "$BASE_DIR"
fi

git -C "$BASE_DIR" remote set-url origin "$BASE_REPO"
git -C "$BASE_DIR" fetch --depth 1 origin "$BASE_SHA"
git -C "$BASE_DIR" checkout --detach "$BASE_SHA"
git -C "$BASE_DIR" submodule update --init --recursive

# fm1-base e635cda bounds its BLE-stack diagnostic formatters. M55 also
# needs a larger log_frame scratch buffer for the independent BT ll readout.
git -C "$BASE_DIR" apply "$FW_DIR/patches/fm1-base-main-log-buffer.patch"
sh "$FW_DIR/tests/check_fm1_base_patch.sh" "$BASE_DIR"

# Guard the SPL-started Felucca update loader independently of app flash state.
LOADER_PATCH="$FW_DIR/patches/fm1-base-loader-dual-jedec.patch"
if ! git -C "$BASE_DIR/bsp" apply --reverse --check "$LOADER_PATCH" >/dev/null 2>&1; then
  git -C "$BASE_DIR/bsp" apply "$LOADER_PATCH"
fi

# Compile and verify both supported JEDEC identities plus app/loader flash gates.
sh "$FW_DIR/tests/check_dual_nor_support.sh" "$BASE_DIR"

python3 "$FW_DIR/sync_engine.py"
python3 "$FW_DIR/generate_factory_patches.py"

IS_HOST=0
for arg in "$@"; do
  [ "$arg" = "--host" ] && IS_HOST=1
done
if [ "$IS_HOST" -eq 0 ]; then
  # The own MPL-2.0 BLE stack avoids JieLi's Bluetooth libraries; the pinned
  # setup still fetches the JieLi compiler and the three package SDK files.
  "$BASE_DIR/tools/setup_toolchain.sh" --only jieli,ac79-sdk
fi

exec python3 "$BASE_DIR/tools/build.py" "$FW_DIR/app" "$@"
