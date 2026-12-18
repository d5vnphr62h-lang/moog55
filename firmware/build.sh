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
exec python3 "$BASE_DIR/tools/build.py" "$FW_DIR/app" "$@"
