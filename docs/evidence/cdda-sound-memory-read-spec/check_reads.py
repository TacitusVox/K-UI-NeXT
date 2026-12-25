#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Roadsters' sound-memory reads: the program facts behind
docs/cdda-sound-memory-read-spec.md, section 1.

usage: python3 -I check_reads.py <US game dir> <PAL game dir>

Each game dir holds the owner's 1ST_READ.BIN and startup-info.json (read in
place, never copied). Prints addresses, words, sizes and verdicts only."""
import hashlib, json, os, re, struct, sys

GAME = 0x8C010000
SHA = {'US': '6534c7c7', 'PAL': '3ef48a63'}

# Same code at other addresses: (US, PAL).
AT = {
    'loader':    (0x8C063D60, 0x8C067580),  # name -> size, heap, load
    'getsize':   (0x8C074A50, 0x8C078F90),
    'heapalloc': (0x8C073840, 0x8C077D80),
    'fileload':  (0x8C074944, 0x8C078E84),
    'callback':  (0x8C0635C0, 0x8C066DE0),  # registered file callback
    'read':      (0x8C063790, 0x8C066FB0),  # its read case
    'libread':   (0x8C0A8E5E, 0x8C0AF1DE),  # disc library read
    'aligned':   (0x8C0A8FC4, 0x8C0AF344),  # its 32-byte-aligned path
    'setter':    (0x8C0A8E44, 0x8C0AF1C4),  # per-handle mode setter
    'open':      (0x8C0A8400, 0x8C0AE780),  # mode copied at open
    'builder':   (0x8C0B5B06, 0x8C0BBE86),  # GD read request builder
}
NAMES = ('engines.kat', 'drivers.kat', 'shell.kat')
AICA = b"can't read an asset into aica memory using gdfs"
fails = 0


def verdict(ok, text):
    global fails
    fails += not ok
    print('  %s %s' % ('PASS' if ok else 'FAIL', text))


class Image:
    def __init__(self, path):
        self.b = open(path, 'rb').read()

    def h(self, a):
        return struct.unpack_from('<H', self.b, a - GAME)[0]

    def w(self, a):
        return struct.unpack_from('<I', self.b, a - GAME)[0]

    def lit(self, pc):
        op = self.h(pc)
        if op & 0xF000 != 0xD000:
            return None
        return self.w((pc & ~3) + 4 + (op & 0xFF) * 4)

    def bsr(self, pc):
        op = self.h(pc)
        if op & 0xF000 != 0xB000:
            return None
        d = op & 0xFFF
        return pc + 4 + 2 * (d - 0x1000 if d & 0x800 else d)

    def find_lits(self, value, lo, hi):
        return [pc for pc in range(lo, hi, 2) if self.lit(pc) == value]


def check(tag, folder):
    i = 0 if tag == 'US' else 1
    A = {k: v[i] for k, v in AT.items()}
    path = os.path.join(folder, '1ST_READ.BIN')
    raw = open(path, 'rb').read()
    sha = hashlib.sha256(raw).hexdigest()
    print('== %s 1ST_READ.BIN sha256 %s..%s, %d bytes' % (tag, sha[:8], sha[-4:], len(raw)))
    verdict(sha.startswith(SHA[tag]), 'the program the diagnosis read')
    m = Image(path)
    end = GAME + len(raw) - 4

    # 1. The start-up loads three catalogues through one loader.
    for name in NAMES:
        at = [GAME + x.start() for x in re.finditer(re.escape(name.encode()) + b'\0', raw)]
        sites = m.find_lits(at[0], GAME, end) if len(at) == 1 else []
        # the next bsr within three instructions (a delay slot may sit between)
        calls = [next((m.bsr(q) for q in (pc + 2, pc + 4, pc + 6) if m.bsr(q)), None) for pc in sites]
        verdict(len(sites) == 1 and calls == [A['loader']],
                "'%s' at %08X: loaded at %s, then bsr %s" % (
                    name, at[0] if at else 0, ' '.join('%08X' % s for s in sites),
                    ' '.join('%08X' % c for c in calls if c)))

    # 2. The loader: size, audio-heap allocation (align 32, kind 2), load.
    L = A['loader']
    verdict(m.lit(L + 0x0A) == A['getsize'] and m.lit(L + 0x24) == A['heapalloc'] and
            m.h(L + 0x1E) == 0xE702 and m.h(L + 0x26) == 0xE620 and
            m.lit(L + 0x32) == A['fileload'],
            'loader %08X: size %08X; heap %08X with r6=32 (mov #32,r6) r7=2 (mov #2,r7); load %08X'
            % (L, A['getsize'], A['heapalloc'], A['fileload']))
    s = [GAME + x.start() for x in re.finditer(b'amHeapAlloc - audio heap not initialized\0', raw)]
    lits = m.find_lits(s[0], A['heapalloc'], A['heapalloc'] + 0x40) if len(s) == 1 else []
    verdict(bool(lits), 'the heap routine names the audio heap ("amHeapAlloc - audio heap ...", %08X)'
            % (s[0] if s else 0))

    # 3. The registered callback's read case, and its 32-byte rule.
    C, R = A['callback'], A['read']
    verdict(m.h(C + 0x3A) == 0x8801 and m.bsr(C + 0x44) == R,
            'callback %08X: operation 1 (cmp/eq #1) -> bsr %08X' % (C, R))
    verdict(m.h(R + 0x30) == 0xE21F and m.h(R + 0x32) == 0x22C8 and m.h(R + 0x34) == 0x8B5A,
            'read %08X: refuses a buffer with (buffer & 31) != 0 (mov #31,r2; tst r12,r2; bf)' % R)
    verdict(m.lit(R + 0x98) == A['libread'],
            'read %08X: whole sectors straight into the buffer through %08X' % (R, A['libread']))

    # 4. The library read: an aligned buffer takes the aligned path.
    LR, AL = A['libread'], A['aligned']
    verdict(m.h(LR + 0x02) == 0xE31F and m.h(LR + 0x12) == 0x23B8 and m.bsr(LR + 0x36) == AL,
            'library read %08X: (buffer & 31) == 0 -> bsr %08X' % (LR, AL))
    k = [pc for pc in range(AL, AL + 0x100, 2) if m.h(pc) == 0xE04E and m.h(pc + 2) == 0x07ED]
    verdict(len(k) == 1, 'aligned path: the transfer mode is the handle halfword +78 (mov #78,r0; mov.w @(r0,r14),r7) at %s'
            % ' '.join('%08X' % x for x in k))

    # 5. The mode: 1 at open, from a default word; the setter is never called.
    O = A['open']
    dflt = m.lit(O)
    verdict(dflt is not None and m.h(O + 2) == 0x6121 and (m.h(dflt) if dflt else None) == 1,
            'open %08X copies the default halfword %08X = %s into the handle'
            % (O, dflt or 0, m.h(dflt) if dflt else '?'))
    S = A['setter']
    verdict(m.h(S + 0x10) == 0xE04E and m.h(S + 0x12) == 0x0455,
            'setter %08X writes the handle halfword +78' % S)
    refs = m.find_lits(S, GAME, end) + [pc for pc in range(GAME, end, 2) if m.bsr(pc) == S]
    verdict(not refs, 'no literal and no bsr names the setter %08X (%d found)' % (S, len(refs)))

    # 6. The builder: mode 1 -> command 17 with buffer & 1FFFFFFF;
    #    mode 0 -> command 16 with buffer | A0000000; buffer kept in r13.
    B = A['builder']
    verdict(m.h(B + 0x0E) == 0x6D63 and m.lit(B + 0x12) == 0x1FFFFFFF and
            m.h(B + 0x18) == 0x8801 and m.h(B + 0x2A) == 0xE411 and
            m.lit(B + 0x30) == 0xA0000000 and m.h(B + 0x32) == 0xE410,
            'builder %08X: mov r6,r13; mode 1 -> command 17, buffer & 1FFFFFFF; mode 0 -> command 16, buffer | A0000000' % B)

    # 7. The library's own bank loader refuses sound memory.
    verdict(raw.count(AICA) == 1, 'the library string "%s" is present' % AICA.decode())

    # 8. The sizes, from the image's file table (startup-info.json).
    info = json.load(open(os.path.join(folder, 'startup-info.json')))
    inv = {e['path'].upper(): e for e in info['inventory']}
    total = 0
    for name in NAMES:
        e = inv[name.upper()]
        whole, tail = divmod(e['bytes'], 2048)
        total += e['bytes']
        print('  %-11s LBA %d, %d bytes: %d whole sectors (%d bytes) by one read, tail %d by the game\'s CPU'
              % (name.upper(), e['lba'], e['bytes'], whole, whole * 2048, tail))
    print('  the three: %d bytes; from 00830040 they end below %08X' % (total, 0x00830040 + total))
    verdict(0x00830040 + total <= 0x009F4000, 'all three, unpadded, lie below the survey window 009F4000')


if len(sys.argv) != 3:
    sys.exit(__doc__)
check('US', sys.argv[1])
check('PAL', sys.argv[2])
print('ALL PASS' if not fails else '%d FAIL' % fails)
sys.exit(1 if fails else 0)
