#!/usr/bin/env python3
"""Room round 2 (measurement aid): for each object in the linked worker's .data and
.bss, the functions whose code or literal pool names it (objdump's '<_sym>' or
'<_sym+0x..>' comments on literal loads and branches).
usage: refs.py native-worker.elf   (runs sh-elf-nm and sh-elf-objdump -d itself)"""
import collections, re, subprocess, sys
elf = sys.argv[1]
nm = subprocess.check_output(["sh-elf-nm", "-S", "-n", elf], text=True)
objs = {}
for l in nm.splitlines():
    p = l.split()
    if len(p) == 4 and p[2] in "bBdD":
        objs[p[3]] = (int(p[0], 16), int(p[1], 16))
dis = subprocess.check_output(["sh-elf-objdump", "-d", elf], text=True)
users = collections.defaultdict(set); fn = None
for l in dis.splitlines():
    m = re.match(r"^[0-9a-f]{8} <([^>]+)>:", l)
    if m: fn = m.group(1); continue
    for s in re.findall(r"<(_[A-Za-z0-9_.]+?)(?:\+0x[0-9a-f]+)?>", l):
        if s in objs and fn: users[s].add(fn)
for s, (a, n) in sorted(objs.items(), key=lambda kv: kv[1][0]):
    print(f"{a:08x} {n:6d} {s:40s} {', '.join(sorted(users[s])) or '(no code names it)'}")
