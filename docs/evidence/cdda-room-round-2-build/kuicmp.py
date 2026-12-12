#!/usr/bin/env python3
"""Room round 2 (build check): where two reader modules differ, against where each
carries the worker's image and fix-up table.
usage: kuicmp.py A_DIR B_DIR   (reads retail-toy-test-105.kui, native-worker.bin/.reloc)"""
import sys
a, b = sys.argv[1:3]
rd = lambda d, f: open(f"{d}/{f}", "rb").read()
ka, kb = rd(a, "retail-toy-test-105.kui"), rd(b, "retail-toy-test-105.kui")
print(f"module {len(ka)} -> {len(kb)} bytes")
wa = ka.find(rd(a, "native-worker.bin")); wb = kb.find(rd(b, "native-worker.bin"))
end = wa + len(rd(a, "native-worker.bin")) + len(rd(a, "native-worker.reloc"))
print(f"worker image at 0x{wa:x} in A, 0x{wb:x} in B; with its table up to 0x{end:x}; table contiguous in both: "
      f"{ka.find(rd(a, 'native-worker.reloc')) == wa + len(rd(a, 'native-worker.bin')) and kb.find(rd(b, 'native-worker.reloc')) == wb + len(rd(b, 'native-worker.bin'))}")
runs = []; i = 0; n = min(len(ka), len(kb))
while i < n:
    if ka[i] == kb[i]: i += 1; continue
    j = i
    while j < n and ka[j] != kb[j]: j += 1
    runs.append((i, j)); i = j
out = [(x, y) for x, y in runs if not (wa <= x and y <= end)]
print(f"differing runs {len(runs)}, bytes {sum(y - x for x, y in runs)}; outside the worker image and table: "
      + (", ".join(f"0x{x:x}-0x{y:x}" for x, y in out) or "none"))
