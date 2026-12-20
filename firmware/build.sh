#!/usr/bin/env sh
set -eu

FW_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$FW_DIR/.." && pwd)
BASE_DIR="$FW_DIR/.deps/fm1-base"
BASE_SHA="aa9042691c1a51c9c0360a708e9f94196cbd4e8b"

if [ ! -d "$BASE_DIR/.git" ]; then
  mkdir -p "$FW_DIR/.deps"
  git clone --no-checkout https://github.com/charlesvestal/fm1-base.git "$BASE_DIR"
fi

git -C "$BASE_DIR" fetch --depth 1 origin "$BASE_SHA"
git -C "$BASE_DIR" checkout --detach "$BASE_SHA"
git -C "$BASE_DIR" submodule update --init --recursive

python3 "$FW_DIR/sync_engine.py"
python3 "$FW_DIR/generate_factory_patches.py"

IS_HOST=0
for arg in "$@"; do
  [ "$arg" = "--host" ] && IS_HOST=1
done
if [ "$IS_HOST" -eq 0 ]; then
  # Gitee advertises the AC79 release as an annotated tag whose tag-object SHA
  # is not the commit SHA. Pre-seed the exact commit before fm1-base's lock
  # checker runs; this keeps the upstream SHA verification and sparse checkout.
  SDK_DIR="$BASE_DIR/.toolchain/ac79-sdk"
  SDK_URL="https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git"
  SDK_TAG="AC79NN_SDK_V1.2.1_2023-12-13"
  SDK_SHA="d179b4484759423312073f5fbb232501aa491047"
  SDK_PATHS="cpu/wl82/tools/uboot.boot cpu/wl82/tools/cfg_tool.bin cpu/wl82/tools/cfg/eq_cfg_hw.bin"
  if [ ! -d "$SDK_DIR/.git" ] || [ "$(git -C "$SDK_DIR" rev-parse HEAD 2>/dev/null || true)" != "$SDK_SHA" ]; then
    rm -rf "$SDK_DIR"
    mkdir -p "$(dirname "$SDK_DIR")"
    git init "$SDK_DIR"
    git -C "$SDK_DIR" remote add origin "$SDK_URL"
    git -C "$SDK_DIR" config remote.origin.promisor true
    git -C "$SDK_DIR" config remote.origin.partialclonefilter blob:none
    git -C "$SDK_DIR" fetch --depth 1 origin "refs/tags/$SDK_TAG:refs/tags/$SDK_TAG"
    # Gitee can time out while serving the large commit pack in hosted CI.
    # First fetch the official release tag above, then use a public mirror that
    # contains the identical locked commit SHA/tree. Keep the blob filter so
    # only the three sparse-checkout files are downloaded; build.py verifies
    # their independent SHA-256 pins before packaging.
    git -C "$SDK_DIR" remote set-url origin https://github.com/msr002/fw-AC79_AIoT_SDK.git
    git -C "$SDK_DIR" fetch --depth 1 --filter=blob:none origin "$SDK_SHA"
    git -C "$SDK_DIR" sparse-checkout set --no-cone $SDK_PATHS
    git -C "$SDK_DIR" checkout --detach "$SDK_SHA"
  fi
  "$BASE_DIR/tools/setup_toolchain.sh" --only jieli,ac79-sdk
fi

exec python3 "$BASE_DIR/tools/build.py" "$FW_DIR/app" "$@"
