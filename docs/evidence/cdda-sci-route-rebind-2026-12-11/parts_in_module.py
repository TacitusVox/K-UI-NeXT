#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SCI route re-bind spec: are a build directory's linked parts the ones a
delivered reader module carries?
For each PART (a linked binary of the build), finds every place in MODULE
where the part's first 32 bytes occur, and compares the whole part there
byte for byte. Differences are listed as runs. A run is "the label" when it
lies inside an occurrence of OLD_LABEL in the part where MODULE holds
NEW_LABEL (the two labels can share characters, so one label gives one or
more runs). Other runs are printed with their offsets in the part.
Prints offsets and counts only.
usage: python3 parts_in_module.py MODULE OLD_LABEL NEW_LABEL PART..."""
import sys
module = open(sys.argv[1], 'rb').read()
old, new = sys.argv[2].encode(), sys.argv[3].encode()
for path in sys.argv[4:]:
    part = open(path, 'rb').read()
    name = path.rsplit('/', 1)[-1]
    places = []; at = module.find(part[:32])
    while at >= 0:
        places.append(at); at = module.find(part[:32], at + 1)
    if not places:
        print('%s (%d bytes): its first 32 bytes are not in the module' % (name, len(part))); continue
    for at in places:
        there = module[at:at + len(part)]
        if len(there) < len(part):
            print('%s: at 0x%x the module ends before the part does' % (name, at)); continue
        runs = []; i = 0
        while i < len(part):
            if part[i] == there[i]: i += 1; continue
            j = i
            while j < len(part) and part[j] != there[j]: j += 1
            runs.append((i, j)); i = j
        labels = 0; other = []
        for a, b in runs:
            inside = any(part[s:s + len(old)] == old and there[s:s + len(new)] == new
                         for s in range(max(0, b - len(old)), a + 1))
            if inside: labels += 1
            else: other.append((a, b))
        print('%s (%d bytes) at module offset 0x%x: %d bytes differ in %d runs; %d runs are the label; other runs: %s'
              % (name, len(part), at, sum(b - a for a, b in runs), len(runs), labels,
                 ' '.join('0x%x-0x%x' % r for r in other) if other else 'none'))
