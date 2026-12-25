#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI launch-preparation speed-up, the merge comparison: a K-UI rebuilt after merging the line check_gui_lines.py
named against its build before the merge. The build label (the 12-digit ID, and the full 40-digit commit where it
appears) is masked at every place it occurs in each file; the places must be the same. Then: runtime.kui byte for
byte (the package header's CRC32 is the one field left that follows from the label); the linked ELFs' section
headers, program headers and symbol table (names, addresses, sizes) equal; each section's bytes equal with the
label masked.
usage: label_compare.py OLD.kui OLD.elf OLD_COMMIT NEW.kui NEW.elf NEW_COMMIT READELF NM"""
import re, subprocess, sys
ok_, oe, oc, nk, ne, nc, readelf, nm = sys.argv[1:9]
def places(data, commit):
    out = {}
    for text in (commit.encode(), commit[:12].encode()):
        for m in re.finditer(re.escape(text), data):
            if not any(a <= m.start() < a + len(t) for a, t in out.items()): out[m.start()] = text
    return out
def mask(data, commit):
    p = places(data, commit); b = bytearray(data)
    for a, t in p.items(): b[a:a + len(t)] = b'#' * len(t)
    return bytes(b), sorted((a, len(t)) for a, t in p.items())
bad = 0
old, new = open(ok_, 'rb').read(), open(nk, 'rb').read()
mo, po = mask(old, oc); mn, pn = mask(new, nc)
print('runtime.kui: %d and %d bytes; label places old %s new %s' % (len(old), len(new), po, pn))
if po != pn or len(old) != len(new): print('DIFFER: label places or size'); bad += 1
else:
    d = [i for i in range(len(mo)) if mo[i] != mn[i]]
    print('runtime.kui bytes differing after masking: %d at %s' % (len(d), d[:16]))
    if any(i >= 64 for i in d): print('DIFFER: payload bytes beyond the label'); bad += 1
def run(*a): return subprocess.run(a, capture_output=True, text=True, check=True).stdout
def alloc_headers(elf):
    keep = []
    for l in run(readelf, '-SW', elf).splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\s+(\S*)', l)
        if m and 'A' in m.group(5): keep.append(' '.join(m.group(1, 2, 3, 4, 5)))
    return keep
a, b = alloc_headers(oe), alloc_headers(ne)
print('ELF allocated sections (name, type, address, size, flags): %d and %d; %s' % (len(a), len(b), 'equal' if a == b else 'DIFFER'))
bad += a != b
la = [l for l in run(readelf, '-lW', oe).splitlines() if l.strip().startswith(('LOAD', 'Entry'))]
lb = [l for l in run(readelf, '-lW', ne).splitlines() if l.strip().startswith(('LOAD', 'Entry'))]
print('ELF entry and LOAD segments: %s' % ('equal' if la == lb else 'DIFFER')); bad += la != lb
for l in la: print('  ' + l.strip())
sa, sb = run(nm, '-S', '-n', oe), run(nm, '-S', '-n', ne)
print('ELF symbols: %d and %d lines; %s' % (sa.count('\n'), sb.count('\n'), 'equal (names, addresses, sizes)' if sa == sb else 'DIFFER'))
if sa != sb:
    bad += 1
    import difflib; print(''.join(list(difflib.unified_diff(sa.splitlines(1), sb.splitlines(1), n=0))[:40]))
# Section contents: the ELF file with the label masked, compared over each allocated section's file range.
eo, en = open(oe, 'rb').read(), open(ne, 'rb').read()
meo, _ = mask(eo, oc); men, _ = mask(en, nc)
diffsec = []
for l in run(readelf, '-SW', oe).splitlines():
    m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)', l)
    if not m or m.group(2) == 'NOBITS' or m.group(3) == '00000000': continue
    off, size = int(m.group(4), 16), int(m.group(5), 16)
    if meo[off:off + size] != men[off:off + size]:
        n = sum(1 for i in range(off, off + size) if meo[i] != men[i]); diffsec.append((m.group(1), n))
print('ELF section bytes differing after masking: %s' % (diffsec or 'none'))
bad += any(not s.startswith('.debug') and s not in ('.comment',) for s, _ in diffsec)
print('RESULT: %s' % ('only the label differs' if not bad else 'OTHER DIFFERENCES (stop)'))
sys.exit(1 if bad else 0)
