#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Stack figures for the two Standard readers, delivered and with the SCI3 sketch.

Prototype evidence: counts from the compiler's reports, nothing here runs. usage:
    stack_standard.py <repository> <label> <delivered .su> <sketch .su> [<delivered .ci> <sketch .ci>]

One figure for each reader, the measure the repository's own gate uses for it:

  frame sum   tools/check_retail_loader_layout.py's check_stack_usage: every frame the
              linked reader emitted, added up, plus its 256-byte assembly allowance. This
              is the gate of the Standard reader without the virtual VMU.
  worst path  the deepest call path from the GD entry and from the menu return, plus the
              same allowance: the measure tools/check_native_vmu_only.py uses for the
              Standard reader with the virtual VMU, printed when both call graphs are
              given (the frame sum is not that reader's gate). Indirect calls are
              resolved by the calling function and its source file, with that gate's own
              table for the low reader, and a card callback only to the driver's own file
              (sci_sd_bus.c today, sci3.c in the sketch); a site outside the table stops
              the script.

Both are compared with the 1,232 bytes those gates allow (1,280 less 16 and 32).
"""
import sys
from pathlib import Path

AVAILABLE = 0x500 - 16 - 32
ALLOWANCE = 256
# (calling function, source file) -> the callbacks it can reach (check_native_vmu_only.py,
# the low reader's part of indirect()).
BUS = "the driver's file"
SITES = {
    ("guest", "retail_gd.c"): (("observe_map", "vmu_maple_observe_resident.c"),),
    ("kui_retail_gd_dispatch", "retail_gd.c"): (("check_sectors", "retail_resident.c"),
                                                ("read_sectors", "retail_resident.c")),
    ("file_read", "retail_image.c"): (("read_block", "retail_resident.c"), ("read_run", "retail_resident.c")),
    ("kui_loader_sd_stream_next", "sd_reader.c"): (("transfer_block", BUS),),
    ("kui_retail_sd_read_run", "sd_reader.c"): (("select_card", BUS),),
    ("read_run", "sd_reader.c"): (("select_card", BUS),),
    ("release", "sd_reader.c"): (("select_card", BUS),),
    ("transfer", "sd_reader.c"): (("transfer", BUS),),
    ("ticks", "sd_reader.c"): (("ticks", BUS),),
    ("kui_vmu_observe_low_failure", "vmu_maple_observe_resident.c"): (),  # leaves this stack
    ("kui_retail_menu_return", "retail_resident.c"): (),                  # the boot ROM, no return
    ("kui_vmu_observe_sd_lease", "vmu_sd_lease.inc"): (),                 # runs on the worker's stack
}
ROOTS = ("kui_retail_resident_dispatch", "kui_retail_menu_return")


def frame_sum(report):
    total = count = 0
    for line in Path(report).read_text().splitlines():
        fields = line.split("\t")
        if len(fields) != 3 or fields[2] != "static":
            sys.exit("unexpected stack report line: " + line)
        total += int(fields[1])
        count += 1
    return count, total


def base(function):
    return function.rsplit(":", 1)[-1].split(".", 1)[0]


def worst(graph, report, provider):
    frames, calls = graph.load([Path(report)])
    origins = {}
    for title, label in graph.NODE.findall(Path(report).read_text()):
        pieces = label.split(r"\n")
        if len(pieces) >= 2:
            origins[graph.name(title)] = Path(pieces[1].rsplit(":", 2)[0]).name
    memo = {}

    def named(target, owner):
        owner = provider if owner == BUS else owner
        found = [f for f in frames if base(f) == target and origins.get(f) == owner]
        if not found:
            sys.exit("no frame for the callback %s of %s" % (target, owner))
        return found

    def depth(function, path):
        if function in path:
            sys.exit("recursion at " + function)
        if function in memo:
            return memo[function]
        if function not in frames:
            if base(function) in graph.LIBRARY:
                return 0, [function]
            twins = [f for f in frames if base(f) == base(function)]
            if not twins:
                sys.exit("call to a function without a frame: " + function)
            return max(depth(twin, path) for twin in twins)
        best = (0, [])
        for target, label in calls.get(function, []):
            if target == "__indirect_call":
                site = (base(function), Path(label.split(":", 1)[0]).name)
                if site not in SITES:
                    sys.exit("indirect call outside the table: %s at %s" % (function, label))
                targets = [f for callback, owner in SITES[site] for f in named(callback, owner)]
            else:
                targets = [target]
            for callee in targets:
                found = depth(callee, path + (function,))
                if found[0] > best[0]:
                    best = found
        memo[function] = (frames[function] + best[0], ["%s(%d)" % (function, frames[function])] + best[1])
        return memo[function]

    result = {}
    for root in ROOTS:
        found = [f for f in frames if base(f) == root]
        if len(found) != 1:
            sys.exit("missing or duplicated root " + root)
        result[root] = depth(found[0], ())
    return result


def main():
    repo, label, old_su, new_su = sys.argv[1:5]
    graphs = sys.argv[5:7]
    print("== " + label)
    if len(graphs) != 2:
        sums = {}
        for tag, report in (("today", old_su), ("sketch", new_su)):
            count, total = frame_sum(report)
            sums[tag] = total + ALLOWANCE
            print("frame sum   %-6s %2d frames, %4d bytes, with the allowance %4d of %d" %
                  (tag, count, total, sums[tag], AVAILABLE))
        ok = sums["sketch"] <= sums["today"]
    else:
        sys.path.insert(0, repo + "/tools")
        import check_retail_stack as graph
        paths = {tag: worst(graph, report, provider) for tag, report, provider in
                 (("today", graphs[0], "sci_sd_bus.c"), ("sketch", graphs[1], "sci3.c"))}
        for root in ROOTS:
            print("%-30s today %4d   sketch %4d" % (root, paths["today"][root][0], paths["sketch"][root][0]))
            for tag in ("today", "sketch"):
                print("    %-6s %s" % (tag, " -> ".join(paths[tag][root][1])))
        deepest = {tag: max(paths[tag][root][0] for root in ROOTS) + ALLOWANCE for tag in paths}
        print("worst path  today %d, sketch %d, each with the allowance, of %d" %
              (deepest["today"], deepest["sketch"], AVAILABLE))
        ok = deepest["sketch"] <= deepest["today"]
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
