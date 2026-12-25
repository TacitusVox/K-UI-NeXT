#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Depth of the functions a lending reader lends: what a borrower's stack must hold below its call.

Prototype evidence: a count from the compiler's call graph, nothing here runs. usage:
    lent_depth.py <label> <delivered reader's .ci> <sketch reader's .ci> <function>...

The save worker calls these functions on its own stack: the claim and the release, and the
three or four functions of the lent table. Each is looked up in the driver's own file
(sci_sd_bus.c today, sci3.c in the sketch) and walked to its deepest path. A function
that is deeper with the sketch is marked; the script reports and does not judge, because
the limit that matters is the worker's own stack gate, which this evidence did not run.
"""
import re
import sys

NODE = re.compile(r'node: \{ title: "([^"]+)" label: "([^"]*)"')
EDGE = re.compile(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)"')


def short(title):
    return title if title.startswith("__") else title.rsplit(":", 1)[-1]


def base(title):
    return short(title).split(".", 1)[0]


def load(path):
    text = open(path, encoding="utf-8").read()
    frames, files, calls = {}, {}, {}
    for title, label in NODE.findall(text):
        found = re.search(r"\\n(\d+) bytes \((\w+)\)", label)
        if not found:
            continue
        if found.group(2) != "static":
            sys.exit("dynamic stack frame: " + title)
        frames[title] = int(found.group(1))
        where = re.search(r"\\n([^\\]+?):\d+:\d+", label)
        files[title] = where.group(1).rsplit("/", 1)[-1] if where else "?"
    for source, target in EDGE.findall(text):
        calls.setdefault(source, []).append(target)
    return frames, files, calls


def main():
    label, old, new = sys.argv[1:4]
    names = sys.argv[4:]
    rows = []
    for which, path, driver in (("today", old, "sci_sd_bus.c"), ("sketch", new, __import__("os").environ.get("SKETCH_SOURCE", "sci3.c"))):
        frames, files, calls = load(path)
        memo = {}

        def depth(function, seen=()):
            if function in memo:
                return memo[function]
            if function in seen:
                sys.exit("recursion at " + function)
            best = (0, [])
            for target in calls.get(function, ()):
                if target == "__indirect_call":
                    sys.exit("%s: indirect call in %s" % (which, function))
                if target not in frames:
                    continue  # a library helper: the gates cover those with a margin
                got = depth(target, seen + (function,))
                if got[0] > best[0]:
                    best = got
            memo[function] = (frames[function] + best[0],
                              ["%s(%d)" % (short(function), frames[function])] + best[1])
            return memo[function]

        row = {}
        for name in names:
            found = [t for t in frames if base(t) == name and files[t] == driver]
            if not found:
                sys.exit("%s: no %s in %s" % (which, name, driver))
            row[name] = max((depth(t) for t in found), key=lambda item: item[0])
        rows.append(row)
    print("== " + label)
    for name in names:
        today, sketch = rows[0][name], rows[1][name]
        note = "   deeper by %d" % (sketch[0] - today[0]) if sketch[0] > today[0] else ""
        print("%-22s today %4d   sketch %4d%s" % (name, today[0], sketch[0], note))
        print("    today  " + " -> ".join(today[1]))
        print("    sketch " + " -> ".join(sketch[1]))
    print("deepest of them: today %d, sketch %d" % (max(rows[0][n][0] for n in names),
                                                   max(rows[1][n][0] for n in names)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
