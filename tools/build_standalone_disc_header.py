#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay the installed standalone New reader, then add Deep Fighter fix A.

docs/cdda-deep-fighter-fix-a-spec.md 6. The installed standalone is Main's VGA
build 5032d31d211d: tools/build_vga_sd.py made it from the standalone's
recorded source bcbd183b (screen label e5af01888606) with Main's VGA stage
lines from 5032d31d. This tool repeats that replay in a temporary detached
worktree and stops unless it gives the repository's copy of the installed
module byte for byte. It then applies only fix A's commit to the disc header,
the resident and the standalone recipe (git apply, no fuzz), builds once with
the switch off (which must again give the installed bytes) and once with
STANDALONE_DISC_HEADER=1, and labels the new module with this tool's commit.

Source .deps/kos/environ.sh first (sh-elf-gcc on PATH).
usage: build_standalone_disc_header.py OUTPUT [--revision REV] [--jobs N]
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

from build_vga_sd import source_update
from runtime_package import envelope, flatten_elf, verify

ROOT = Path(__file__).resolve().parents[1]
BASELINE = "bcbd183be2f94b56ae257b0b2b3e0175cc39a9c2"  # the standalone's recorded source
BASE_LABEL = "e5af01888606"  # its screen label (BUILD_ID)
VGA = "5032d31d211d56389ed2c845f7a8663cf79aae63"  # Main's VGA stage lines; the envelope build
INSTALLED = "resources/distribution/apps/games/retail-native-standalone.kui"
INSTALLED_SHA256 = "0b657f029ae7e95a0747eeee3c86748d4c9072b5cf804ba2c13881f0adfa8ffb"
FIX = "b3321ec94e3853a9cfa82e88796a9e1ae99a052d"  # fix A (spec 7, commit 1)
FILES = ("include/kui/retail_native_disc.h", "src/loader/retail_resident.S",
         "Makefile.native-standalone-general")
RECIPE = "Makefile.native-standalone-general"
FOLDER = "build/native-standalone-general"
KEPT = ("entry.elf", "stage.elf", "stage_asm.o", "stage.bin", "resident-sci.elf", "resident-sci.bin",
        "resident-sci.map", "stage.map", "entry.map")
LAYOUT = ("_kui_retail_menu_hook", "__retail_resident_binary_end", "__retail_resident_bss_begin",
          "__retail_resident_bss_end", "__retail_hook_stack_bottom", "__retail_hook_stack")


def git(*args, cwd=ROOT):
    return subprocess.check_output(["git", *args], cwd=cwd)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def compile_once(tree, label, switch, jobs, log, dest):
    shutil.rmtree(tree / FOLDER, ignore_errors=True)
    flags = ["BUILD_ID=" + label] + (["STANDALONE_DISC_HEADER=1"] if switch else [])
    with log.open("wb") as f:
        subprocess.run(["make", "-j" + str(jobs), "-f", RECIPE, *flags,
                        FOLDER + "/retail-native-standalone.kui"],
                       cwd=tree, stdout=f, stderr=subprocess.STDOUT, check=True)
    dest.mkdir(parents=True)
    for name in KEPT:
        shutil.copy2(tree / FOLDER / name, dest / name)
    return flatten_elf((tree / FOLDER / "entry.elf").read_bytes())


def symbols(elf):
    table = {}
    for line in subprocess.check_output(["sh-elf-nm", str(elf)]).decode().splitlines():
        parts = line.split()
        if len(parts) == 3:
            table[parts[2]] = int(parts[0], 16)
    return table


def room(table):
    bss = table["__retail_resident_bss_end"] - table["__retail_resident_bss_begin"]
    grow = 0
    while ((table["__retail_resident_binary_end"] + grow + 1 + 31) & ~31) + bss \
            <= table["__retail_hook_stack_bottom"]:
        grow += 1
    return {"layout": {k: f"{table[k]:08x}" for k in LAYOUT},
            "bss_to_stack_bytes": table["__retail_hook_stack_bottom"] - table["__retail_resident_bss_end"],
            "growth_that_still_links": grow}


def build(dest, revision, jobs):
    label = revision[:12]
    installed = git("show", revision + ":" + INSTALLED)
    if sha(installed) != INSTALLED_SHA256:
        raise ValueError("The repository's installed standalone is not 0b657f02...")
    patch = git("diff", FIX + "^", FIX, "--", *FILES)
    with tempfile.TemporaryDirectory(prefix="sd-disc-header-") as folder:
        tree = Path(folder) / "source"
        git("worktree", "add", "-q", "--detach", str(tree), BASELINE)
        try:
            (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
            source_update(tree, VGA, False)
            payload, mem = compile_once(tree, BASE_LABEL, False, jobs, dest / "replay.log", dest / "replay")
            if envelope(payload, mem, VGA[:12]) != installed:
                raise ValueError("The replay does not give the installed standalone")
            subprocess.run(["git", "apply", "-"], input=patch, cwd=tree, check=True)
            payload, mem = compile_once(tree, BASE_LABEL, False, jobs, dest / "off.log", dest / "off")
            if envelope(payload, mem, VGA[:12]) != installed:
                raise ValueError("Fix A with its switch off changes the installed standalone")
            payload, mem = compile_once(tree, label, True, jobs, dest / "on.log", dest / "on")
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
        "revision": revision, "label": label, "baseline": BASELINE, "vga": VGA, "fix": FIX,
        "installed": {"path": INSTALLED, "sha256": sha(installed), "runtime": verify(installed)},
        "new": {"sha256": sha(blob), "bytes": len(blob), "runtime": verify(blob)},
        "switch_off_equals_installed": True,
        "differs_on_vs_off": sorted(n for n in KEPT if n.endswith(".bin") and
                                    (dest / "off" / n).read_bytes() != (dest / "on" / n).read_bytes()),
        "room_off": room(off), "room_on": room(on),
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
