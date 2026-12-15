# SPDX-License-Identifier: GPL-3.0-only
# Joins callgrind per-line Ir (-O2 build) with gcov per-line counts (-O0 build) for one first launch, and splits
# each scan file's cost into lines run at least 10% as often as the file has halfwords ("walk" lines, paid on every
# halfword of a whole-image scan) and the rest ("candidate" lines). Counts only. usage: lines.py ANN GCOVDIR BYTES
import sys, re, os, json
ann, gdir, nbytes = sys.argv[1], sys.argv[2], int(sys.argv[3])
H = nbytes // 2
BUILDER = {'vmu_native_discovery.c','vmu_native_layout.c','vmu_native_exit.c','vmu_native_firmware_exit.inc',
           'vmu_native_patch.c','vmu_native_discovery_pd109.c','vmu_native_discovery_pd107.c',
           'vmu_native_resolution_cache.c','vmu_native_heap.c','vmu_native_heap_bottom_code.inc','native_sdk_sci_family.c','native_sdk_sci_family.inc'}
EXTENT = {'vmu_native_program.c'}
ir = {}; cur = None; ln = None
for line in open(ann):
    m = re.match(r'-- Auto-annotated source: (.*)', line)
    if m: cur = os.path.basename(m.group(1)); ln = None; continue
    if re.match(r'^Ir\s*$', line.strip()+'') and ln is not None: cur=None; continue
    m = re.match(r'-- line (\d+) ', line)
    if m: ln = int(m.group(1)) - 1; continue
    if cur is None or ln is None: continue
    if '=>' in line: continue
    if 'events annotated' in line or line.startswith('-----'): 
        if line.startswith('-----') and ln is not None and cur is not None: pass
        continue
    m = re.match(r'\s*([\d,]+|\.)\s', line)
    if m:
        ln += 1
        if m.group(1) != '.':
            ir[(cur, ln)] = ir.get((cur, ln), 0) + int(m.group(1).replace(',', ''))
cnt = {}
for f in os.listdir(gdir):
    if not f.endswith('.gcov'): continue
    name = f[:-5]
    for line in open(os.path.join(gdir, f), errors='replace'):
        parts = line.split(':', 2)
        if len(parts) < 3: continue
        c = parts[0].strip().rstrip('*')
        if c.isdigit(): cnt[(name, int(parts[1]))] = int(c)
out = {}
for group, files in (('builder', BUILDER), ('extent', EXTENT)):
    walk = cand = 0; unknown = 0
    for (f, l), v in ir.items():
        if f not in files: continue
        c = cnt.get((f, l))
        if c is None: unknown += v
        elif c >= H // 10: walk += v
        else: cand += v
    out[group] = dict(walk=walk, candidate=cand, unmatched=unknown)
print(json.dumps(out))
