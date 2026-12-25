#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""same_object.py MAKE_N_LOG OBJECT OUTDIR NAME=SOURCE [NAME=SOURCE...] -- EXTRA...: compile each SOURCE with
OBJECT's own compile command from a `make -n -B` log (no -flto, -g or dependency files, so the object
holds machine code) plus EXTRA, and print a SHA-256 of each object's disassembly and data dump (.text*, .rodata*, .data*, relocations included) and their size."""
import hashlib, shlex, subprocess, sys, pathlib
args = sys.argv[1:]; sep = args.index("--") if "--" in args else len(args)
log, obj, out = args[:3]; pairs = args[3:sep]; extra = args[sep + 1:]
out = pathlib.Path(out); out.mkdir(parents=True, exist_ok=True)
lines = open(log).read().replace("\\\n", " ").splitlines()
hits = [l for l in lines if " -c " in l and l.rstrip().endswith("-o " + obj)]
if len(hits) != 1: sys.exit("%d compile lines" % len(hits))
words = shlex.split(hits[0]); cmd = []; skip = False
for w in words:
    if skip: skip = False; continue
    if w in ("-MMD", "-MP", "-flto", "-g") or w.startswith("-fcallgraph-info") or w == "-fstack-usage": continue
    if w == "-o": skip = True; continue
    if w == "-c" or w.endswith(".c"): continue
    cmd.append(w)
for pair in pairs:
    name, src = pair.split("=", 1)
    o = out / (name + ".o")
    subprocess.run(cmd + extra + ["-c", src, "-o", str(o)], check=True)
    dis = subprocess.check_output(["sh-elf-objdump", "-d", "-r", "-s", str(o)], text=True)
    body = "\n".join(dis.splitlines()[2:])  # drop the line that names the object file
    total = 0
    for line in subprocess.check_output(["sh-elf-size", "-A", str(o)], text=True).splitlines():
        q = line.split()
        if len(q) >= 2 and q[0].startswith((".text", ".rodata", ".data")): total += int(q[1])
    print("%-24s %s %d bytes" % (name, hashlib.sha256(body.encode()).hexdigest()[:16], total))
