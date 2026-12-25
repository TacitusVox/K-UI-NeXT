#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""pp.py MAKE_N_LOG OBJECT OUT [EXTRA...]: find OBJECT's compile command in a
`make -n -B` log, run it in the current directory as a preprocessor-only
command (-E -P, no dependency files) and write the text to OUT. EXTRA words
are appended to the command (for example -DKUI_SCI3=1). Prints the command.
Used to compare the text a reader's driver file compiles to, recipe against
recipe, without building anything."""
import shlex, subprocess, sys

log, obj, out, *extra = sys.argv[1:]
lines = open(log).read().replace("\\\n", " ").splitlines()
hits = [l for l in lines if " -c " in l and l.rstrip().endswith("-o " + obj)]
if len(hits) != 1:
    sys.exit("%d compile lines for %s" % (len(hits), obj))
words = shlex.split(hits[0])
cmd = []
skip = False
for i, w in enumerate(words):
    if skip:
        skip = False
        continue
    if w in ("-MMD", "-MP", "-flto", "-g") or w.startswith("-fcallgraph-info") or w == "-fstack-usage":
        continue
    if w == "-o":
        skip = True
        continue
    if w == "-c":
        cmd += ["-E", "-P"]
        continue
    cmd.append(w)
cmd += extra + ["-o", out]
print(" ".join(shlex.quote(w) for w in cmd))
subprocess.run(cmd, check=True)
