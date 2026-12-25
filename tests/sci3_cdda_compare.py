#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare the two transcripts of tests/test_sci3_cdda.c (docs/cdda-sci3-port-spec.md 6.3).

Usage: sci3_cdda_compare.py <old engine transcript> <SCI3 transcript>
A line marked "[by design]" is left out on both sides. The transcripts are
cut into blocks at their headers ("== " a scenario, "~~ " a seed of the
random run); both must have the same blocks in the same order. In a block
where the old engine printed "## resume" (it entered its resume, state 4),
only the lines before that mark are compared, with as many of SCI3's: the
D1-a difference ends that block's comparison. Every other line must be
identical. Exit 0 when they are; else the first differences are printed.
"""
import sys

def blocks(path):
    out, name, lines = [], None, []
    with open(path, encoding="utf-8") as f:
        for raw in f:
            line = raw.rstrip("\n")
            if line.endswith("[by design]"):
                continue
            if line.startswith("== ") or line.startswith("~~ "):
                if name is not None:
                    out.append((name, lines))
                name, lines = line, []
            elif name is not None:
                lines.append(line)
    if name is not None:
        out.append((name, lines))
    return out

def main():
    old, new = blocks(sys.argv[1]), blocks(sys.argv[2])
    if [n for n, _ in old] != [n for n, _ in new]:
        print("DIFF the two transcripts do not have the same scenarios")
        return 1
    compared = ended = lines = 0
    bad = []
    for (name, a), (_, b) in zip(old, new):
        if "## resume" in a:
            a = a[:a.index("## resume")]
            b = b[:len(a)]
            ended += 1
        lines += len(a)
        compared += 1
        if a != b:
            for i, (x, y) in enumerate(zip(a + ["<end>"] * len(b), b + ["<end>"] * len(a))):
                if x != y:
                    bad.append((name, i, x, y))
                    break
    if bad:
        for name, i, x, y in bad[:12]:
            print(f"DIFF {name}\n  line {i}\n  old:  {x[:300]}\n  SCI3: {y[:300]}")
        print(f"DIFF {len(bad)} of {compared} blocks differ: "
              + " ".join(name.split()[1].rstrip(".") + ("/" + name.split()[3] if name.startswith("~~") else "")
                         for name, _, _, _ in bad))
        return 1
    print(f"SAME {compared} blocks, {lines} lines identical; {ended} ended at the old engine's resume (D1-a)")
    return 0

if __name__ == "__main__":
    sys.exit(main())
