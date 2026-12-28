#!/usr/bin/env sh
set -eu

FW_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$FW_DIR/.." && pwd)
BASE_DIR="$FW_DIR/.deps/fm1-base"
BSP_DIR="$BASE_DIR/bsp"
LOADER_PATCH="$FW_DIR/patches/fm1-base-loader-dual-jedec.patch"
BASE_SHA="aa9042691c1a51c9c0360a708e9f94196cbd4e8b"

if [ ! -d "$BASE_DIR/.git" ]; then
  mkdir -p "$FW_DIR/.deps"
  git clone --no-checkout https://github.com/charlesvestal/fm1-base.git "$BASE_DIR"
fi

git -C "$BASE_DIR" fetch --depth 1 origin "$BASE_SHA"
git -C "$BASE_DIR" checkout --detach "$BASE_SHA"
git -C "$BASE_DIR" submodule update --init --recursive

# Keep the SPL-started update loader on the same dual-JEDEC allowlist as the app.
# Apply to the pinned BSP submodule only; the upstream submodule and license stay unchanged.
if git -C "$BSP_DIR" apply --reverse --check "$LOADER_PATCH" >/dev/null 2>&1; then
  :
else
  git -C "$BSP_DIR" apply --check "$LOADER_PATCH"
  git -C "$BSP_DIR" apply "$LOADER_PATCH"
fi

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
