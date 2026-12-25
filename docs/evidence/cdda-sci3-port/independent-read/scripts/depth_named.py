#!/usr/bin/env python3
"""Deepest stack path below named functions, from a GCC -fcallgraph-info .ci file.
usage: depth_named.py LABEL CI NAME...
A count from the compiler's call graph. Nothing here runs. Indirect calls are printed, not followed."""
import re, sys
NODE = re.compile(r'node: \{ title: "([^"]+)" label: "([^"]*)"')
EDGE = re.compile(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)"')
def short(t): return t if t.startswith("__") else t.rsplit(":", 1)[-1]
def base(t): return short(t).split(".", 1)[0]
def load(path):
    text = open(path, encoding="utf-8").read()
    frames, calls = {}, {}
    for title, label in NODE.findall(text):
        m = re.search(r"\\n(\d+) bytes \((\w+)\)", label)
        if m: frames[title] = int(m.group(1))
    for s, t in EDGE.findall(text): calls.setdefault(s, []).append(t)
    return frames, calls
def main():
    label, ci = sys.argv[1:3]; names = sys.argv[3:]
    frames, calls = load(ci); memo = {}
    def depth(f, seen=()):
        if f in memo: return memo[f]
        if f in seen: return (0, ["<recursion %s>" % short(f)], False)
        best = (0, [], False); ind = False
        for t in calls.get(f, ()):
            if t == "__indirect_call": ind = True; continue
            if t not in frames: continue
            g = depth(t, seen + (f,))
            if g[0] > best[0]: best = g
            ind = ind or g[2] and False
        memo[f] = (frames[f] + best[0], ["%s(%d)%s" % (short(f), frames[f], "*" if ind else "")] + best[1], ind)
        return memo[f]
    print("== " + label)
    for n in names:
        found = [t for t in frames if base(t) == n]
        if not found: print("%-34s (not in this link: inlined or absent)" % n); continue
        for t in found:
            d = depth(t)
            print("%-34s %4d   %s" % (short(t), d[0], " -> ".join(d[1])))
if __name__ == "__main__": main()
