#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter fix A spec: which of the 426 corpus programs name their
function 2 routine (the SDK disc check) in their code, so that the new
answer can run in them at all. Runs the F-1 round 3 diagnosis's static
scan (fn2_reach.py's scan(), taken from that file unchanged by its syntax
tree) over every corpus program instead of the CD music route's READY rows.

A routine is "named" when a PC-relative load of a pool word holds its entry,
a bsr/bra reaches it, or another aligned word holds it (a table). Limits as
fn2_reach.py's: a computed call is not seen; a word that only equals the
address is counted. Reads the programs in place (python3 -I), checks size
and SHA-256 against the corpus record, prints ids, addresses and counts.

usage: python3 -I corpus_fn2_named.py <games folder> <games.json> <fn2_reach.py> <out.txt>
"""
import ast
import hashlib
import json
import os
import struct
import sys

B1 = ('1147', '1322', '1324', '239', '226', '228', '230', '232', '1358', '1359', '1314', '1393', '449')


def load_scan(path):
    tree = ast.parse(open(path).read())
    keep = [n for n in tree.body if (isinstance(n, ast.FunctionDef) and n.name in ('s12', 'scan')) or
            (isinstance(n, ast.Assign) and any(getattr(t, 'id', '') in ('LOAD', 'VEC') for t in n.targets))]
    ns = {'struct': struct}
    exec(compile(ast.Module(body=keep, type_ignores=[]), path, 'exec'), ns)
    return ns['scan']


def main():
    games, record, reach, out_path = sys.argv[1:5]
    scan = load_scan(reach)
    rows = json.load(open(record))
    out, named, routines, bad = [], [], 0, []
    for g in rows:
        path = os.path.join(games, g['id'], g['boot'])
        b = open(path, 'rb').read()
        if len(b) != g['program_bytes'] or hashlib.sha256(b).hexdigest() != g['program_sha256']:
            bad.append(g['id'])
            continue
        fn2 = scan(b)
        routines += 1 if fn2 else 0
        names = [f for f in fn2 if f['loads'] or f['branches'] or f['words']]
        route = g.get('route_gui_4d4dcff77494', {}).get('new_vmu_off', '?')
        if names:
            named.append((g['id'], route))
        if names or g['id'].split('-')[0] in B1:
            out.append('%s  route(new,vmu off,4d4dcff77494)=%s  %s' % (g['id'], route, json.dumps(fn2)))
    out += ['', 'programs checked: %d of %d; differing: %s' % (len(rows) - len(bad), len(rows), bad),
            'programs with a function 2 routine (an R4=2 load after 8C0000E0): %d' % routines,
            'programs that name it (loads, branches or words): %d: %s' % (
                len(named), ' '.join(i.split('-')[0] for i, _ in named)),
            '  of them on route new/VMU off = standalone* under 4d4dcff77494 [record]: %d: %s' % (
                sum(1 for _, r in named if r.startswith('standalone')),
                ' '.join(i.split('-')[0] for i, r in named if r.startswith('standalone')))]
    open(out_path, 'w').write('\n'.join(out) + '\n')


if __name__ == '__main__':
    main()
