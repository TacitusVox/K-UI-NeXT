#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Where a track's pieces sit in the reader's map (KUIRTI03 slots).

Usage: python3 -I slots.py <disc.gdi> <extents> [--files <startup-info.json>] [track ...]

<extents> is the EXTENTS count of the launch record in STREAM.TXT. Track i
is in slot i-1 and the pieces follow from slot <tracks>, in track order,
at least one a track (src/core/native_readahead_cache.c: the first piece of
each track must be the next slot). How the extra pieces are spread is not
in the record, so each track's first piece is given as a range.

With --files, the disc's listed files are counted by track (counts and
byte totals only; no names or contents).
"""
import collections
import json
import sys


def main():
    args = sys.argv[1:]
    listing = None
    if '--files' in args:
        i = args.index('--files')
        listing = args[i + 1]
        del args[i:i + 2]
    rows = [line.split() for line in open(args[0]) if line.strip()]
    count = int(rows[0][0])
    kinds = {int(r[0]): int(r[2]) for r in rows[1:1 + count]}
    starts = sorted((int(r[1]), int(r[0])) for r in rows[1:1 + count])
    extents = int(args[1])
    extra = extents - count
    print('tracks %d, pieces %d, slots used %d; pieces beyond one a track %d' %
          (count, extents, count + extents, extra))
    asked = [int(x) for x in args[2:]] or [n for n, k in sorted(kinds.items()) if k == 4]
    for n in asked:
        lo = count + n - 1
        hi = lo + (extra if n > 1 else 0)
        print('track %d (%s): first piece in slots %d..%d' % (n, 'data' if kinds[n] == 4 else 'audio', lo, hi))
    print('the last track\'s pieces end at slot %d' % (count + extents - 1))
    if listing:
        files = collections.Counter()
        total = collections.Counter()
        for e in json.load(open(listing)).get('inventory', []):
            if 'lba' in e and e.get('bytes'):
                track = [t for s, t in starts if s <= e['lba']][-1]
                files[track] += 1
                total[track] += e['bytes']
        for track in sorted(files):
            print('listed files on track %d: %d, %d bytes' % (track, files[track], total[track]))


if __name__ == '__main__':
    main()
