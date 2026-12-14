# SPDX-License-Identifier: GPL-3.0-only
# Static count, host only. For each program K-UI admits (READY) on the CD
# music route, find the SDK routine that calls the firmware's system vector
# 8C0000E0 with R4=2 (the disc check; every exit rule records it as the
# record's second entry, which the stage patches with its return hook), and
# count what names its entry: PC-relative loads of a pool word holding it,
# bsr/bra to it, and other aligned words holding it (tables). Programs are
# read in place; prints ids, addresses and counts only.
# Limits: a call through a computed address or a word built at run time is
# not seen; a word that merely equals the address is counted.
# usage: python3 -I fn2_reach.py <corpus> <route.jsonl> [id-number ...]
import sys, os, json, struct
C, ROUTE = sys.argv[1], sys.argv[2]
only = sys.argv[3:]
LOAD = 0x8c010000
VEC = (0x8c0000e0, 0xac0000e0)
def s12(x): return x - 4096 if x & 0x800 else x
def scan(b):
    n = len(b) & ~1
    h = struct.unpack_from('<%dH' % (n // 2), b)
    def u16(a):
        o = a - LOAD
        return h[o // 2] if 0 <= o < n else None
    def lit(a):
        o = a - LOAD
        return struct.unpack_from('<I', b, o)[0] if 0 <= o <= len(b) - 4 else None
    ldl = [(LOAD + 2 * i, ((LOAD + 2 * i) & ~3) + 4 + (op & 0xff) * 4, (op >> 8) & 15)
           for i, op in enumerate(h) if op >> 12 == 0xd]
    routines = []
    for pc, la, reg in ldl:
        if lit(la) not in VEC: continue
        fn = None
        for k in range(1, 7):
            op = u16(pc + 2 * k)
            if op is not None and op >> 8 == 0xe4: fn = op & 0xff; break
        if fn != 2: continue
        entry = None
        for k in range(1, 9):
            if u16(pc - 2 * k) == 0x4f22: entry = pc - 2 * k; break
        routines.append((entry if entry is not None else pc, entry is not None, pc))
    out = []
    for entry, prologue, at in routines:
        want = {entry, entry | 0x20000000}
        pool = set(); loads = []
        for pc, la, reg in ldl:
            if lit(la) in want: loads.append('%08X' % pc); pool.add(la)
        data = []
        for v in want:
            needle = struct.pack('<I', v); o = b.find(needle)
            while o >= 0:
                if o % 4 == 0 and LOAD + o not in pool: data.append('%08X' % (LOAD + o))
                o = b.find(needle, o + 1)
        br = ['%08X' % (LOAD + 2 * i) for i, op in enumerate(h)
              if op >> 12 in (0xa, 0xb) and LOAD + 2 * i + 4 + 2 * s12(op & 0xfff) == entry]
        out.append({'entry': '%08X' % entry, 'prologue': prologue, 'vector_load': '%08X' % at,
                    'loads': loads, 'branches': br, 'words': sorted(data)})
    return out
rows = [json.loads(l) for l in open(ROUTE)]
for r in rows:
    if r['result'] != 'READY': continue
    if only and not any(r['id'].startswith(p + '-') for p in only): continue
    d = os.path.join(C, 'games', r['id'])
    name = open(os.path.join(d, 'IP.BIN'), 'rb').read(0x70)[0x60:0x70].decode('ascii', 'replace').strip()
    b = open(os.path.join(d, name), 'rb').read()
    print(json.dumps({'id': r['id'], 'exit_family': r['exit_family'], 'fn2': scan(b)}), flush=True)
