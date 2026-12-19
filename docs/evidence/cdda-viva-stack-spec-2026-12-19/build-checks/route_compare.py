# SPDX-License-Identifier: GPL-3.0-only
"""Viva stack build: the V and V′ runs over the 426, row by row, with no limit and at both limits.
1. V′ with the base K-UI against V′ with the new K-UI (one reader; only K-UI moves): every
   program but Viva (457) equal in every field; Viva's moved fields listed, its route lines unchanged.
2. V with the base K-UI (the installed pair) against V′ with the new K-UI: every program's results
   and records equal; the fields that move are counted. A new reader file moves every repeat key
   (it binds the reader's build, size and CRC), so key-derived fields may move.
usage: python3 -I route_compare.py OUTDIR"""
import collections, json, sys
from pathlib import Path
O = Path(sys.argv[1]); bad = 0
KEYED = {"first.asked_digest", "repeat.asked_digest", "first.stored_key", "repeat.stored_key", "file_1"}
def rows(p): return {r["id"]: r for r in map(json.loads, p.read_text().splitlines())}
def diff(a, b, pre=""):
    if isinstance(a, dict) and isinstance(b, dict):
        return [x for k in sorted(set(a) | set(b)) for x in diff(a.get(k), b.get(k), f"{pre}{k}.")]
    return [] if a == b else [pre.rstrip(".")]
for tag in ("426", "7704576", "4730880"):
    a, b, v = rows(O / f"vprime-{tag}-base.jsonl"), rows(O / f"vprime-{tag}-new.jsonl"), rows(O / f"v-{tag}-base.jsonl")
    if not set(a) == set(b) == set(v): print(f"{tag}: row sets differ"); bad += 1; continue
    other = [i for i in a if not i.startswith("457-") and a[i] != b[i]]
    print(f"{tag}, 1. V′ base vs new K-UI: {len(a)} rows; other programs differing: {len(other)} {' '.join(other[:5])}")
    bad += len(other)
    for i in (i for i in a if i.startswith("457-")):
        print(f"  {i}: first {a[i]['first']['result']} -> {b[i]['first']['result']}, "
              f"repeat {a[i]['repeat']['result']} -> {b[i]['repeat']['result']}; moved: {', '.join(diff(a[i], b[i])) or 'none'}")
        for side in ("first", "repeat"):
            if a[i][side].get("lines") != b[i][side].get("lines"): print(f"    {side} lines differ"); bad += 1
    moved = collections.Counter(); unkeyed = []
    for i in v:
        d = diff(v[i], b[i])
        if i.startswith("457-"):
            print(f"  2. {i}, V base vs V′ new: moved: {', '.join(d)}"); continue
        moved[tuple(d)] += 1
        if set(d) - KEYED: unkeyed.append(i)
    print(f"{tag}, 2. V base vs V′ new, other programs: " +
          "; ".join(f"{n} move {', '.join(d) or 'nothing'}" for d, n in moved.most_common()) +
          f"; beyond key-derived fields: {len(unkeyed)} {' '.join(unkeyed[:5])}")
    bad += len(unkeyed)
print("PASS: with one reader only Viva's row moves, its route lines unchanged; V to V′ moves no result or record "
      "but Viva's" if not bad else f"FAIL: {bad}")
