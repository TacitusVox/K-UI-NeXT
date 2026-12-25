#!/usr/bin/env python3
"""Room round 2 (step 0): for each named symbol, the functions whose disassembly names it exactly
(objdump <_sym> comments, no +offset). usage: callers.py WORKER.dis SYMBOL..."""
import re,sys,collections
fn=None; refs=collections.defaultdict(set)
for l in open(sys.argv[1]):
    m=re.match(r"^[0-9a-f]{8} <([^>]+)>:",l)
    if m: fn=m.group(1); continue
    for s in re.findall(r"<(_[A-Za-z0-9_.]+)>",l):
        if fn and s!=fn: refs[s].add(fn)
for t in sys.argv[2:]:
    print(t, "<-", sorted(refs.get(t,())))
