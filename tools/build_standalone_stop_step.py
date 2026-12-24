#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay Deep Fighter fix A's standalone New reader, then add diag A.

docs/cdda-deep-fighter-diag-a-spec.md 6. The tool repeats fix A's replay
(tools/build_standalone_disc_header.py) in a temporary detached worktree:
the standalone's recorded source bcbd183b with Main's VGA stage lines from
5032d31d must give the installed module 0b657f02... byte for byte, and with
fix A's diff (b3321ec9) and STANDALONE_DISC_HEADER=1 it must give fix A's
module 194f92e6... (label 2397bf1951ca). It then applies only diag A's diff
(commit 1) to the reader inputs (git apply, no fuzz), builds once with
STANDALONE_STOP_STEP=0, which must again give fix A's module, and once with
STANDALONE_DISC_HEADER=1 STANDALONE_STOP_STEP=1, labelled with this tool's
commit.

Source .deps/kos/environ.sh first (sh-elf-gcc on PATH).
usage: build_standalone_stop_step.py OUTPUT [--revision REV] [--jobs N]
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

from build_standalone_disc_header import (BASE_LABEL, BASELINE, FILES as FIX_A_FILES, FIX as FIX_A,
                                          FOLDER, INSTALLED, INSTALLED_SHA256, KEPT, RECIPE, VGA,
                                          git, room, sha, symbols)
from build_vga_sd import source_update
from runtime_package import envelope, flatten_elf, verify

ROOT = Path(__file__).resolve().parents[1]
FIX_A_LABEL = "2397bf1951ca"  # fix A's replay tool commit, its module's label
FIX_A_SHA256 = "194f92e692fec899bd108212910ffb62c97eea40921e9c9e028527cf3d8be54b"
DIAG = "0dd4c97ed8c198be4569da1feabc6bf8cf4cde88"  # diag A (spec 7, commit 1)
FILES = ("include/kui/native_stop_step.h", "src/loader/retail_async.c", "src/core/retail_gd.c",
         "src/loader/retail_display.c", "src/loader/retail_resident.c", RECIPE)
DISC_HEADER = "STANDALONE_DISC_HEADER=1"
# Beside fix A's kept files: the resident's call graph and stack use (H7, H13).
CALLGRAPH = ("resident-sci.elf.ltrans0.ltrans.ci", "resident-sci.elf.ltrans0.ltrans.su")


def stage_objects(tree):
    folder = tree / FOLDER
    names = sorted(p for p in (folder / "stage").rglob("*.o")) + [folder / "stage_asm.o"]
    return {str(p.relative_to(folder)): sha(p.read_bytes()) for p in names}


def compile_once(tree, label, switches, jobs, log, dest):
    shutil.rmtree(tree / FOLDER, ignore_errors=True)
    flags = ["BUILD_ID=" + label, *switches]
    with log.open("wb") as f:
        subprocess.run(["make", "-j" + str(jobs), "-f", RECIPE, *flags,
                        FOLDER + "/retail-native-standalone.kui"],
                       cwd=tree, stdout=f, stderr=subprocess.STDOUT, check=True)
    dest.mkdir(parents=True)
    for name in KEPT + (CALLGRAPH if switches else ()):
        shutil.copy2(tree / FOLDER / name, dest / name)
    payload, mem = flatten_elf((tree / FOLDER / "entry.elf").read_bytes())
    return payload, mem, stage_objects(tree)


def layout(table):
    out = room(table)
    out["bss_bytes"] = table["__retail_resident_bss_end"] - table["__retail_resident_bss_begin"]
    return out


def build(dest, revision, jobs):
    label = revision[:12]
    installed = git("show", revision + ":" + INSTALLED)
    if sha(installed) != INSTALLED_SHA256:
        raise ValueError("The repository's installed standalone is not 0b657f02...")
    fix_a = git("diff", FIX_A + "^", FIX_A, "--", *FIX_A_FILES)
    diag = git("diff", DIAG + "^", DIAG, "--", *FILES)
    with tempfile.TemporaryDirectory(prefix="sd-stop-step-") as folder:
        tree = Path(folder) / "source"
        git("worktree", "add", "-q", "--detach", str(tree), BASELINE)
        try:
            (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
            source_update(tree, VGA, False)
            payload, mem, _ = compile_once(tree, BASE_LABEL, (), jobs, dest / "replay.log", dest / "replay")
            if envelope(payload, mem, VGA[:12]) != installed:
                raise ValueError("The replay does not give the installed standalone")
            subprocess.run(["git", "apply", "-"], input=fix_a, cwd=tree, check=True)
            payload, mem, _ = compile_once(tree, FIX_A_LABEL, (DISC_HEADER,), jobs, dest / "fix-a.log",
                                           dest / "fix-a")
            if sha(envelope(payload, mem, FIX_A_LABEL)) != FIX_A_SHA256:
                raise ValueError("Fix A's replay does not give fix A's module 194f92e6...")
            subprocess.run(["git", "apply", "-"], input=diag, cwd=tree, check=True)
            payload, mem, stage_off = compile_once(tree, FIX_A_LABEL, (DISC_HEADER, "STANDALONE_STOP_STEP=0"),
                                                   jobs, dest / "off.log", dest / "off")
            if sha(envelope(payload, mem, FIX_A_LABEL)) != FIX_A_SHA256:
                raise ValueError("Diag A with its switch off changes fix A's module")
            payload, mem, stage_on = compile_once(tree, label, (DISC_HEADER, "STANDALONE_STOP_STEP=1"),
                                                  jobs, dest / "on.log", dest / "on")
            blob = envelope(payload, mem, label)
            (dest / "retail-native-standalone.kui").write_bytes(blob)
            # What the built tree held against the recorded source (new files included).
            git("add", "-N", "-A", cwd=tree)  # .deps and build/ are ignored
            (dest / "replay-tree.diff").write_bytes(git("diff", BASELINE, cwd=tree))
        finally:
            git("worktree", "remove", "--force", str(tree))
    off, on = symbols(dest / "off" / "resident-sci.elf"), symbols(dest / "on" / "resident-sci.elf")
    moved = {k: [f"{off[k]:08x}", f"{on[k]:08x}"] for k in sorted(off) if k in on and off[k] != on[k]}
    return {
        "revision": revision, "label": label, "baseline": BASELINE, "vga": VGA, "fix_a": FIX_A, "diag": DIAG,
        "installed": {"path": INSTALLED, "sha256": sha(installed), "runtime": verify(installed)},
        "base": {"label": FIX_A_LABEL, "sha256": FIX_A_SHA256},
        "new": {"sha256": sha(blob), "bytes": len(blob), "runtime": verify(blob)},
        "switch_off_equals_fix_a": True,
        "differs_on_vs_off": sorted(n for n in KEPT if n.endswith(".bin") and
                                    (dest / "off" / n).read_bytes() != (dest / "on" / n).read_bytes()),
        "stage_objects_differ": sorted(k for k in stage_off if stage_off[k] != stage_on.get(k)) +
                                sorted(set(stage_on) - set(stage_off)),
        "room_off": layout(off), "room_on": layout(on),
        "image_growth_bytes": on["__retail_resident_binary_end"] - off["__retail_resident_binary_end"],
        "symbols_only_on": sorted(set(on) - set(off)), "symbols_only_off": sorted(set(off) - set(on)),
        "moved_symbols": moved,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("output", type=Path)
    parser.add_argument("--revision", default="HEAD")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    dest = args.output.resolve()
    if dest.exists() or args.jobs <= 0 or not shutil.which("sh-elf-gcc"):
        parser.error("use a new output directory, a positive jobs count and the KOS environment")
    revision = git("rev-parse", "--verify", "--end-of-options", args.revision + "^{commit}").decode().strip()
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        out = Path(tmp) / "built"
        out.mkdir()
        record = build(out, revision, args.jobs)
        (out / "record.json").write_text(json.dumps(record, indent=2, sort_keys=True) + "\n")
        out.rename(dest)


if __name__ == "__main__":
    main()
