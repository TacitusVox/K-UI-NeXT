#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter GD STOP study: which code in the delivered fix A resident
can show the GD STOP page, and what each place checks.

usage: python3 -I resident_sites.py <repo>

Reads the fix A build's resident (h4/on/resident-sci.bin, the bytes found
inside the delivered module) and its link map. Disassembles it with the
repository's sh-elf-objdump. Prints symbols, strings, every caller of the
page routine and short windows of K-UI's own code.
"""
import hashlib
import os
import re
import subprocess
import sys

REPO = sys.argv[1]
EV = os.path.join(REPO, "docs/evidence/cdda-deep-fighter-fix-a-build")
BIN = os.path.join(EV, "h4/on/resident-sci.bin")
MAP = os.path.join(EV, "h4/on/resident-sci.map")
KUI = os.path.join(EV, "retail-native-standalone-2397bf1951ca.kui")
OBJDUMP = os.path.join(REPO, ".deps/sh-elf/bin/sh-elf-objdump")
VMA = 0x8C004000
HASHES = {
    BIN: "9fd9844746bc024b1faffdacab0e5b1e6d54396895c3620dcb4a1e4361f3e8ac",
    MAP: "ebe47072982e1f140693decbd69263390fcc52db7fbf4039a91f75af554a41fc",
    KUI: "194f92e692fec899bd108212910ffb62c97eea40921e9c9e028527cf3d8be54b",
}
# Report callers expected in this build (one RET, three GD STOP).
EXPECTED_CALLERS = [0x8C0058A4, 0x8C00693C, 0x8C006AFA, 0x8C006B24]
WINDOWS = [
    ("before-work of every GD call: deliver(wait), report(), then the dispatch "
     "kui_retail_gd_dispatch(&service = R+0x320, r4, r5, 0, function)", 0x8C006818, 0x8C006836),
    ("after-work of an accepted REQUEST (start() inlined above): hook(), deliver(0), report()",
     0x8C0068F8, 0x8C00690A),
    ("site 1: service.error (R+0x33C+48 = service+76) == 1 (KUI_GD_ERROR_IO) -> GD STOP; "
     "otherwise branch to site 2 with T = (function == 0)", 0x8C00692E, 0x8C006946),
    ("site 2: function == 0 and (service.command (R+0x33C+20 = service+48) | result) == 0 "
     "-> GD STOP", 0x8C006AEE, 0x8C006B06),
    ("site 3: result < 0 and (function > 10, == 5, or 6..7) -> GD STOP", 0x8C006B08, 0x8C006B30),
    ("the menu return page (RET), for comparison", 0x8C0058A4, 0x8C0058AE),
]


def sha(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()


for path, digest in HASHES.items():
    if sha(path) != digest:
        sys.exit("%s differs from the hash this study read" % path)
resident = open(BIN, "rb").read()
module = open(KUI, "rb").read()
print("# fix A resident: %s" % os.path.relpath(BIN, REPO))
print("#   %d bytes, SHA-256 %s" % (len(resident), HASHES[BIN]))
print("# delivered module: %s" % os.path.relpath(KUI, REPO))
print("#   SHA-256 %s; the resident's bytes occur %d time(s) in it, at offset %d" % (
    HASHES[KUI], module.count(resident), module.find(resident)))
if module.count(resident) != 1:
    sys.exit("the resident is not inside the delivered module once")

# Link map symbols.
symbols = {}
for line in open(MAP, encoding="utf-8"):
    m = re.match(r"^\s+0x([0-9a-f]{8})\s+([A-Za-z_][\w.]*)\s*(=.*)?$", line)
    if m:
        symbols.setdefault(m.group(2), int(m.group(1), 16))
print("\n## link map symbols")
for name in ("kui_retail_menu_return", "kui_retail_gd_dispatch", "kui_native_standalone_bind",
             "kui_retail_resident_dispatch", "kui_retail_async_irq",
             "__retail_resident_bss_begin", "__retail_resident_bss_end",
             "__retail_hook_stack_bottom", "__retail_hook_stack"):
    print("%-32s %08X" % (name, symbols[name]))
functions = sorted((a, n) for n, a in symbols.items()
                   if n.startswith("kui_") and VMA <= a < VMA + len(resident))

# Strings.
def string_at(text):
    raw = b"\0" + text.encode() + b"\0"
    offset = resident.find(raw)
    if offset < 0 or resident.count(raw) != 1:
        sys.exit("string %r not found once" % text)
    return VMA + offset + 1


build = re.search(rb"BUILD [0-9a-f]{12}", resident).group().decode()
strings = {t: string_at(t) for t in ("GD STOP", "RET", "FN CMD", "LBA COUNT DEST")}
print("\n## strings")
print("%-16s %08X" % (build, VMA + resident.find(build.encode())))
for text, address in strings.items():
    print("%-16s %08X" % (text, address))

# Disassembly.
out = subprocess.run([OBJDUMP, "-D", "-b", "binary", "-m", "sh4", "-EL",
                      "--adjust-vma=0x%08x" % VMA, BIN],
                     check=True, capture_output=True, text=True).stdout
lines = []
for line in out.splitlines():
    m = re.match(r"^\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*\t(.*)$", line)
    if m:
        lines.append((int(m.group(1), 16), m.group(2).replace("\t", " ").strip()))
by_address = {a: i for i, (a, _) in enumerate(lines)}


def loaded(text):
    m = re.search(r"! ([0-9a-f]{1,8})$", text)
    return int(m.group(1), 16) if m and text.startswith("mov.l") else None


# The page routine: what r1 holds when a page label is loaded into r4.
labels = {strings["GD STOP"], strings["RET"]}
routine = set()
for i, (address, text) in enumerate(lines):
    if loaded(text) in labels and text.rstrip().split(" ! ")[0].endswith(",r4"):
        for j in range(max(0, i - 2), i):
            if lines[j][1].split(" ! ")[0].endswith(",r1") and loaded(lines[j][1]) is not None:
                routine.add(loaded(lines[j][1]))
if len(routine) != 1:
    sys.exit("page routine not unique: %s" % sorted(map(hex, routine)))
report = routine.pop()
body = [t for a, t in lines if report <= a < report + 0x80]
shows = [name for name in ("FN CMD", "LBA COUNT DEST") if any(loaded(t) == strings[name] for t in body)]
print("\n## the page routine (static; identified by its labels)")
print("native_reader_report = %08X; loads the row labels %s within its first 128 bytes" % (
    report, ", ".join(shows)))
callers = [a for a, t in lines if loaded(t) == report]
print("callers (literal loads of %08X): %s" % (report, " ".join("%08X" % a for a in callers)))
if callers != EXPECTED_CALLERS:
    sys.exit("callers differ from this study's reading")
for caller in callers:
    owner = [n for a, n in functions if a <= caller][-1]
    label = [loaded(t) for a, t in lines if caller < a <= caller + 4 and loaded(t) is not None]
    name = [k for k, v in strings.items() if v in label]
    print("  %08X in %s, label %s" % (caller, owner, name[0] if name else "?"))

print("\n## windows (K-UI code; R = the word at @r13, the async region)")
for title, begin, end in WINDOWS:
    print("\n# %s" % title)
    for address, text in lines[by_address[begin]:by_address[end] + 1]:
        print("%08X: %s" % (address, text))
