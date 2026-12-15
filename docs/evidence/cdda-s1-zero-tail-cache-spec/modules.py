# SPDX-License-Identifier: GPL-3.0-only
# S1 spec (docs/cdda-s1-zero-tail-cache-spec.md, 2): which module files kept in this repository's evidence carry the
# stage's zero-tail screen line ("VERIFIED ZERO TAIL", printed only by native_zero_tail_select) and the extent cache
# scope's linked instructions (tools/check_vmu_native_cache_gateway.py check_extent_scope's 54 pinned halfwords,
# literals aside). Reads our own module files only; prints one line per file that has either, then the counts.
# usage: python3 -I modules.py <repo>
import sys, os, struct, hashlib
root = sys.argv[1]
ops = (0x2f86,0x2f96,0x4f22,0xd019,0x402b,9,0xd118,0x6012,0x6803,0xd218,
       0x3020,0x8b09,0xd017,0x2102,9,9,9,9,9,9,9,9,0xd013,0x400b,9,0x6903,
       0xd00f,0x3800,0x8b11,0xd011,0xd111,0x00a3,0x7020,0x3012,0x8bfb,
       0xd010,0x208b,0xd109,0x2102,9,9,9,9,9,9,9,9,0x6093,0x4f26,0x69f6,0x68f6,0xb,9,9)
scope = struct.pack('<54H', *ops)
seen = {}; n = 0
for d, _, fs in os.walk(os.path.join(root, 'docs', 'evidence')):
    for f in fs:
        if not f.endswith('.kui'): continue
        p = os.path.join(d, f); b = open(p, 'rb').read(); n += 1
        h = hashlib.sha256(b).hexdigest()
        zt, sc = b.count(b'VERIFIED ZERO TAIL'), b.count(scope)
        if zt or sc: seen.setdefault((h, zt, sc), []).append(os.path.relpath(p, root))
print('module files read: %d' % n)
for (h, zt, sc), ps in sorted(seen.items(), key=lambda kv: (-kv[0][1], kv[1][0])):
    print('%s zero-tail line %d, extent scope %d: %s' % (h[:16], zt, sc, '; '.join(sorted(ps))))
print('distinct files with the zero-tail line: %d; with the extent scope: %d' %
      (sum(1 for k in seen if k[1]), sum(1 for k in seen if k[2])))
