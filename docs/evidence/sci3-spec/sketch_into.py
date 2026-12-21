#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Link the SCI3 reference sketch into a copy of any reader that the repository builds.

Prototype evidence, not repository code: sizes only, nothing here runs.

usage: sketch_into.py <make-n dump> <target.elf> <sketch.c> <outdir> [extra -D ...]

Reads the output of `make -B -n ... <target.elf>`, takes the reader's own
compile command for sci_stream.c (or, for a block reader, sd_reader.c) and
its own link command, and repeats both with the sketch in the place of the
old driver objects. Nothing in the repository tree is written: every output
goes to <outdir>. Prints the commands it runs. The link keeps the reader's
own -fstack-usage and -fcallgraph-info=su, so the compiler's call graph of
the whole reader lands beside the ELF (reader.elf.ltrans0.ltrans.ci), which
stack_gate.py reads.
"""
import re
import shlex
import subprocess
import sys

OLD = ("sci_stream.o", "sci_sd_bus.o", "sd_reader.o", "retail_sd.o")


def commands(path):
    text = open(path, encoding="utf-8", errors="replace").read().replace("\\\n", " ")
    return [line.strip() for line in text.splitlines() if line.strip()]


def main():
    dump, target, sketch, out = sys.argv[1:5]
    extra = sys.argv[5:]
    cmds = commands(dump)
    link = [c for c in cmds if re.search(r"-o\s+" + re.escape(target) + r"(\s|$)", c) and "-nostdlib" in c]
    if len(link) != 1:
        sys.exit("expected one link command for %s, found %d" % (target, len(link)))
    words = shlex.split(link[0])
    objects = [w for w in words if w.endswith(".o")]
    old = [w for w in objects if w.rsplit("/", 1)[-1] in OLD]
    if not old:
        sys.exit("no old driver object in the link command")
    # The compile command of one of the old driver objects gives the flags.
    donor = old[0]
    comp = [c for c in cmds if re.search(r"-o\s+" + re.escape(donor) + r"(\s|$)", c) and " -c " in c]
    if len(comp) != 1:
        sys.exit("expected one compile command for %s, found %d" % (donor, len(comp)))
    cw = shlex.split(comp[0])
    skip = 0
    compile_cmd = []
    for i, w in enumerate(cw):
        if skip:
            skip -= 1
            continue
        if w in ("-MMD", "-MP"):
            continue
        if w == "-c":
            skip = 1
            continue
        if w == "-o":
            skip = 1
            continue
        if w.startswith("-fcallgraph-info") or w == "-fstack-usage":
            continue
        compile_cmd.append(w)
    obj = out + "/sci3.o"
    compile_cmd += extra + ["-c", sketch, "-o", obj]
    link_cmd = []
    skip = 0
    placed = False
    for w in words:
        if skip:
            skip -= 1
            continue
        if w in old:
            if not placed:
                link_cmd.append(obj)
                placed = True
            continue
        if w == "-o":
            link_cmd += ["-o", out + "/reader.elf"]
            skip = 1
            continue
        if w.startswith("-Wl,-Map,"):
            link_cmd.append("-Wl,-Map," + out + "/reader.map")
            continue
        if w == "-save-temps=obj":
            continue
        link_cmd.append(w)
    for cmd in (compile_cmd, link_cmd):
        print("+ " + " ".join(shlex.quote(w) for w in cmd)[:400] + " ...")
        result = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        lines = [l for l in result.stdout.splitlines()
                 if "symbol in unexpected section" not in l and "RWX permissions" not in l]
        print("\n".join(lines[:60]))
        if result.returncode:
            sys.exit("failed with exit code %d" % result.returncode)
    print("old objects replaced:", " ".join(o.rsplit("/", 1)[-1] for o in old))


if __name__ == "__main__":
    main()
