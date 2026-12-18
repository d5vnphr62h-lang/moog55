#!/usr/bin/env python3
"""Synchronize the canonical M55 C renderer into the fm1-base app build directory."""
from pathlib import Path
import shutil

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "engine-c"
DEST = ROOT / "firmware" / "app" / "dsp"

FILES = (
    "m55_dsp.c",
    "m55_dsp.h",
    "modules/m55_902.c",
    "modules/m55_902.h",
    "modules/m55_984.c",
    "modules/m55_984.h",
    "modules/m55_911.c",
    "modules/m55_911.h",
)

def main() -> None:
    for rel in FILES:
        src = SOURCE / rel
        if not src.is_file():
            raise SystemExit(f"missing canonical M55 source: {src}")
        dst = DEST / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)
    print(f"synchronized {len(FILES)} canonical M55 DSP files from {SOURCE}")

if __name__ == "__main__":
    main()
