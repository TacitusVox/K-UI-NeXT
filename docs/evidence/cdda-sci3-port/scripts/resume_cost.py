#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""resume_cost.py MAKE_N_LOG OBJECT PP_TEXT OUTDIR: what the CD music low reader's verified resume
costs in today's engine. Compiles the reader's own preprocessed sci_stream.c text (pp.py's output) with
the reader's own flags (no -flto, so the object holds real code) twice: as it is, and with the resume
switched off where the text tests for it (resume_admitted() false, the overrun's resume branch never
taken, no block marked resumed). Dead code then drops out. Prints .text+.rodata of both. A count of an
object, not of the linked reader (LTO and relaxation change the linked figure)."""
import re, shlex, subprocess, sys, pathlib
log, obj, pp, out = sys.argv[1:5]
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
text = open(pp).read()
off = text
subs = [
    ("static inline _Bool resume_admitted(unsigned area) {", "static inline _Bool resume_admitted(unsigned area) { return 0;"),
    ("if((status&0x38u)==0x20u && (((*kui_retail_async_region_storage).shared.stream).toy_suite_active&8u) &&",
     "if(0 && (status&0x38u)==0x20u && (((*kui_retail_async_region_storage).shared.stream).toy_suite_active&8u) &&"),
    ("if(((*kui_retail_async_region_storage).shared.stream).wire[i]&8u) {", "if(0) {"),
    ("if(((*kui_retail_async_region_storage).shared.stream).state==RESUME) {", "if(0) {"),
]
for a, b in subs:
    if off.count(a) != 1: sys.exit("expected one of: " + a[:60])
    off = off.replace(a, b)
(out / "resume-on.i").write_text(text); (out / "resume-off.i").write_text(off)
size = lambda o: subprocess.check_output(["sh-elf-size", "-A", str(o)], text=True)
for name in ("resume-on", "resume-off"):
    o = out / (name + ".o")
    subprocess.run(cmd + ["-x", "cpp-output", "-c", str(out / (name + ".i")), "-o", str(o)], check=True)
    total = 0
    for line in size(o).splitlines():
        p = line.split()
        if len(p) >= 2 and (p[0].startswith(".text") or p[0].startswith(".rodata") or p[0].startswith(".toy_pio")):
            total += int(p[1])
    print("%-11s .text+.rodata+.toy_pio_payload %d bytes" % (name, total))
