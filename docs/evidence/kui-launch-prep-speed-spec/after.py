# SPDX-License-Identifier: GPL-3.0-only
# [estimate] Host instruction count of K-UI's scans after the index, per program, from the measured per-line counts:
# candidate lines kept; walk lines in reference scans scaled by (trans+movl+movw+word)/halfwords, in anchored scans
# by (jsr+d3xx+d1xx+p2+2fe6+4f22)/halfwords, each x1.5 for the cost of a posting visit; walk lines that cannot be
# placed in a loop count as reference scans; unmatched lines kept; plus the measured index-building count.
# usage: after.py ANN GCOVDIR BYTES INDEXJSON SCAN_IR INDEX_IR
import sys, re, os, json
ann, gdir, nbytes, idx, scan_ir, index_ir = sys.argv[1], sys.argv[2], int(sys.argv[3]), json.loads(sys.argv[4]), int(sys.argv[5]), int(sys.argv[6])
H = nbytes // 2
FILES = {'vmu_native_discovery.c','vmu_native_layout.c','vmu_native_exit.c','vmu_native_firmware_exit.inc','vmu_native_patch.c',
         'vmu_native_discovery_pd109.c','vmu_native_discovery_pd107.c','vmu_native_resolution_cache.c','vmu_native_heap.c','vmu_native_program.c'}
REF = {'vmu_native_discovery.c':{134,184,434},'vmu_native_heap.c':{220,301,1109,1301,481,567,575,628,677,739,790,1466},
       'vmu_native_exit.c':{114,153,529,383,420,504,223},'vmu_native_patch.c':{291,375},'vmu_native_firmware_exit.inc':{32,136,207},
       'vmu_native_program.c':{139,147,185,40},'vmu_native_layout.c':{205,206},'vmu_native_discovery_pd109.c':{130,201},'vmu_native_discovery_pd107.c':{132,205}}
src = os.environ['SRC_DIR']
loops = {}
for f in FILES:
    path = os.path.join(src, f)
    ls = []
    for i, line in enumerate(open(path), 1):
        if re.search(r'for *\((size_t|uint32_t) [a-z_]+=', line): ls.append(i)
    loops[f] = ls
ir = {}; cur = None; ln = None
for line in open(ann):
    m = re.match(r'-- Auto-annotated source: (.*)', line)
    if m: cur = os.path.basename(m.group(1)); ln = None; continue
    if 'events annotated' in line: cur = None; continue
    m = re.match(r'-- line (\d+) ', line)
    if m: ln = int(m.group(1)) - 1; continue
    if cur is None or ln is None or '=>' in line: continue
    m = re.match(r'\s*([\d,]+|\.)\s', line)
    if m:
        ln += 1
        if m.group(1) != '.': ir[(cur, ln)] = ir.get((cur, ln), 0) + int(m.group(1).replace(',', ''))
cnt = {}
for f in os.listdir(gdir):
    if f.endswith('.gcov'):
        for line in open(os.path.join(gdir, f), errors='replace'):
            p = line.split(':', 2)
            if len(p) == 3 and p[0].strip().rstrip('*').isdigit(): cnt[(f[:-5], int(p[1]))] = int(p[0].strip().rstrip('*'))
ref_r = 1.5 * (idx['trans'] + idx['movl'] + idx['movw'] + idx['word']) / H
anc_r = 1.5 * (idx['jsr'] + idx['d3xx'] + idx['d1xx'] + idx['p2'] + idx['2fe6'] + idx['4f22']) / H
walk_ref = walk_anc = cand = unm = 0
for (f, l), v in ir.items():
    if f not in FILES: continue
    c = cnt.get((f, l))
    if c is None: unm += v; continue
    if c < H // 10: cand += v; continue
    prev = [x for x in loops[f] if x <= l and l - x <= 60]
    if prev and prev[-1] not in REF.get(f, set()): walk_anc += v
    else: walk_ref += v
total = walk_ref + walk_anc + cand + unm
after = cand + unm + walk_ref * ref_r + walk_anc * anc_r
# scale the line model onto the measured inclusive scan count
scale = scan_ir / total if total else 1.0
print(json.dumps(dict(scan_before=scan_ir, lines_total=total, walk_ref=walk_ref, walk_anchor=walk_anc, candidate=cand,
    unmatched=unm, ref_ratio=round(ref_r, 4), anchor_ratio=round(anc_r, 4), index_build=index_ir,
    scan_after=int(after * scale + index_ir))))
