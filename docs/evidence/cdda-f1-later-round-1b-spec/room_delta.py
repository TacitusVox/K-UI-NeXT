# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: section sizes of two object files (the switch off and on), per section, and their
# difference. With -ffunction-sections each function is its own section. An estimate of a linked image's growth:
# the sum over the changed sections the image reaches.
# usage: python3 -I room_delta.py SIZE_TOOL OFF.o ON.o
import subprocess, sys
def secs(o):
    out = subprocess.run([sys.argv[1], '-A', o], capture_output=True, text=True, check=True).stdout
    d = {}
    for l in out.splitlines():
        p = l.split()
        if len(p) >= 2 and p[0].startswith(('.text', '.rodata', '.data', '.bss')) and p[1].isdigit():
            d[p[0]] = int(p[1])
    return d
x, y = secs(sys.argv[2]), secs(sys.argv[3])
print('%s -> %s: total %d -> %d, change %+d' % (sys.argv[2], sys.argv[3], sum(x.values()), sum(y.values()), sum(y.values()) - sum(x.values())))
for k in sorted(set(x) | set(y)):
    if x.get(k) != y.get(k): print('  %-58s %6s -> %6s' % (k, x.get(k, '-'), y.get(k, '-')))
