#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""compare_route.py MINE OTHER: for each program in MINE (real_route_prod.sh's
JSON lines), every field of its first and repeat launch against OTHER's row of
the same id. Prints one line a program: "same", or the fields that differ."""
import json
import sys


def rows(path):
    return {r['id']: r for r in (json.loads(line) for line in open(path) if line.strip())}


def main():
    mine, other = rows(sys.argv[1]), rows(sys.argv[2])
    same = 0
    for key in sorted(mine):
        a, b = mine[key], other.get(key)
        if b is None:
            print('%s\tmissing from the other run' % key)
            continue
        diffs = []
        for side in ('first', 'repeat'):
            for field in sorted(set(a[side]) | set(b[side])):
                if a[side].get(field) != b[side].get(field):
                    diffs.append('%s.%s' % (side, field))
        for field in sorted((set(a) | set(b)) - {'first', 'repeat'}):
            if a.get(field) != b.get(field):
                diffs.append(field)
        same += not diffs
        print('%s\t%s' % (key, 'same' if not diffs else 'differs: ' + ' '.join(diffs)))
    print('%d of %d programs the same in every field' % (same, len(mine)))


if __name__ == '__main__':
    main()
