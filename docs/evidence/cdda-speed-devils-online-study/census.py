# SPDX-License-Identifier: GPL-3.0-only
"""census.py SDO.BIN STARTUP_INFO.JSON: who asks the game's memory pool for blocks, what is left beside the reader's
block, and how big the disc's sound tables and picture files are. Prints addresses, counts and sizes only.
STARTUP_INFO.JSON is the disc's file list in the start-up bundle (the European disc, id 1221)."""
import json, struct, sys
data = open(sys.argv[1], 'rb').read(); base = 0x8C010000
u16 = lambda o: struct.unpack_from('<H', data, o)[0]
u32 = lambda o: struct.unpack_from('<I', data, o)[0]


def calls(target):
    """JSR through a register that the 24 instructions before it load with TARGET, with nothing else in between"""
    out = []
    for o in range(0, len(data) - 1, 2):
        op = u16(o)
        if op & 0xF0FF != 0x400B: continue
        r = op >> 8 & 15
        for k in range(1, 25):
            p = o - 2 * k
            if p < 0: break
            q = u16(p)
            if q & 0xFF00 == 0xD000 | r << 8:
                a = (p + 4 & ~3) + 4 * (q & 255)
                if a + 4 <= len(data) and u32(a) == target: out.append(base + o)
                break
            if q & 0xF0FF in (0x400B, 0x402B) or q == 0x000B: break
    return out


REQUEST, WRAPPER, SOUND = 0x8C010150, 0x8C064174, 0x8C0F00F4
for name, target in (('the pool request', REQUEST), ('the allocate-and-clear wrapper', WRAPPER), ("the sound engine's block request", SOUND)):
    c = calls(target)
    print('%s %08X is called from %d places: %s' % (name, target, len(c), ' '.join('%08X' % x for x in c)))
POOL, READER = 0x8D000000 - 0x8C30A1A0, 290880
channels = [0x66800, 8 << 20, 1 << 20]
KEPT = sum(channels) + 3 * 32  # a kept block costs 32 bytes more than its size
print('pool %d; the three channels %s = %d with their headers' % (POOL, channels, KEPT))
for mode, work in (('1 and 2', 3077120), ('3', 1600000), ('5 and 7', 800000), ('4 and 6', 0)):
    left = POOL - KEPT - (work + 32 if work else 0)
    print('picture mode %-8s work area %8d; left %8d alone, %8d beside the reader (%d)' % (mode, work, left, left - READER, READER))
files = [(i['path'], i['bytes']) for i in json.load(open(sys.argv[2]))['inventory'] if not i.get('flags', 0) & 2]
dat = sorted((b for p, b in files if p.upper().endswith('.DAT') and '/BNK_' in p.upper()), reverse=True)
osb = sorted((b for p, b in files if p.upper().endswith('.OSB')), reverse=True)
chb = sorted((b for p, b in files if p.upper().endswith('.CHB')), reverse=True)
print('sound tables BNK_*.DAT: %d files, the six biggest %s = %d' % (len(dat), dat[:6], sum(dat[:6])))
print('sound banks *.OSB: %d files, the biggest %d' % (len(osb), osb[0]))
print('picture files *.CHB: %d files, over 131,072 bytes %d, over 262,144 %d, over 524,288 %d, the biggest %d' % (
    len(chb), sum(b > 131072 for b in chb), sum(b > 262144 for b in chb), sum(b > 524288 for b in chb), chb[0]))
SMALL, PICTURE = 33500, 131072
left = POOL - KEPT - 3077152 - READER
print('beside the reader in mode 1: %d; less small sound blocks (about %d, as Speed Devils) and the six biggest tables: %d; a 256 x 256 picture at 2 bytes: %d' % (
    left, SMALL, left - SMALL - sum(dat[:6]), PICTURE))
