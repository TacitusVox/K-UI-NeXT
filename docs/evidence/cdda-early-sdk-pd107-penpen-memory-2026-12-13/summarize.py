# SPDX-License-Identifier: GPL-3.0-only
"""summarize.py: the short lines of each PenPen model run, for the repository.

usage: python3 -I summarize.py <out folder> <run name> [<run name> ...]

Reads <name>.json (the model's stdout) and the JSON lines of <name>.err.
Prints, in step order: the pool initializer's call, the stage's three calls,
each allocator entry with its size, caller and result, and each file the
program opens (name and directory size). Then the jumps, the end and the
step count. Never trace lines.
"""
import json, os, sys

out = sys.argv[1]
for name in sys.argv[2:]:
    with open(os.path.join(out, name + ".json")) as f:
        main = json.load(f)
    events, tail = [], None
    with open(os.path.join(out, name + ".err")) as f:
        for line in f:
            if not line.startswith("{"):
                continue
            rec = json.loads(line)
            if "lease_calls" in rec:
                a, b, _ = rec["lease_calls"]
                events.append((rec["at_step"], f"stage's three calls: placeholder -> {a}, lease -> {b}, then release {a}"))
            elif "alloc_log" in rec:
                for e in rec["alloc_log"]:
                    if e["kind"] == "allocate":
                        events.append((e["step"], f"allocate {e['r4']} from {e['caller']} -> {e['r0']}"))
                    else:
                        events.append((e["step"], f"release  {e['r4']} from {e['caller']}"))
                tail = rec
            elif "fs_open" in rec:
                events.append((rec["step"], f"open {rec['fs_open']} ({rec['bytes']} bytes)"))
    print(f"== {name}")
    first = main["hits"][0] if main.get("hits") else None
    if first:
        print(f"  pool initializer {first['at']}: R4 {first['r4']} R5 {first['r5']}"
              f" returns to {first['pr']} (step {first['steps']})")
    else:
        print("  pool initializer not reached")
    for step, text in sorted(events, key=lambda e: e[0]):
        print(f"  {text}")
    if tail:
        n = sum(1 for e in tail["alloc_log"] if e["kind"] == "allocate")
        print(f"  allocator entries {tail['entries']} (logged {len(tail['alloc_log'])}), allocations {n},"
              f" jumps {tail['jumps'][:3]}, hardware answers {tail['hw_answers']}, skips {tail['skips'][:1]}")
    print(f"  end: {main['end']} at {main['pc']}, step {main['steps']}")
