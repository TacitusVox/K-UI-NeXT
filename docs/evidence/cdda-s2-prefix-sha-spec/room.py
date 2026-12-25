# SPDX-License-Identifier: GPL-3.0-only
"""S2/S3 specs, step 0: K-UI's room under round 3's section 0 rule (docs/cdda-f1-later-round-3-room.md 5), for the
base K-UI 24e67e824a4c (rebuilt) and each prototype K-UI: .text's end against 8C21E000, the LOAD segments and their
sections, runtime.kui's growth against 8,192 bytes plus the read-only and data growth, the payload and memory left.
usage: room.py READELF NAME=ELF,KUI ...  (the first is the base)"""
import json, re, subprocess, sys, os
readelf = sys.argv[1]
def info(elf, kui):
    S = {}
    for l in subprocess.run([readelf, '-SW', elf], capture_output=True, text=True).stdout.splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\s+(\S*)', l)
        if m and m.group(1).startswith('.'): S[m.group(1)] = (int(m.group(3), 16), int(m.group(4), 16), 'A' in m.group(5))
    out = subprocess.run([readelf, '-lW', elf], capture_output=True, text=True).stdout
    loads = [l.split() for l in out.splitlines() if l.strip().startswith('LOAD')]
    maps = out.split('Section to Segment mapping:')[1].splitlines()[2:2 + len(loads)]
    segs = [(int(p[2], 16), int(p[4], 16), int(p[5], 16), m.split()[1:]) for p, m in zip(loads, maps)]
    v = json.loads(subprocess.run([sys.executable, '-I', os.path.join(os.path.dirname(__file__), '..', '..', '..', 'tools', 'runtime_package.py'), 'verify', kui], capture_output=True, text=True).stdout)
    return S, segs, os.path.getsize(kui), v
rows = [(a.split('=')[0],) + info(*a.split('=')[1].split(',')) for a in sys.argv[2:]]
bS, bsegs, bfile, bv = rows[0][1:]
alloc = lambda S: sum(s for n, (a, s, f) in S.items() if f and n not in ('.text', '.bss'))
for name, S, segs, file, v in rows:
    t0, ts, _ = S['.text']; end = t0 + ts
    print('== %s: runtime.kui %d bytes (%+d), payload CRC32 %s' % (name, file, file - bfile, v['crc32']))
    print('  .text %08X to %08X, %d bytes (%+d); .init at %08X; %s' % (t0, end, ts, ts - bS['.text'][1], S['.init'][0],
          'crosses 8C21E000' if end > 0x8C21E000 else '%d bytes left below 8C21E000' % (0x8C21E000 - end)))
    for a, fs, ms, secs in segs: print('  LOAD %08X filesz %06X memsz %06X [%s]' % (a, fs, ms, ' '.join(secs)))
    ro = alloc(S) - alloc(bS)
    print('  read-only and data growth %+d bytes; runtime.kui growth %+d = %s' % (ro, file - bfile,
          'equal' if file - bfile == ro else ('8192 + %d: one 8 KiB step' % ro if file - bfile == 8192 + ro else 'OTHER (stop)')))
    if end > 0x8C21E000: print('  room for code below 8C220000: %d bytes' % (0x8C220000 - end))
    print('  payload %d of 4,194,304 (%d left); memory %d of 8,388,608 (%d left)' % (v['payload_bytes'], 4194304 - v['payload_bytes'], v['memory_bytes'], 8388608 - v['memory_bytes']))
