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
    "m55_patch_editor.h",
    "modules/m55_902.c",
    "modules/m55_902.h",
    "modules/m55_984.c",
    "modules/m55_984.h",
    "modules/m55_911.h",
    "modules/m55_904a.h",
    "modules/m55_921.h",
    "modules/m55_952_ctrl.h",
)

def main() -> None:
    for rel in FILES:
        src = SOURCE / rel
        if not src.is_file():
            raise SystemExit(f"missing canonical M55 source: {src}")
        dst = DEST / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)

    # fm1-base's app build scans only the top-level dsp directory for C files.
    # Keep the canonical module in engine-c/modules, but stage a flat target
    # translation unit and point it at the synchronized module header.
    module_src = SOURCE / "modules" / "m55_911.c"
    module_dst = DEST / "m55_911.c"
    if not module_src.is_file():
        raise SystemExit(f"missing canonical M55 source: {module_src}")
    module_text = module_src.read_text(encoding="utf-8").replace(
        '#include "m55_911.h"', '#include "modules/m55_911.h"'
    )
    module_dst.write_text(module_text, encoding="utf-8")
    module_904a_src = SOURCE / "modules" / "m55_904a.c"
    module_904a_dst = DEST / "m55_904a.c"
    if not module_904a_src.is_file():
        raise SystemExit(f"missing canonical M55 DSP module: {module_904a_src}")
    module_904a_text = module_904a_src.read_text(encoding="utf-8").replace(
        '#include "m55_904a.h"', '#include "modules/m55_904a.h"'
    )
    module_904a_dst.write_text(module_904a_text, encoding="utf-8")
    module_921_src = SOURCE / "modules" / "m55_921.c"
    module_921_dst = DEST / "m55_921.c"
    if not module_921_src.is_file():
        raise SystemExit(f"missing canonical M55 oscillator module: {module_921_src}")
    module_921_text = module_921_src.read_text(encoding="utf-8").replace(
        '#include "m55_921.h"', '#include "modules/m55_921.h"'
    )
    module_921_dst.write_text(module_921_text, encoding="utf-8")


    module_952_src = SOURCE / "modules" / "m55_952_ctrl.c"
    module_952_dst = DEST / "m55_952_ctrl.c"
    if not module_952_src.is_file():
        raise SystemExit(f"missing canonical M55 952 control module: {module_952_src}")
    module_952_text = module_952_src.read_text(encoding="utf-8").replace(
        '#include "m55_952_ctrl.h"', '#include "modules/m55_952_ctrl.h"'
    )
    module_952_dst.write_text(module_952_text, encoding="utf-8")

    # The patch editor is a pure-C main-loop transaction/view-model layer.
    # Stage it as a top-level DSP translation unit for fm1-base's scanner.
    editor_src = SOURCE / "m55_patch_editor.c"
    editor_dst = DEST / "m55_patch_editor.c"
    if not editor_src.is_file():
        raise SystemExit(f"missing canonical M55 patch editor: {editor_src}")
    shutil.copy2(editor_src, editor_dst)

    print(f"synchronized {len(FILES) + 5} canonical M55 DSP files from {SOURCE}")

if __name__ == "__main__":
    main()
