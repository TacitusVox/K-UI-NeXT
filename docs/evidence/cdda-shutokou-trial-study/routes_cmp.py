# SPDX-License-Identifier: GPL-3.0-only
"""Compares sets of answers from ../cdda-b1-build/routes.sh, program by program.
usage: routes_cmp.py [--show] [--answer] BEFORE.jsonl AFTER.jsonl [BEFORE.jsonl AFTER.jsonl ...]
  --show    prints every program's answer, not only those that differ
  --answer  compares the result, the record and the log lines only. For two different reader files: the key that a
            record is stored under names the reader file, so with every field compared all programs differ."""
import collections
import json
import sys


def load(path):
    return {json.loads(x)["id"]: json.loads(x) for x in open(path) if x.strip()}


def answer(v):
    if "--answer" not in sys.argv:
        return v
    return [[v[k].get(f) for f in ("result", "record", "lines", "log")] for k in ("first", "repeat")]


args = [a for a in sys.argv[1:] if not a.startswith("--")]
show = "--show" in sys.argv
for p, q in zip(args[::2], args[1::2]):
    before, after = load(p), load(q)
    for name, d in ((p, before), (q, after)):
        c = collections.Counter(v["first"]["result"] for v in d.values())
        print("%s: %d programs, %s" % (name, len(d), ", ".join("%s %d" % k for k in sorted(c.items(), key=lambda k: -k[1]))))
    assert list(before) == list(after)
    moved = [i for i in before if answer(before[i]) != answer(after[i])]
    print("programs whose %s: %d" % ("answer (result, record, log lines) differs" if "--answer" in sys.argv else
                                     "answer differs in any field", len(moved)))
    for i in list(before) if show else moved:
        for name, d in (("before", before), ("after", after)):
            f, r = d[i]["first"], d[i]["repeat"]
            print("  %s %s: %s, record %s, the next launch %s (stored record used: %s)" % (
                i, name, f["result"], (f.get("record") or "none")[:16], r["result"], r.get("hit")))
            for x in f.get("lines") or f.get("log") or []:
                print("      ", x)
    print()
