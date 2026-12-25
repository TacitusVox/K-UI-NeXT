#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The repository's own stack walk, on a delivered reader and on the same reader with the SCI3 sketch.

CD music variant (cdda-sci3-port-spec.md): the CD music New resident's failure handler jumps into the
worker's terminal through a pointer (vmu_native_background_resident.c L234, kui_vmu_observe_low_failure),
which tools/check_retail_stack.py's table does not list. This copy counts that call as the walk
counts the menu return: a jump out that is not added to the reader's stack. The same rule applies
to both columns, so the comparison holds; the absolute figure leaves the terminal's own frames out.

Prototype evidence: a count from the compiler's call graph, nothing here runs. usage:
    stack_gate.py <repository> <delivered reader's .ci> <sketch reader's .ci>

Uses tools/check_retail_stack.py's loader and walker unchanged (roots: GD calls, the
stream interrupt after its 44-byte entry, the menu return). For the sketch its table of
indirect calls loses the old stream engine's line: SCI3 calls its own byte and select
functions directly. Prints the deepest path of each root in both readers.
"""
import sys
from pathlib import Path


def main():
    repo, old, new = sys.argv[1:4]
    sys.path.insert(0, repo + "/tools")
    import check_retail_stack as graph
    graph.REBOOT.add(("kui_vmu_observe_low_failure", "vmu_native_background_resident.c"))
    rows = {}
    for label, report in (("today", old), ("sketch", new)):
        frames, calls = graph.load([Path(report)])
        saved = dict(graph.INDIRECT)
        if label == "sketch":
            graph.INDIRECT.pop("sci_stream.c")
            if any(source.endswith("sci3.c") for edges in calls.values() for target, source in edges
                   if target == "__indirect_call" and source):
                sys.exit("the sketch makes an indirect call")
        try:
            result = graph.worst(frames, calls)
        finally:
            graph.INDIRECT.clear()
            graph.INDIRECT.update(saved)
        for root, entry in result.items():
            rows.setdefault(root, {})[label] = entry
    for root in sorted(rows):
        print("%-30s today %4d   sketch %4d" % (root, rows[root]["today"]["bytes"], rows[root]["sketch"]["bytes"]))
        for label in ("today", "sketch"):
            print("    %-6s %s" % (label, rows[root][label]["path"]))
    worst = {label: max(rows[r][label]["bytes"] for r in rows) for label in ("today", "sketch")}
    print("worst: today %d, sketch %d (the gate adds %d and compares with the stack the reader has)" %
          (worst["today"], worst["sketch"], graph.MARGIN))
    return 0 if worst["sketch"] <= worst["today"] else 1


if __name__ == "__main__":
    sys.exit(main())
