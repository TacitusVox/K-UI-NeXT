#!/usr/bin/env python3
"""Room round 2 (measurement aid): reachability of the linked worker's functions from its roots.
usage: callgraph.py native-worker.elf [root ...]   (runs sh-elf-nm, sh-elf-readelf, sh-elf-objdump -d)
Roots: every function address stored in a non-code section (the exports table, the
trace exports and any other pointer table). Edges: every literal or branch target in a
function that is the start of another function. Prints, for chosen roots, the bytes of
functions reachable only from that root."""
import re, struct, subprocess, sys, collections
elf = sys.argv[1]
nm = subprocess.check_output(["sh-elf-nm", "-S", "-n", elf], text=True)
funcs = {}
for line in nm.splitlines():
    p = line.split()
    if len(p) == 4 and p[2] in "tT":
        funcs[int(p[0], 16)] = (p[3], int(p[1], 16))
starts = sorted(funcs)
def owner(a):
    import bisect
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and starts[i] <= a < starts[i] + funcs[starts[i]][1]: return starts[i]
    return None
edges = collections.defaultdict(set); cur = None
for line in subprocess.check_output(["sh-elf-objdump", "-d", elf], text=True).splitlines():
    m = re.match(r'^([0-9a-f]{8}) <(.*)>:', line)
    if m:
        a = int(m.group(1), 16); cur = a if a in funcs else owner(a); continue
    if cur is None: continue
    for t in re.findall(r'\b(8c1[0-9a-f]{5})\b', line):
        v = int(t, 16)
        if v in funcs and v != cur: edges[cur].add(v)
# roots: function addresses stored in non-text allocated sections
secs = subprocess.check_output(["sh-elf-readelf", "-W", "-S", elf], text=True)
data = open(elf, "rb").read()
roots = collections.defaultdict(set)
for line in secs.splitlines():
    if "]" not in line or "Nr" in line or not line.strip().startswith("["): continue
    p = line.split("]", 1)[1].split()
    name, typ, addr, off, size = p[0], p[1], int(p[2], 16), int(p[3], 16), int(p[4], 16)
    if typ != "PROGBITS" or name in (".text",) or name.startswith(".debug") or addr == 0: continue
    for i in range(0, size - 3, 4):
        v = struct.unpack_from("<I", data, off + i)[0]
        if v in funcs: roots[name].add(v)
allroots = set().union(*roots.values())
def reach(rs):
    seen, todo = set(), list(rs)
    while todo:
        f = todo.pop()
        if f in seen: continue
        seen.add(f); todo.extend(edges.get(f, ()))
    return seen
total_text = sum(s for _, s in funcs.values())
print("functions", len(funcs), "bytes", total_text)
for sec, rs in roots.items():
    print("roots in", sec, ":", ", ".join(sorted(funcs[r][0] for r in rs)))
allreach = reach(allroots)
print("reachable from all roots:", len(allreach), "bytes", sum(funcs[f][1] for f in allreach))
unreached = [f for f in funcs if f not in allreach]
print("not reached by references:", sum(funcs[f][1] for f in unreached), "bytes:", ", ".join(funcs[f][0] for f in unreached))
for want in sys.argv[2:]:
    r = [a for a in allroots if funcs[a][0] == want]
    if not r: print("no root", want); continue
    only = reach(r) - reach(allroots - set(r))
    print(f"\nonly from {want}: {sum(funcs[f][1] for f in only)} bytes in {len(only)} functions")
    for f in sorted(only, key=lambda f: -funcs[f][1]): print(f"  {funcs[f][1]:6d} {funcs[f][0]}")
