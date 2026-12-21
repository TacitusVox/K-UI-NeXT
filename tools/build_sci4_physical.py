#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild the distributed Standard reader without the virtual VMU with SCI4.

docs/sci4-off-delivered-spec.md 7. For retail-physical.kui this replays Main's
VGA build exactly as tools/build_vga_sd.py does (the reader's recorded source,
then Main's VGA stage change) and requires the distributed bytes: the parent.
It then exchanges the SD driver of the module's SCI resident for SCI4 from
--revision: that revision's src/experimental/sci3/sci3.c, built by its
Makefile.retail-physical-sci4-test and checked by its layout gate. It rebuilds
and requires every other byte of the module to be the parent's: the three
other residents the same bytes, and the entry and the stage the same words but
for the module's size and the addresses of what moved behind the smaller
resident. Source .deps/kos/environ.sh first; the output directory must be new.
"""
import argparse
import bisect
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

import build_vga_sd as vga
from runtime_package import envelope, flatten_elf, verify

ROOT = vga.ROOT
VGA_REVISION = "5032d31d211d56389ed2c845f7a8663cf79aae63"
ROLE = "retail-physical"
# The parent: resources/distribution/apps/games/retail-physical.kui as every
# line ships it on 20 December 2026 (build 5032d31d211d). Pinned here, so the
# tool still proves its parent once the distributed file is its own output.
PARENT_SHA256 = "fa0ef2183584baba718a3910cb1a712fae907be8adc19dd7963f70a6e21d76f6"
RECIPE = "Makefile.retail-physical-sci4-test"
DRIVER = "src/experimental/sci3/sci3.c"
GATE = "tools/check_retail_loader_layout.py"
PARENT_DIR = "build/retail-physical"
SCI4_DIR = "build/retail-physical-sci4-test"
RESIDENTS = ("scif", "sci", "ide", "scia")  # the order retail_stage.S embeds them in
MOVED_FROM = "__retail_resident_sci_blob_end"
KEPT = (("stage.bin", "stage.elf", "stage.map", "entry.elf", "entry.map") +
        tuple("resident-%s.%s" % (name, kind) for name in RESIDENTS for kind in ("bin", "elf", "map")))


def require(condition, message):
    if not condition:
        raise ValueError(message)


def show(revision, name):
    return vga.git("show", revision + ":" + name)


def role_group():
    found = [(baseline, label, role) for baseline, label, roles in vga.GROUPS
             for role in roles if role[0] == ROLE]
    require(len(found) == 1, "tools/build_vga_sd.py no longer names one " + ROLE)
    return found[0]


def gate(tree, directory):
    """The tree's layout gate on one module directory: its answer, parsed."""
    done = subprocess.run([sys.executable, GATE, directory], cwd=tree, capture_output=True, text=True)
    require(done.returncode == 0, "Layout gate refused %s: %s" % (directory, done.stderr.strip()[-400:]))
    return json.loads(done.stdout)


def symbols(directory):
    """Every defined symbol of the stage and the entry with an address (aliases keep their own rows)."""
    table = []
    for elf in ("stage.elf", "entry.elf"):
        for line in subprocess.check_output(["sh-elf-nm", str(directory / elf)], text=True).splitlines():
            fields = line.split()
            if len(fields) == 3 and fields[1] not in "aU":
                table.append((int(fields[0], 16), fields[2]))
    return sorted(table)


def residents(directory):
    return {name: (directory / ("resident-%s.bin" % name)).read_bytes() for name in RESIDENTS}


def account_words(old_front, new_front, old_symbols, new_symbols, sizes):
    """Every differing word of the part in front of the residents, classed.

    old_front and new_front are the entry and the stage of the parent and of
    the new module, without their residents; they have one length. A word may
    differ in two ways only. It is a size: one of the (old, new) pairs in
    sizes (the stage's length). Or it is the address of something at or behind the end of the SCI
    resident's copy in the parent's stage, which moved down: the nearest
    symbol at or below the old word has, in the new table, an address the new
    word lies the same distance above. Returns [(offset, old, new, class,
    symbol)]; raises ValueError at the first word that is neither.
    """
    require(len(old_front) == len(new_front) and len(old_front) % 4 == 0,
            "The entry and the stage changed their length")
    old_symbols = sorted(old_symbols)
    addresses = [address for address, _ in old_symbols]
    new_table = {}
    for address, name in new_symbols:
        new_table.setdefault(name, set()).add(address)
    moved_from = [address for address, name in old_symbols if name == MOVED_FROM]
    require(len(moved_from) == 1, "The parent's stage does not name the end of its SCI resident")
    rows = []
    for offset in range(0, len(old_front), 4):
        old, = struct.unpack_from("<I", old_front, offset)
        new, = struct.unpack_from("<I", new_front, offset)
        if old == new:
            continue
        if (old, new) in sizes:
            rows.append((offset, old, new, "size", ""))
            continue
        found = None
        index = bisect.bisect_right(addresses, old) - 1
        nearest = addresses[index] if index >= 0 else None
        while index >= 0 and addresses[index] == nearest and found is None:
            address, name = old_symbols[index]
            if any(new - there == old - address for there in new_table.get(name, ())):
                found = name + ("+0x%x" % (old - address) if old != address else "")
            index -= 1
        require(found is not None and old >= moved_from[0] and new < old,
                "The entry or the stage differs from the parent's at payload offset 0x%x: %08x became %08x"
                % (offset, old, new))
        rows.append((offset, old, new, "address", found))
    return rows


def account(parent_payload, parent_dir, payload, directory):
    """Every byte of the module against its parent: the residents, then the words in front."""
    old, new = residents(parent_dir), residents(directory)
    for name in RESIDENTS:
        require((new[name] == old[name]) == (name != "sci"),
                "Another resident changed: " + name if name != "sci" else "The SCI resident is still the parent's")
    old_tail = b"".join(old[name] for name in RESIDENTS)
    new_tail = b"".join(new[name] for name in RESIDENTS)
    require(parent_payload.endswith(old_tail) and payload.endswith(new_tail),
            "The module does not end with its four residents")
    front = len(parent_payload) - len(old_tail)
    require(front == len(payload) - len(new_tail), "The entry and the stage changed their length")
    # The entry holds the length of the stage it starts. No other size is in front.
    sizes = {((parent_dir / "stage.bin").stat().st_size, (directory / "stage.bin").stat().st_size)}
    return account_words(parent_payload[:front], payload[:front], symbols(parent_dir), symbols(directory), sizes)


def set_aside(source, target):
    target.mkdir()
    for part in KEPT:
        shutil.copyfile(source / part, target / part)


def exchange(tree, revision, log):
    """Put the revision's SCI4 driver, its recipe and its layout gate in the replayed tree."""
    for name in (DRIVER, RECIPE):
        require(not (tree / name).exists(), "The recorded source already holds " + name)
    parent = gate(tree, PARENT_DIR)
    (tree / GATE).write_bytes(show(revision, GATE))
    require(gate(tree, PARENT_DIR) == parent,
            "The revision's layout gate reads the parent differently from the recorded source's")
    for name in (DRIVER, RECIPE):
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        (tree / name).write_bytes(show(revision, name))
    with log.open("a") as f:
        f.write("SCI4 from %s: %s, %s and %s\n" % (revision, DRIVER, RECIPE, GATE))
    return parent


def qualify(dest, revision, jobs):
    baseline, label, role = role_group()
    build = revision[:12]
    with tempfile.TemporaryDirectory(prefix="sci4-physical-") as folder:
        tree = Path(folder) / "source"
        vga.git("worktree", "add", "-q", "--detach", str(tree), baseline)
        try:
            (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
            payload, mem, _ = vga.compile_roles(tree, (role,), label, jobs, dest / (label + "-original.log"))[ROLE]
            shipped = vga.git("show", vga.BASE + ":resources/distribution/apps/games/" + ROLE + ".kui")
            require(envelope(payload, mem, label) == shipped, "Recorded source no longer gives " + ROLE)
            vga.source_update(tree, VGA_REVISION, True)
            parent_payload, parent_mem, parent_dir = vga.compile_roles(
                tree, (role,), label, jobs, dest / (label + "-vga.log"))[ROLE]
            parent = envelope(parent_payload, parent_mem, VGA_REVISION[:12])
            require(vga.sha(parent) == PARENT_SHA256, "Main's VGA build not reproduced: " + ROLE)
            # The parent's files are set aside before anything else is built:
            # the SCI resident has one fixed place in the tree, and the
            # exchange links the new one there.
            set_aside(parent_dir, dest / "parent")
            parent_gate = exchange(tree, revision, dest / (label + ".log"))
            log = dest / (label + "-sci4.log")
            with log.open("wb") as f:
                made = subprocess.run(["make", "-j" + str(jobs), "-f", RECIPE, "BUILD_ID=" + label, "KUI_SCI3=1",
                                       "KUI_SCI4=1", "KUI_SCI_BUILD_ID=" + build, ROLE],
                                      cwd=tree, stdout=f, stderr=subprocess.STDOUT)
            require(made.returncode == 0, "The exchange did not build: " + log.read_text(errors="replace")[-600:])
            directory = tree / SCI4_DIR
            payload, mem = flatten_elf((directory / "entry.elf").read_bytes())
            rows = account(parent_payload, dest / "parent", payload, directory)
            now = residents(directory)
            # Each resident says its build on its own pages. Three keep the
            # parent's; the exchanged one names this revision and no other.
            require(now["sci"].count(b"BUILD " + build.encode()) == 1 and label.encode() not in now["sci"],
                    "The SCI resident does not name its own build")
            answer = gate(tree, SCI4_DIR)
            capture = answer.get("sci3", {}).get("sci", {}).get("sci4_capture", {})
            require(answer.get("sci3") == {"sci": {"sci4_capture": capture}} and capture.get("leaf") is True,
                    "The layout gate does not report SCI4's capture in the SCI resident alone")
            for key in ("resident-scif", "resident-ide", "resident-scia"):
                require(answer[key] == parent_gate[key], "The layout gate reads %s differently" % key)
            for key in ("scif", "ide", "scia"):
                require(answer["resident_stacks"][key] == parent_gate["resident_stacks"][key],
                        "The %s resident's stack changed" % key)
            names = subprocess.check_output(["sh-elf-nm", str(directory / "stage.elf")])
            require(b" T _kui_native_vga_handoff" in names and b" b _native_vga_profile" in names,
                    "Missing VGA stage implementation")
            blob = envelope(payload, mem, build)
            (dest / "release" / (ROLE + ".kui")).write_bytes(blob)
            set_aside(directory, dest / "sci4")
            (dest / "account.txt").write_text("".join(
                "payload+0x%05x  %08x -> %08x  %s%s\n" % (offset, old, new, kind, "  " + symbol if symbol else "")
                for offset, old, new, kind, symbol in rows))
            tool = vga.git("rev-parse", "HEAD").decode().strip()
            clean = not vga.git("status", "--porcelain", "--untracked-files=no").strip()
            return dict(revision=revision, vga_revision=VGA_REVISION, source=baseline, label=label,
                        tool=dict(commit=tool, clean=clean),
                        parent=dict(sha256=PARENT_SHA256, bytes=len(parent), runtime=verify(parent),
                                    gate=parent_gate),
                        module=dict(sha256=vga.sha(blob), bytes=len(blob), runtime=verify(blob), gate=answer),
                        retained={"resident-%s.bin" % name: vga.sha(now[name]) for name in RESIDENTS if name != "sci"},
                        exchanged={"resident-sci.bin": dict(
                            parent_sha256=vga.sha((dest / "parent" / "resident-sci.bin").read_bytes()),
                            parent_bytes=(dest / "parent" / "resident-sci.bin").stat().st_size,
                            sha256=vga.sha(now["sci"]), bytes=len(now["sci"]), build=build)},
                        account=dict(front_bytes=len(payload) - sum(len(now[name]) for name in RESIDENTS),
                                     words={kind: sum(1 for row in rows if row[3] == kind)
                                            for kind in ("size", "address")}),
                        exchange={name: vga.sha(show(revision, name)) for name in (DRIVER, RECIPE, GATE)})
        finally:
            vga.git("worktree", "remove", "--force", str(tree))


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
        result = qualify(out, revision, args.jobs)
        (out / "qualification.json").write_text(json.dumps(result, indent=2, sort_keys=True) + "\n")
        out.rename(dest)


if __name__ == "__main__":
    main()
