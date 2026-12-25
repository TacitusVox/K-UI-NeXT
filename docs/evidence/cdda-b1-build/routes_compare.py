#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 8's answer per program with K-UI's selector, before and after round B1.
usage: B2_CORPUS=... routes_compare.py BEFORE_TREE AFTER_TREE STD_BEFORE.jsonl STD_AFTER.jsonl [B1_AFTER.jsonl
                                       KITS_BEFORE.jsonl KITS_AFTER.jsonl]"""
import collections
import json
import os
import re
import sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus  # noqa: E402
games = {g['id']: g for g in json.load(open(os.path.join(HERE, '..', 'cd-audio-corpus-2026-11-20', 'games.json')))}
programs = corpus.load()


def trials(tree):
    text = open(os.path.join(tree, 'src/apps/games_cdda_trials.inc')).read()
    return {(m[1], m[2], m[3]): m[4] for m in re.finditer(
        r'\{"([^"]+)","([^"]+)","([^"]+)",\d+u,0x[0-9a-f]+u,\s*\{[^}]*\},&trial_(\w+)\}', text)}


def rows(path):
    return {r['id']: r for r in map(json.loads, open(path))}


before, after = trials(sys.argv[1]), trials(sys.argv[2])
std0, std1, b1, kit0, kit1 = (rows(p) for p in sys.argv[3:8])


def answers(table, std, kits):
    out = {}
    for i in std:
        g = games[i]
        reader = table.get((g['product'], g['version'], g['region']), 'standard')
        r = std[i] if reader == 'standard' else b1[i] if reader == 'b1' else kits.get(i)
        out[i] = (reader, {k: v for k, v in r.items()} if r else None)
    return out


old, new = answers(before, std0, kit0), answers(after, std1, kit1)
print(f'{len(old)} programs before, {len(new)} after; the standard reader\'s own answers identical: '
      f'{json.dumps(std0, sort_keys=True) == json.dumps(std1, sort_keys=True)}')
print('readers before', dict(sorted(collections.Counter(r for r, _ in old.values()).items())))
print('readers after ', dict(sorted(collections.Counter(r for r, _ in new.values()).items())))
print('not run on its own reader here:', sorted(i for i, (r, a) in new.items() if a is None) or 'none')
moved = [i for i in old if old[i] != new[i]]
print(f'{len(moved)} moved:')
for i in moved:
    a, b = old[i], new[i]
    print(f'  {i}: {a[0]} {a[1]["first"]["result"]} -> {b[0]} {b[1]["first"]["result"]}, next launch '
          f'{"reuses the record" if b[1]["repeat"]["hit"] else "builds again"}')
print('results before', dict(collections.Counter(a['first']['result'] for _, a in old.values() if a)))
print('results after ', dict(collections.Counter(a['first']['result'] for _, a in new.values() if a)))
