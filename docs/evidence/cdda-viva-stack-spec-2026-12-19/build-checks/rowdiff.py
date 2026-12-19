# SPDX-License-Identifier: GPL-3.0-only
"""Viva stack build: the rows of two route files that differ, and in which fields.
usage: python3 -I rowdiff.py BASE.jsonl NEW.jsonl"""
import json, sys
def rows(p): return {r["id"]: r for r in map(json.loads, open(p))}
def diff(a, b, pre=""):
    if isinstance(a, dict) and isinstance(b, dict):
        return [x for k in sorted(set(a) | set(b)) for x in diff(a.get(k), b.get(k), f"{pre}{k}.")]
    return [] if a == b else [pre.rstrip(".")]
A, B = rows(sys.argv[1]), rows(sys.argv[2])
moved = [i for i in A if A[i] != B.get(i)]
print(f"{len(A)} rows, {len(moved)} differ" + (" (row sets differ)" if set(A) != set(B) else ""))
for i in moved: print(f"  {i}: {', '.join(diff(A[i], B.get(i, {})))}")
