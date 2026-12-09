#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E1 check 1 (docs/cdda-e1-allocator-spec.md section 5): K-UI's records over the 426 in three states, against
round D-1's corpus-on.json. e1_gates.c is D-1's d1_gates.c with the builder's heap_v201 argument (E1_HEAP_V201: 0
switch off, 1 switch on with a reader without bit 31, 2 with it) and the record's kind, tail and layout columns.
usage: check1.py D1_CORPUS_ON.json OFF.json NOBIT.json BIT.json E1_DISCS.json"""
import json, sys
d1, off, nobit, bit = (json.load(open(p)) for p in sys.argv[1:5])
e1 = {r['id'] for r in json.load(open(sys.argv[5]))}
def rec(row): return row['gates']
def has_record(row): return bool(rec(row).get('record'))
assert set(d1) == set(off) == set(nobit) == set(bit) and len(d1) == 426, len(d1)
def same(a, b): return all(rec(a).get(k) == v for k, v in rec(b).items())   # every column b has
print("rows: %d" % len(d1))
for name, state in (("switch off", off), ("switch on, reader without bit 31", nobit)):
    print("%s: %d of 426 rows equal round D-1's corpus-on.json (its %d columns); records %d"
          % (name, sum(1 for k in d1 if same(state[k], d1[k])), len(rec(d1[next(iter(d1))])), sum(1 for k in d1 if has_record(state[k]))))
new = sorted(k for k in d1 if has_record(bit[k]) and not has_record(nobit[k]))
other = [k for k in d1 if k not in new and not same(bit[k], nobit[k])]
print("switch on, with bit 31: records %d -> %d; new %d, all among the 59: %s; other rows changed: %d"
      % (sum(1 for k in d1 if has_record(nobit[k])), sum(1 for k in d1 if has_record(bit[k])), len(new),
         set(new) <= e1, len(other)))
for k in new:
    g = rec(bit[k])
    print("  %-62s record family %s kind %s layout %s tail %s layout rule %s proof %s replay %s meets stage %s small %s"
          % (k, g.get('record_heap'), g.get('kind'), g.get('layout_id'), g.get('tail'), g.get('layout_rule'),
             g.get('proof'), g.get('replay'), g.get('meets_stage'), g.get('small')))
