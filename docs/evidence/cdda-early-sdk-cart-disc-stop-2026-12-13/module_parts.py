#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which build outputs a delivered reader module holds, and whether a second
module holds the same parts apart from the build label.

usage: python3 -I module_parts.py <build dir> <module.kui> [<other.kui> <label> <other label>]

For each part of the build (low resident, worker, read-ahead aux, SD profile,
stage) prints its size, SHA-256 and every file offset where the module holds
it whole. With a second module, the part's label string is replaced by the
other label and the result is searched for whole in the second module: found
means the two parts differ only in the label. Prints offsets, sizes and
hashes only.
"""
import hashlib, sys

PARTS = ('resident-sci.bin', 'native-worker.bin', 'native-ra-aux.bin',
         'vmu-sd-profile.bin', 'stage.bin')


def offsets(hay, needle):
    found, at = [], hay.find(needle)
    while at >= 0:
        found.append(at)
        at = hay.find(needle, at + 1)
    return found


def main():
    build, module = sys.argv[1], open(sys.argv[2], 'rb').read()
    other = open(sys.argv[3], 'rb').read() if len(sys.argv) > 5 else None
    label = sys.argv[4].encode() if other else None
    other_label = sys.argv[5].encode() if other else None
    print('%s: %d bytes, sha256 %s' % (sys.argv[2].split('/')[-1], len(module),
                                       hashlib.sha256(module).hexdigest()))
    if other:
        print('%s: %d bytes, sha256 %s' % (sys.argv[3].split('/')[-1], len(other),
                                           hashlib.sha256(other).hexdigest()))
    for name in PARTS:
        try:
            part = open('%s/%s' % (build, name), 'rb').read()
        except OSError:
            print('%-20s not in the build' % name)
            continue
        where = offsets(module, part)
        print('%-20s %7d bytes, sha256 %s, whole at %s' % (
            name, len(part), hashlib.sha256(part).hexdigest()[:16] + '...',
            ', '.join('0x%x' % o for o in where) or 'nowhere'))
        if other:
            labels = offsets(part, label)
            swapped = part.replace(label, other_label)
            there = offsets(other, swapped)
            print('    label %s at part offsets %s; with %s in its place, whole in the other module at %s' % (
                label.decode(), ', '.join('0x%x' % o for o in labels) or 'none',
                other_label.decode(), ', '.join('0x%x' % o for o in there) or 'nowhere'))


if __name__ == '__main__':
    main()
