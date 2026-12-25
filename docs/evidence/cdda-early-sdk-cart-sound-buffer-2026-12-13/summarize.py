# SPDX-License-Identifier: GPL-3.0-only
"""summarize.py: the short lines of each model run, for the repository.

usage: python3 -I summarize.py <out folder> <run name> [<run name> ...]

Reads <name>.json (the model's stdout) and the JSON lines of <name>.err.
Prints addresses, sizes and step counts only: never trace lines.
"""
import json, os, sys

out = sys.argv[1]
for name in sys.argv[2:]:
    with open(os.path.join(out, name + ".json")) as f:
        main = json.load(f)
    lines = []
    with open(os.path.join(out, name + ".err")) as f:
        for line in f:
            if line.startswith("{"):
                lines.append(json.loads(line))
    print(f"== {name}")
    first = main["hits"][0] if main.get("hits") else None
    if first:
        print(f"  pool initializer {first['at']}: pool {first['r4']} bytes {first['r5']}"
              f" returns to {first['pr']} (step {first['steps']})")
    for rec in lines:
        if "lease_calls" in rec:
            a, b, _ = rec["lease_calls"]  # the release returns no result
            print(f"  stage's three calls: placeholder -> {a}, lease -> {b}, then release {a}")
        elif "alloc_log" in rec:
            for e in rec["alloc_log"]:
                if e["kind"] == "allocate":
                    print(f"  allocate {e['r4']} from {e['caller']} -> {e['r0']}")
                else:  # the first release is the initializer's own
                    print(f"  release  {e['r4']} from {e['caller']}")
            print(f"  hardware answers {rec['hw_answers']}, skips {rec['skips']},"
                  f" end: {rec['end']} at step {rec['steps']}")
        elif "hit" in rec and rec["hit"] != (first or {}).get("at"):
            print(f"  break {rec['hit']} (step {rec['steps']}): r0 {rec['r0']} r6 {rec['r6']}"
                  f" r12 {rec['r12']}")
