#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild the installed SD readers with the start-up fixes in their stage only.

docs/startup-fixes-every-reader.md; the low-area keep list,
docs/freestyle-low-keep-spec.md, where the revision has it. For each reader this replays Main's VGA
build exactly as tools/build_vga_sd.py does (the reader's recorded source,
then Main's VGA stage change) and requires Main's shipped bytes. It then adds
the start-up fixes of --revision to the stage, rebuilds, and requires every
part that runs during play (the residents, the worker, their relocation
tables) to be the same bytes. Source .deps/kos/environ.sh first; the output
directory must be new.
"""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

import build_vga_sd as vga
from runtime_package import envelope, verify

ROOT = vga.ROOT
VGA_REVISION = "5032d31d211d56389ed2c845f7a8663cf79aae63"
# Round 1 (the owner's decision of 6 December 2026): Standard VMU On is
# admitted by exact bytes and waits for a K-UI round.
ROLES = ("retail-native-dual", "retail-native-dual-a1", "retail-physical",
         "zso-boot", "lzo-boot", "retail-native-standalone")
STAGE_END_LIMIT = 0x8cf00000
# Whole files the fixes add or change. native_game_vga_stage.inc must be
# Main's 5032d31d version in the replayed tree before it is replaced.
FILES = ("include/kui/stage_leftover_clear.h", "include/kui/game_tv60.h",
         "include/kui/game_tv60_catalog.inc", "src/loader/stage_startup_fix_policy.h",
         "src/loader/stage_leftover_clear_leaf.inc", "src/loader/native_game_vga_stage.inc")
# docs/freestyle-low-keep-spec.md: the low-area keep list. A revision has
# both files or neither; without them the tool builds round 1 as before.
LOW_FILES = ("include/kui/game_low_keep.h", "include/kui/game_low_keep_catalog.inc")
STAGE = "src/loader/retail_stage.c"
TARGET = "include/kui/target.h"
# The fixes' own lines in retail_stage.c, each found exactly once in the
# revision and placed after an anchor found exactly once in the replayed tree.
POLICY_INCLUDE = '#include "stage_startup_fix_policy.h"\n'
CLEAR_BEGIN = "#if KUI_STAGE_LEFTOVER_CLEAR\n#if defined(KUI_RETAIL_CE)"
CLEAR_CALL = "#if KUI_STAGE_LEFTOVER_CLEAR\n    leftover_clear();\n#endif\n"
TV60_CALL = "#if KUI_NATIVE_GAME_VGA_STAGE && KUI_GAME_TV60\n    native_tv60_identify(ip);\n#endif\n"
TV60_ERROR = ("#if defined(KUI_GAME_TV60) && KUI_GAME_TV60 && !KUI_NATIVE_GAME_VGA_STAGE\n"
              '#error "KUI_GAME_TV60 needs the VGA catalog\'s stage (docs/pal-60hz-tv-catalog.md)"\n#endif\n')
LOW_CALL = "#if KUI_NATIVE_GAME_VGA_STAGE && KUI_GAME_LOW_KEEP\n    native_low_keep_identify(ip, boot);\n#endif\n"
LOW_ERROR = ("#if defined(KUI_GAME_LOW_KEEP) && KUI_GAME_LOW_KEEP && !KUI_NATIVE_GAME_VGA_STAGE\n"
             '#error "KUI_GAME_LOW_KEEP needs the VGA catalog\'s stage (docs/freestyle-low-keep-spec.md)"\n#endif\n')
VGA_INCLUDE = '#include "native_game_vga_policy.h"\n'
VGA_INC_BLOCK = '#if KUI_NATIVE_GAME_VGA_STAGE\n#include "native_game_vga_stage.inc"\n#endif\n'
CRC_LINE = "    boot_crc = kui_retail_crc32(0, boot, exec_bytes);\n"
VGA_CALL = "#if KUI_NATIVE_GAME_VGA_STAGE\n    native_vga_identify(ip,boot);\n#endif\n"
MAIN = "void kui_retail_stage_main(const uint8_t *wire) {\n"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def once(text, needle, what):
    require(text.count(needle) == 1, what + ": expected exactly once")
    return text.index(needle)


def show(revision, name):
    return vga.git("show", revision + ":" + name)


def clear_block(source):
    """The leftover clear's definition, from its #if to the matching #endif."""
    begin = once(source, CLEAR_BEGIN, "leftover clear definition")
    end = once(source[begin:], "\n#endif\n\n#if KUI_STAGE_LOW_CHECK", "leftover clear end")
    return source[begin:begin + end] + "\n#endif\n"


def fix_update(tree, revision, log):
    """Add the revision's start-up fixes to a tree holding Main's VGA stage."""
    names = vga.git("ls-tree", "--name-only", revision, "--", *FILES, *LOW_FILES).decode().split()
    if "src/loader/stage_startup_fix_policy.h" not in names:
        return []  # no start-up fix is a default yet: the parent is rebuilt as is
    low = tuple(n for n in LOW_FILES if n in names)
    require(low in ((), LOW_FILES), "Low-area keep files incomplete at " + revision)
    require(set(names) == set(FILES + low), "Start-up fix files incomplete at " + revision)
    inc = FILES[-1]
    require((tree / inc).read_bytes() == show(VGA_REVISION, inc),
            "Replayed tree's VGA stage is not Main's 5032d31d version")
    for name in FILES + low:
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        (tree / name).write_bytes(show(revision, name))
    # The policy header's target macro. Older sources have kui/target.h
    # without KUI_SH_COMPILER: they get the revision's, which must be theirs
    # plus that one block, and nothing in them may name the macro already.
    target = tree / TARGET
    ours = show(revision, TARGET).decode()
    tail = "#define KUI_SH_COMPILER 1\n#endif\n"
    block = ours[ours.index("/* The compiler emits SH code"):ours.index(tail) + len(tail)]
    theirs = target.read_text()
    if "KUI_SH_COMPILER" not in theirs:
        require(theirs == ours.replace(block + "\n", ""), "Replayed tree's " + TARGET + " is not the revision's less KUI_SH_COMPILER")
        named = subprocess.run(["grep", "-rl", "KUI_SH_COMPILER", "src", "include"], cwd=tree,
                               capture_output=True, text=True).stdout.split()
        require(not [n for n in named if n not in FILES + low],
                "Replayed tree already names KUI_SH_COMPILER: %s" % named)
        target.write_text(ours)
    else:
        require(theirs == ours, "Replayed tree has another " + TARGET)
    new = show(revision, STAGE).decode()
    for needle, what in ((POLICY_INCLUDE, "policy include"), (CLEAR_CALL, "clear call"),
                         (TV60_CALL, "TV call"), (TV60_ERROR, "TV error")) + \
            (((LOW_CALL, "low-area keep call"), (LOW_ERROR, "low-area keep error")) if low else ()):
        once(new, needle, what + " in the revision")
    if not low:
        require("KUI_GAME_LOW_KEEP" not in new, "The revision's stage names the low-area keep without its files")
    block = clear_block(new)
    old = (tree / STAGE).read_text()
    for needle, what in ((VGA_INCLUDE, "VGA policy include"), (VGA_INC_BLOCK, "VGA stage include"),
                         (CRC_LINE + VGA_CALL, "CRC and VGA identify"), (MAIN, "stage main")):
        once(old, needle, what + " in the replayed stage")
    require("KUI_STAGE_LEFTOVER_CLEAR" not in old and "KUI_GAME_TV60" not in old and
            "KUI_GAME_LOW_KEEP" not in old, "Replayed stage already names a start-up fix")
    old = old.replace(VGA_INCLUDE, VGA_INCLUDE + POLICY_INCLUDE)
    old = old.replace(VGA_INC_BLOCK, VGA_INC_BLOCK + TV60_ERROR + (LOW_ERROR if low else ""))
    old = old.replace(CRC_LINE + VGA_CALL, CRC_LINE + CLEAR_CALL + VGA_CALL + TV60_CALL + (LOW_CALL if low else ""))
    old = old.replace(MAIN, block + MAIN)
    (tree / STAGE).write_text(old)
    with log.open("a") as f:
        f.write("start-up fixes from %s: %s and %s\n" % (revision, ", ".join(FILES + low), STAGE))
    return list(FILES + low) + [TARGET, STAGE]


def stage_facts(directory):
    """The stage's highest allocated address and the fixes' linked symbols."""
    elf = directory / "stage.elf"
    headers = subprocess.check_output(["sh-elf-readelf", "-SW", str(elf)]).decode().splitlines()
    end = 0
    for line in headers:
        fields = line.replace("[ ", "[").split()
        if len(fields) > 7 and fields[0].startswith("[") and "A" in fields[7]:
            end = max(end, int(fields[3], 16) + int(fields[5], 16))
    symbols = subprocess.check_output(["sh-elf-nm", str(elf)]).decode()
    names = {line.split()[-1] for line in symbols.splitlines() if line.split()}
    return {"stage_end": "%08X" % end,
            "start": "%08X" % int(next(line.split()[0] for line in symbols.splitlines()
                                       if line.split()[-1:] == ["_start"]), 16),
            "leftover_clear": "_kui_stage_leftover_clear" in names and "__kui_stage_leftover_clear" in names,
            "tv60": "_kui_game_tv60_profiles" in names and "_native_tv60_profile" in names,
            "low_keep": "_kui_game_low_keep_profiles" in names and "_native_low_keep_profile" in names,
            "vga": "_kui_native_vga_handoff" in names}


def qualify(dest, revision, jobs):
    results = {}
    for baseline, label, roles in vga.GROUPS:
        roles = tuple(r for r in roles if r[0] in ROLES)
        if not roles:
            continue
        with tempfile.TemporaryDirectory(prefix="startup-fixes-") as folder:
            tree = Path(folder) / "source"
            vga.git("worktree", "add", "-q", "--detach", str(tree), baseline)
            try:
                (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
                log = dest / (label + ".log")
                before = vga.compile_roles(tree, roles, label, jobs, dest / (label + "-original.log"))
                residents = {}
                for name, (payload, mem, directory) in before.items():
                    shipped = vga.git("show", vga.BASE + ":resources/distribution/apps/games/" + name + ".kui")
                    require(envelope(payload, mem, label) == shipped, "Recorded source no longer gives " + name)
                    residents[name] = vga.resident_files(directory)
                vga.source_update(tree, VGA_REVISION, any(r[1] == "Makefile.dc" for r in roles))
                parents = vga.compile_roles(tree, roles, label, jobs, dest / (label + "-vga.log"))
                parent_sha = {}
                for name, (payload, mem, directory) in parents.items():
                    shipped = (ROOT / "resources/distribution/apps/games" / (name + ".kui")).read_bytes()
                    require(envelope(payload, mem, VGA_REVISION[:12]) == shipped,
                            "Main's VGA build not reproduced: " + name)
                    require(vga.resident_files(directory) == residents[name], "VGA parent residents: " + name)
                    parent_sha[name] = vga.sha(shipped)
                changed = fix_update(tree, revision, log)
                after = vga.compile_roles(tree, roles, label, jobs, dest / (label + "-fixes.log"))
                for name, (payload, mem, directory) in after.items():
                    require(vga.resident_files(directory) == residents[name],
                            "Game-time reader, worker or relocation table changed: " + name)
                    facts = stage_facts(directory)
                    require(facts["vga"], "VGA stage missing: " + name)
                    require(facts["start"] == "8CE00000", "Stage not at 8CE00000: " + name)
                    require(not changed or (facts["leftover_clear"] and facts["tv60"]),
                            "Start-up fixes missing from the linked stage: " + name)
                    require(facts["low_keep"] == (LOW_FILES[0] in changed),
                            "Low-area keep list and its files disagree in the linked stage: " + name)
                    require(int(facts["stage_end"], 16) <= STAGE_END_LIMIT, "Stage too large: " + name)
                    blob = envelope(payload, mem, revision[:12])
                    (dest / "release" / (name + ".kui")).write_bytes(blob)
                    kept = dest / "stage" / name
                    kept.mkdir()
                    for part in ("stage.elf", "stage.map", "stage.bin"):
                        require((directory / part).is_file(), "No %s for %s" % (part, name))
                        shutil.copyfile(directory / part, kept / part)
                    relay = sorted(directory.rglob("*stage_asm.o"))  # the recipes name it differently
                    require(len(relay) == 1, "No single stage relay object for " + name)
                    shutil.copyfile(relay[0], kept / "stage_asm.o")
                    for resident in sorted(directory.glob("resident*.elf")):  # for the low layout read
                        shutil.copyfile(resident, kept / resident.name)
                    results[name] = dict(source=baseline, label=label, parent_sha256=parent_sha[name],
                                         sha256=vga.sha(blob), bytes=len(blob), runtime=verify(blob),
                                         retained=residents[name], stage=facts, changed=changed)
            finally:
                vga.git("worktree", "remove", "--force", str(tree))
    require(set(results) == set(ROLES), "Not every round 1 reader was built")
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--revision", default="HEAD")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    dest = args.output.resolve()
    if dest.exists() or args.jobs <= 0 or not shutil.which("sh-elf-gcc"):
        parser.error("use a new output directory, a positive jobs count and the KOS environment")
    revision = vga.git("rev-parse", "--verify", "--end-of-options", args.revision + "^{commit}").decode().strip()
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        out = Path(tmp) / "qualified"
        (out / "release").mkdir(parents=True)
        (out / "stage").mkdir()
        results = qualify(out, revision, args.jobs)
        (out / "qualification.json").write_text(json.dumps(
            dict(revision=revision, vga_revision=VGA_REVISION, readers=results), indent=2, sort_keys=True) + "\n")
        out.rename(dest)


if __name__ == "__main__":
    main()
