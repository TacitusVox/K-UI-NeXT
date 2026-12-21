#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What two runs of tools/build_sci4_physical.py wrote, in words (host only).

usage: summary.py OUTPUT_A OUTPUT_B

Reads the first output's qualification.json and prints the figures the spec
quotes. Then compares the two outputs file by file. A kept .elf that differs
is compared again without its debug sections (sh-elf-objcopy -g), and a .map
without the per-run names LTO gives its partitions. Exit 1 if the modules,
any .bin, account.txt or qualification.json differ, or an .elf still differs
without its debug sections.
"""
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

a, b = Path(sys.argv[1]), Path(sys.argv[2])
record = json.loads((a / "qualification.json").read_text())
parent, module = record["parent"], record["module"]
print("revision %s (tool at %s, tree %s)" % (record["revision"], record["tool"]["commit"][:12],
                                             "clean" if record["tool"]["clean"] else "WITH LOCAL CHANGES"))
print("recorded source %s, built with label %s; Main's VGA stage change %s" % (
    record["source"][:12], record["label"], record["vga_revision"][:12]))
for name, item in (("parent", parent), ("module", module)):
    run = item["runtime"]
    print("%-7s sha256 %s  %d bytes  build %s  payload %d  CRC32 %s" % (
        name, item["sha256"], item["bytes"], run["build"], run["payload_bytes"], run["crc32"]))
for name, digest in sorted(record["retained"].items()):
    print("retained   %-18s %s" % (name, digest))
for name, item in record["exchanged"].items():
    print("exchanged  %-18s %s (%d bytes, build %s); the parent's: %s (%d bytes)" % (
        name, item["sha256"], item["bytes"], item["build"], item["parent_sha256"], item["parent_bytes"]))
print("in front of the residents: %d bytes; words that differ from the parent's: %d sizes, %d addresses" % (
    record["account"]["front_bytes"], record["account"]["words"]["size"], record["account"]["words"]["address"]))
for name, item in (("parent", parent), ("module", module)):
    gate = item["gate"]
    print("layout gate, %s: stage %s to %s; SCI resident %d bytes to %s, stack %d of %d (%d frames)%s" % (
        name, gate["stage"]["payload_bytes"], gate["stage"]["memory_end"], gate["resident-sci"]["payload_bytes"],
        gate["resident-sci"]["memory_end"], gate["resident_stacks"]["sci"]["conservative_bytes"],
        gate["resident_stacks"]["sci"]["available_bytes"], gate["resident_stacks"]["sci"]["retained_c_frames"],
        "; sci3 %s" % json.dumps(gate["sci3"], sort_keys=True) if "sci3" in gate else "; no SCI3 mark"))
print("the three other residents and their stacks read the same in both: %s" % (
    all(parent["gate"]["resident-" + key] == module["gate"]["resident-" + key] and
        parent["gate"]["resident_stacks"][key] == module["gate"]["resident_stacks"][key]
        for key in ("scif", "ide", "scia"))))

print("\nSecond run, file by file:")
status = 0
names = sorted(str(p.relative_to(a)) for p in a.rglob("*") if p.is_file())
assert names == sorted(str(p.relative_to(b)) for p in b.rglob("*") if p.is_file()), "the two runs wrote different files"
same, logs, debug, maps = 0, 0, [], []
for name in names:
    if (a / name).read_bytes() == (b / name).read_bytes():
        same += 1
    elif name.endswith(".log"):
        logs += 1
    elif name.endswith(".elf"):
        with tempfile.TemporaryDirectory() as tmp:
            for side, folder in (("a", a), ("b", b)):
                subprocess.run(["sh-elf-objcopy", "-g", str(folder / name), tmp + "/" + side], check=True)
            if Path(tmp, "a").read_bytes() == Path(tmp, "b").read_bytes():
                debug.append(name)
            else:
                print("  DIFFERENT without its debug sections: " + name)
                status = 1
    elif name.endswith(".map"):
        strip = lambda text: re.sub(r"\.c\.[0-9a-f]{8}\b|ltrans\d*\S*|cc[A-Za-z0-9]{6}\S*", "", text)
        if strip((a / name).read_text()) == strip((b / name).read_text()):
            maps.append(name)
        else:
            print("  DIFFERENT beyond LTO's per-run names: " + name)
            status = 1
    else:
        print("  DIFFERENT: " + name)
        status = 1
print("  %d of %d files identical, among them the module, every .bin, account.txt and qualification.json" % (same, len(names)))
print("  %d build logs differ (the order of parallel commands)" % logs)
print("  %d .elf differ in their debug sections only: %s" % (len(debug), ", ".join(debug)))
print("  %d .map differ in LTO's per-run names only: %s" % (len(maps), ", ".join(maps)))
for name in ["release/retail-physical.kui", "account.txt", "qualification.json"] + [n for n in names if n.endswith(".bin")]:
    if (a / name).read_bytes() != (b / name).read_bytes():
        status = 1
sys.exit(status)
