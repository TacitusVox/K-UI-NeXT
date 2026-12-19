# SPDX-License-Identifier: GPL-3.0-only
"""Viva stack build: this build's trial routing against design M's (18 rows). Every row but
kit V's must be equal in every field; kit V's fields that differ are listed.
usage: python3 -I trial_compare.py BASE.jsonl NEW.jsonl"""
import json, sys
a = [json.loads(l) for l in open(sys.argv[1])]; b = [json.loads(l) for l in open(sys.argv[2])]
key = lambda r: (r["kit"], r["product"])
A = {key(r): r for r in a}; B = {key(r): r for r in b}; bad = 0
if set(A) != set(B): print("row sets differ"); bad += 1
for k in sorted(A):
    if k not in B: continue
    d = sorted(f for f in set(A[k]) | set(B[k]) if A[k].get(f) != B[k].get(f))
    if not d: print(f"same  {k[0]} {k[1]}"); continue
    print(f"moved {k[0]} {k[1]}: " + "; ".join(f"{f} {A[k].get(f)!r} -> {B[k].get(f)!r}" for f in d))
    if k[0] != "v": bad += 1
print(f"{len(B)} rows; " + ("PASS: only kit V's row moves" if not bad else f"FAIL: {bad}"))
