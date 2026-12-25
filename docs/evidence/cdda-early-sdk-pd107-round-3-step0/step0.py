# SPDX-License-Identifier: GPL-3.0-only
"""step0.py: the short lines of step 0's runs (pd 1.07 round 3 build), for the repository.

usage: python3 -I step0.py <out folder> ID:R5 [ID:R5 ...]

For each program, reads <ID>-nl and <ID>-l (.json: the model's stdout; .err: its JSON lines) and prints:
the heap call; the stage's three calls; every distinct allocator request in step order (size, caller,
result, how many times); the files opened (count); whether each request the game makes returns the same
address with the lease as without it, entry by entry; requests that fail (result 0); the pool's free
bytes with the lease after the last request and at its lowest, by syMalloc 1.01's arithmetic (32-byte
units, one for the header); the top-unit watch; where each run ends. Never trace lines or file names.
"""
import json, os, sys

out = sys.argv[1]


def load(name):
    main = json.load(open(os.path.join(out, name + ".json")))
    log, lease, top, opens, hit = [], None, None, 0, None
    for line in open(os.path.join(out, name + ".err")):
        if not line.startswith("{"):
            continue
        rec = json.loads(line)
        if "alloc_log" in rec:
            log = rec["alloc_log"]; entries = rec["entries"]
        elif "lease_calls" in rec:
            lease = rec["lease_calls"]
        elif "top_watch" in rec:
            top = rec["top_watch"]
        elif "fs_open" in rec:
            opens += 1
    assert len(log) == entries, "allocator log truncated"
    return main, log, lease, top, opens


def units(n):
    return ((n + 31) >> 5) + 1


for arg in sys.argv[2:]:
    pid, r5 = arg.split(":"); r5 = int(r5, 16)
    nl, l = load(pid + "-nl"), load(pid + "-l")
    first = nl[0]["hits"][0]
    ret = first["pr"]
    print(f"== {pid}")
    print(f"  heap call: R4 {first['r4']} R5 {first['r5']}, returns to {ret}, sp {first['sp']}; pool "
          f"{int(first['r4'],16)+32:08x} to {int(first['r4'],16)+32+r5:08x}")
    for tag, (main, log, lease, top, opens) in (("no lease", nl), ("lease 0x47000", l)):
        game = [e for e in log if e["caller"] != ret]
        allocs = [e for e in game if e["kind"] == "allocate"]
        print(f"  {tag}: allocator entries {len(log)}; the game's requests {len(allocs)}, releases "
              f"{sum(1 for e in game if e['kind']=='release')} (of 0: {sum(1 for e in game if e['kind']=='release' and e['r4']=='00000000')});"
              f" files opened {opens}; failed requests {sum(1 for e in allocs if e['r0'] in ('00000000','ffffffff'))}")
        if lease:
            print(f"    stage's three calls: placeholder -> {lease[0]}, lease -> {lease[1]}, then release {lease[0]}")
        w = {x["what"]: x for x in top}
        print("    top unit: " + "; ".join(f"{k} {w[k]['n']}" + (f" (first pc {w[k]['first_pc']} step {w[k]['first_step']})" if w[k]['n'] else "")
                                         for k in ("read past RAM", "read first 32", "write past RAM", "write first 32")))
        print(f"    end: {main['end']} at {main['pc']}, step {main['steps']}")
    # the game's own entries, same in both runs?
    a = [(e["kind"], e["r4"], e["caller"], e["r0"] if e["kind"] == "allocate" else "") for e in nl[1] if e["caller"] != ret]
    b = [(e["kind"], e["r4"], e["caller"], e["r0"] if e["kind"] == "allocate" else "") for e in l[1] if e["caller"] != ret]
    n = min(len(a), len(b)); diff = next((i for i in range(n) if a[i] != b[i]), None)
    print(f"  the game's entries compared: {n} in both runs ({len(a)} without, {len(b)} with the lease); "
          + ("every one equal (kind, size or pointer, caller, address)" if diff is None else f"FIRST DIFFERENCE at entry {diff}: {a[diff]} / {b[diff]}"))
    # distinct requests (no lease run's order), with results under both
    seen = {}
    for e in nl[1]:
        if e["caller"] == ret or e["kind"] != "allocate":
            continue
        k = (e["r4"], e["caller"], e["r0"]); seen.setdefault(k, [e["step"], 0]); seen[k][1] += 1
    print("  distinct requests (size from caller -> address, times):")
    for (sz, caller, r0), (step, cnt) in sorted(seen.items(), key=lambda x: x[1][0]):
        print(f"    {sz} from {caller} -> {r0}" + (f" x{cnt}" if cnt > 1 else ""))
    # free bytes with the lease: live blocks by address
    live, low_free, low_at, lowest = {}, None, None, None
    used = units(0x47000) * 32  # the lease block, as the stage leaves it
    for e in l[1]:
        if e["caller"] == ret:
            continue
        if e["kind"] == "allocate" and e["r0"] not in ("00000000", "ffffffff"):
            live[e["r0"]] = units(int(e["r4"], 16)) * 32
            addr = int(e["r0"], 16) - 32; lowest = addr if lowest is None or addr < lowest else lowest
        elif e["kind"] == "release" and e["r4"] in live:
            del live[e["r4"]]
        free = r5 - used - sum(live.values())
        if low_free is None or free < low_free:
            low_free, low_at = free, e["step"]
    end_free = r5 - used - sum(live.values())
    lease_end = int(l[2][1], 16) + 0x47000 if l[2] else None
    print(f"  with the lease: free after the last entry {end_free:,} bytes; lowest {low_free:,} (step {low_at});"
          f" lowest block header the game got {lowest:08x}, {lowest - lease_end:,} bytes above the lease's end {lease_end:08x}")
