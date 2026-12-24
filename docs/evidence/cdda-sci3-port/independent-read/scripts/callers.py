#!/usr/bin/env python3
"""Callers of named functions in a GCC .ci call graph. usage: callers.py CI NAME..."""
import re, sys
EDGE = re.compile(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)"')
def short(t): return t if t.startswith("__") else t.rsplit(":", 1)[-1]
text = open(sys.argv[1], encoding="utf-8").read()
want = set(sys.argv[2:])
out = {}
for s, t in EDGE.findall(text):
    b = short(t).split(".", 1)[0]
    if b in want: out.setdefault(b, set()).add(short(s))
for n in sys.argv[2:]:
    print("%-28s <- %s" % (n, ", ".join(sorted(out.get(n, []))) or "(no caller in this graph)"))
