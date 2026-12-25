#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-disc-check-a1-spec.md 5 (fix A1): the stage's exit loop, extracted from the production source as
tests/test_disc_vmu_return_stage.py extracts it, run on shared P1/P2 RAM with KUI_NATIVE_DISC_CHECK_PASS on and off.
With it the record's entries[1] (the disc check) and the early pair's head keep the game's bytes and every kept
entry holds today's patch; without it every entry is patched as today."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
source=(ROOT/"src/loader/vmu_native_passive_stage.inc").read_text()
def body(start):
    brace=source.index("{",start)
    end=brace+1
    depth=1
    while depth:
        depth+=(source[end]=="{")-(source[end]=="}")
        end+=1
    return source[start:end]
def function(name):
    return body(source.index("static void "+name+"("))
marker=source.index("readonly_patch_entry(native_heap.release,e->release_hook);")
loop=body(source.index("for(unsigned i=0;i<native_exits.count;i++) {",marker))
with tempfile.TemporaryDirectory(prefix="disc-check-pass-stage-") as directory:
    (Path(directory)/"disc-check-exit-writer-fixture.h").write_text(
        function("readonly_patch_head")+"\n"+function("readonly_patch_entry")+"\n")
    (Path(directory)/"disc-check-exit-loop-fixture.h").write_text(
        "static void actual_installer_exit_loop(void) {\n"+loop+"\n}\n")
    for switch in (1,0):
        output=Path(directory)/("disc-check-pass-%d"%switch)
        subprocess.run([*shlex.split(os.environ.get("CC","cc")),"-std=c11","-O1","-g",
            "-Wall","-Wextra","-Werror","-Wpedantic","-fsanitize=undefined","-fno-sanitize-recover=all",
            "-fno-omit-frame-pointer","-fno-pie","-no-pie","-ffunction-sections","-fdata-sections",
            "-Wl,--gc-sections","-DKUI_NATIVE_EXIT_RULE_FORMS=1","-DKUI_NATIVE_EARLY_SDK=1","-DKUI_NATIVE_HEAP_V201=1",
            "-DKUI_NATIVE_PD107=1","-DKUI_NATIVE_DISC_CHECK_PASS=%d"%switch,
            "-Iinclude","-I"+directory,"tests/test_disc_check_pass_stage.c",
            "src/core/vmu_native_patch.c","-o",str(output)],cwd=ROOT,check=True)
        subprocess.run([str(output)],cwd=ROOT,check=True)
