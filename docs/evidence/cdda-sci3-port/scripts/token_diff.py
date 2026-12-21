#!/usr/bin/env python3
"""For two make -n outputs of the same length, print each changed line's number, the target it
writes (-o) and the words removed and added, in order. usage: token_diff.py A B"""
import sys
a = open(sys.argv[1]).read().splitlines()
b = open(sys.argv[2]).read().splitlines()
if len(a) != len(b):
    print("line counts differ: %d %d" % (len(a), len(b)))
for n, (x, y) in enumerate(zip(a, b), 1):
    if x == y:
        continue
    wx, wy = x.split(), y.split()
    out = next((w for w, v in zip(wx, wx[1:] + [""]) if w == "-o"), None)
    target = wx[wx.index("-o") + 1] if "-o" in wx else "?"
    removed = [w for w in wx if w not in wy]
    added = [w for w in wy if w not in wx]
    print("line %d, -o %s" % (n, target))
    print("  removed: %s" % (" ".join(removed) or "-"))
    print("  added:   %s" % (" ".join(added) or "-"))
    # words present in both but in another order or count
    if sorted(w for w in wx if w in wy) != sorted(w for w in wy if w in wx):
        print("  (shared words differ in count)")
