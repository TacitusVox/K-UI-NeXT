#!/usr/bin/env python3
"""C/D study tool. usage: python3 -I tally.py GATES_JSON  -- today's group of each disc from the per-gate run."""
import sys, json, collections
def today(g):
    if g['record'] and not (g['overlap'] or g['small'] or g['meets_stage']):
        return 'A'
    if g['sci'] != 1:
        return 'F'
    if g['heap'] != 1 or not g['call'] or not g['release']:
        return 'E'
    if g['driver'] != 1 or not g['layout']:
        return 'D'
    if g['record']:
        return 'C'
    return 'B'
def why(g):
    t = today(g)
    if t == 'C':
        return '+'.join(k for k in ('overlap', 'small', 'meets_stage') if g[k])
    if t == 'E':
        return 'heap %d' % g['heap'] if g['heap'] != 1 else ('call' if not g['call'] else 'release')
    if t == 'D':
        return 'driver %d' % g['driver'] if g['driver'] != 1 else 'layout'
    return ''
if __name__ == '__main__':
    rows = json.load(open(sys.argv[1]))
    move = collections.Counter((r['plan'], today(r['gates'])) for r in rows.values())
    print('plan group -> today (counts)')
    for (a, b), n in sorted(move.items()): print(' ', a, '->', b, n)
    print('today:', dict(sorted(collections.Counter(today(r['gates']) for r in rows.values()).items())))
    for grp in 'CD':
        print('\n== today', grp)
        print(collections.Counter(why(r['gates']) for r in rows.values() if today(r['gates']) == grp))
