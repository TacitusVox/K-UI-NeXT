# SPDX-License-Identifier: GPL-3.0-only
"""Star Gladiator 2 round 1 (docs/cdda-sg2-plasma-study.md 7.5): the production route's answers compared.
usage: route_compare.py A.jsonl B.jsonl [--show ID...]
Prints the rows whose fields differ (first and repeat launch), the result counts of each file, and
for each --show program its two launches in B (result, source proof, Native lines)."""
import json, sys
from collections import Counter
args = sys.argv[1:]; show = []
if "--show" in args: i = args.index("--show"); show = args[i + 1:]; args = args[:i]
a = {json.loads(l)["id"]: json.loads(l) for l in open(args[0])}
b = {json.loads(l)["id"]: json.loads(l) for l in open(args[1])}
assert set(a) == set(b), "different programs"
diff = sorted(i for i in a if a[i] != b[i])
for name, d in (("A", a), ("B", b)):
    print("%s %s: %d programs, first launch %s" % (name, args[0 if name == "A" else 1].split("/")[-1], len(d),
          dict(sorted(Counter(r["first"]["result"] for r in d.values()).items()))))
print("rows differing in any field: %d" % len(diff))
for i in diff:
    fields = sorted({k for k in set(a[i]) | set(b[i]) if a[i].get(k) != b[i].get(k)} |
                    {"%s.%s" % (t, k) for t in ("first", "repeat") for k in set(a[i][t]) | set(b[i][t])
                     if a[i][t].get(k) != b[i][t].get(k)} - {"first", "repeat"})
    print("  %s: first %s -> %s, repeat %s -> %s; fields %s" % (i, a[i]["first"]["result"], b[i]["first"]["result"],
          a[i]["repeat"]["result"], b[i]["repeat"]["result"], ", ".join(fields)))
for s in show:
    for i in sorted(b):
        if i.split("-")[0] == s:
            for t in ("first", "repeat"):
                r = b[i][t]
                print("  %s %s: %s; proof %s; record %s; lines %s" % (i, t, r["result"], r.get("proof"), r.get("record"),
                      r.get("native", r.get("lines"))))
