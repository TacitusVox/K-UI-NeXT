#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Whose music is on the browser disc? Its track lengths against every disc.

usage: B2_CORPUS=<unpacked bundle> python3 -I track_lengths.py [ID [ID ...]]

The audio itself is not in the bundle, only each track's place on the disc.
The same music has the same length on two discs, or differs by one or two
whole seconds (75 or 150 sectors) of added silence. The script lists the
high-density audio tracks of the other discs that differ from those of disc
ID (1440) by exactly 0, 75 or 150 sectors. Then it shows what such a match
is worth: over all pairs of tracks from discs of different titles, how many
pairs are equal, one second apart and two seconds apart, against the mean
of every other difference up to 310 sectors, which is chance. A match is a
hint, not proof.

With more IDs, it also gives the nearest track on each of those discs, and
the chance that a disc with that many tracks has one so near, or one that is
exactly 0, 75 or 150 sectors away. The chance comes from how many tracks of
all other titles lie within 300 sectors of that length.
"""
import collections
import json
import os
import re
import sys

OFFSETS = (-150, -75, 0, 75, 150)


def tracks(games, name):
    with open(os.path.join(games, name, 'startup-info.json')) as f:
        info = json.load(f)
    rows = [t for t in info['tracks'] if t['start_lba'] >= 45000]
    out = []
    for i, t in enumerate(rows):
        if t['control'] & 4:
            continue
        last = i + 1 == len(rows) or bool(rows[i + 1]['control'] & 4)
        out.append((t['number'], t['end_lba'] - t['start_lba'], last))
    return out, info


def pairs(discs):
    """difference -> pairs of tracks (2,000 sectors or longer) whose discs
    have different titles; one entry for each title and length."""
    titles = collections.defaultdict(set)
    for rows, info in discs.values():
        for number, length, last in rows:
            if length >= 2000:
                titles[length].add(
                    re.sub('[^A-Z0-9]', '', info['title'].upper())[:8])
    out = {}
    for d in range(311):
        n = sum(a != b for x in titles if x + d in titles
                for a in titles[x] for b in titles[x + d])
        out[d] = n if d else n // 2
    return out


def named(discs, mine, ids):
    pool = {(re.sub('[^A-Z0-9]', '', info['title'].upper())[:8], length)
            for n, (rows, info) in discs.items() if n != mine
            for _, length, _ in rows if length >= 2000}
    for want in ids:
        name = [n for n in discs if n.split('-')[0] == want][0]
        rows, info = discs[name]
        rows = [t for t in rows if t[1] >= 2000]
        print('nearest tracks of %s (%s, %s), %d CD tracks' % (
            info['title'], info['region'], want, len(rows)))
        for number, length, _ in discs[mine][0]:
            if length < 2000:
                continue
            k, x = min(((t[0], t[1]) for t in rows),
                       key=lambda t: abs(t[1] - length))
            one = sum(abs(n - length) <= 300 for _, n in pool) / 601
            one *= len(rows) / len(pool)
            print('    track %d: track %d is %+d sectors away; chance of one '
                  'so near %.1f%%, of one at exactly 0, 75 or 150 %.1f%%' % (
                      number, k, x - length,
                      min(100, 100 * one * (2 * abs(x - length) + 1)),
                      100 * one * len(OFFSETS)))


def main():
    want = sys.argv[1] if len(sys.argv) > 1 else '1440'
    games = os.path.join(os.environ['B2_CORPUS'], 'games')
    discs = {n: tracks(games, n) for n in sorted(os.listdir(games))}
    mine = [n for n in discs if n.split('-')[0] == want][0]
    others = [(n, *t) for n in discs if n != mine for t in discs[n][0]]
    print('disc %s against %d other discs with %d high-density audio tracks'
          % (want, len(discs) - 1, len(others)))
    for number, length, last in discs[mine][0]:
        print('track %d: %d sectors, %.2f s%s' % (
            number, length, length / 75,
            ', the last audio track' if last else ''))
        found = [(n, k, x, z) for n, k, x, z in others
                 if x - length in OFFSETS]
        for n, k, x, z in found:
            i = discs[n][1]
            print('    %s (%s, %s) track %d: %d sectors (%+d)%s' % (
                i['title'], i['region'], n.split('-')[0], k, x, x - length,
                ', the last audio track' if z else ''))
        if not found:
            print('    no match')
    p = pairs(discs)
    rest = [p[d] for d in p if d not in (0, 75, 150, 225, 300)]
    print('pairs of tracks from different titles: equal %d, one second apart '
          '%d, two seconds apart %d; any other difference: mean %.0f, most %d'
          % (p[0], p[75], p[150], sum(rest) / len(rest), max(rest)))
    named(discs, mine, sys.argv[2:])


if __name__ == '__main__':
    main()
