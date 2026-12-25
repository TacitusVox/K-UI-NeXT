# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, console result of 14 December 2026 (Vigilante 8's stop): for each program the driver
# census names (drivers426's JSON lines on standard input), find every lock normalizer in the program: a PC-relative
# long load of the lock cell's address (any of P0, P1, P2) into Rn, then within 16 instructions MOV.L @Rn,Rx,
# OR Ry,Rx and MOV.L Rx,@Rn, where Ry was loaded from a literal 0xA0000000 in the same window. That is the store
# that makes the lock pointer the P2 alias (the uniform wrapper's and the early-P2 start-up's, in any registers).
# Reads the programs in place; prints ids, addresses and counts only, one JSON line per program.
# usage: python3 -I normscan.py < drivers.jsonl > normalizers.jsonl
import sys, json, struct
LOAD = 0x8C010000
def scan(data, lock):
    n = len(data)
    want = {(lock & 0x1FFFFFFF) | a for a in (0, 0x80000000, 0xA0000000)}
    hits = []
    for off in range(0, n - 1, 2):
        op = struct.unpack_from('<H', data, off)[0]
        if (op & 0xF000) != 0xD000:
            continue
        lit = ((off + 4) & ~3) + (op & 0xFF) * 4
        if lit + 4 > n or struct.unpack_from('<I', data, lit)[0] not in want:
            continue
        rn = (op >> 8) & 15
        window = []
        for k in range(-16, 17):
            o = off + 2 * k
            if 0 <= o <= n - 2:
                window.append((o, struct.unpack_from('<H', data, o)[0]))
        a0 = set()
        for o, w in window:
            if (w & 0xF000) == 0xD000:
                l2 = ((o + 4) & ~3) + (w & 0xFF) * 4
                if l2 + 4 <= n and struct.unpack_from('<I', data, l2)[0] == 0xA0000000:
                    a0.add((w >> 8) & 15)
        after = [(o, w) for o, w in window if o > off]
        for i, (o1, w1) in enumerate(after):
            if (w1 & 0xF00F) == 0x6002 and ((w1 >> 4) & 15) == rn:          # mov.l @Rn,Rx
                rx = (w1 >> 8) & 15
                for j in range(i + 1, len(after)):
                    o2, w2 = after[j]
                    if (w2 & 0xF00F) == 0x200B and ((w2 >> 8) & 15) == rx and ((w2 >> 4) & 15) in a0:  # or Ry,Rx
                        for o3, w3 in after[j + 1:]:
                            if (w3 & 0xF00F) == 0x2002 and ((w3 >> 8) & 15) == rn and ((w3 >> 4) & 15) == rx:  # mov.l Rx,@Rn
                                hits.append('%08X' % (LOAD + o3))
                                break
                        break
                break
    return sorted(set(hits))
for line in sys.stdin:
    d = json.loads(line)
    out = {'id': d['path'].split('/')[-2], 'family': d.get('family'), 'lock_cell': d.get('lock_cell')}
    if d.get('family') is not None:
        data = open(d['path'], 'rb').read()
        out['normalizer_stores'] = scan(data, int(d['lock_cell'], 16))
        out['wrapper'] = d.get('wrapper')
    print(json.dumps(out))
