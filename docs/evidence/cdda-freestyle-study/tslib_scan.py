# SPDX-License-Identifier: GPL-3.0-only
# Which programs of the corpus hold the same V-blank write as Freestyle Scooter (TSLib's TSVsync.c)?
# usage: python3 -I tslib_scan.py GAMES_DIR
# Reads every file of every folder; prints names, addresses and counts only. A hit is a store
# mov.b/w/l Rs,@(r0,Rn) or @Rn whose Rn was loaded, at most 24 bytes earlier, from a literal in
# 8C000000-8C00FFFF (or the 0C/AC mirrors), with a mask literal 0FFF, 1FFF, 3FFF or 7FFF loaded near it.
import os, re, sys, struct, zlib
lit = re.compile(rb'(?s)..\x00[\x0c\x8c\xac]')
root = sys.argv[1]; folders = files = 0; marked = []; hit = []; drivers = {}
for d in sorted(os.listdir(root)):
    p = os.path.join(root, d)
    if not os.path.isdir(p): continue
    folders += 1
    for f in sorted(os.listdir(p)):
        q = os.path.join(p, f)
        if f.upper().endswith('.DRV') and os.path.isfile(q): drivers.setdefault(zlib.crc32(open(q, 'rb').read()) & 0xFFFFFFFF, set()).add(d)
        if not os.path.isfile(q) or f.upper().endswith(('.DRV', '.JSON', '.TXT')) or f.upper() == 'IP.BIN': continue
        b = open(q, 'rb').read(); files += 1; H = lambda o: b[o] | b[o + 1] << 8
        marks = [m.decode().strip('\0') for m in (b'TSVsync.c', b'NUCLEAR\0', b'TSLib', b'TSSound.c', b'Titanium') if m in b]
        if marks: marked.append((d, f, marks))
        pos = 0
        while True:
            m = lit.search(b, pos)
            if not m: break
            at = m.start(); pos = at + 1
            if at & 3: continue
            pos = at + 4; v = struct.unpack_from('<I', b, at)[0]
            for o in range(max(0, at - 1024) & ~1, at, 2):
                h = H(o)
                if h >> 12 != 0xD or (o & ~3) + 4 + (h & 255) * 4 != at: continue
                rn = h >> 8 & 15; mask = None; end = min(len(b) - 1, o + 24)
                for k in range(max(0, o - 16), end, 2):
                    w = H(k)
                    if w >> 12 == 9 and k + 4 + (w & 255) * 2 + 2 <= len(b) and H(k + 4 + (w & 255) * 2) in (0xFFF, 0x1FFF, 0x3FFF, 0x7FFF): mask = H(k + 4 + (w & 255) * 2)
                if not mask: continue
                for k in range(o + 2, end, 2):
                    w = H(k)
                    if (w >> 8 & 15) == rn and ((w >> 12 == 0 and w & 15 in (4, 5, 6)) or (w >> 12 == 2 and w & 15 in (0, 1, 2))): hit.append((d, f, k, v, mask))
print('folders', folders, 'files read', files)
print('with TSLib marks:', len(marked)); [print('  ', d, f, ' '.join(m)) for d, f, m in marked]
print('with the write:', len(hit)); [print(f'   {d} {f} +{o:X} base {v:08X} mask {m:04X}') for d, f, o, v, m in hit]
own = [(c, s) for c, s in drivers.items() if '464-T40214D-50-FREESTYLE-SCOOTER' in s]
for c, s in own: print(f'the sound driver of Freestyle Scooter, check sum {c:08X}: the same file in {len(s)} folders, with its own')
