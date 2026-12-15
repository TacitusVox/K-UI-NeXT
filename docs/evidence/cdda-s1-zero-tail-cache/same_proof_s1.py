# SPDX-License-Identifier: GPL-3.0-only
# Fix S1, check 4 (docs/cdda-s1-zero-tail-cache-spec.md 7): the S1 spec's same_proof.py
# (docs/evidence/cdda-s1-zero-tail-cache-spec/same_proof.py) with one change: where native_zero_tail_select's call
# before the "VERIFIED ZERO TAIL" line names the zero-tail cache scope (the extent scope's 54 halfwords), the proof is
# that scope's fifth literal. Otherwise as the spec's: the proof's bytes up to its literal pool end are compared, with
# words that name an address inside the payload (relocated literals) compared by their offset from the proof; and
# direct() likewise. Each payload (file offset 0x40) runs at 8CDFE000.
# usage: python3 -I same_proof_s1.py <A.kui> <B.kui>
import sys, struct
BASE = 0x8cdfe000
SCOPE = (0x2f86,0x2f96,0x4f22,0xd019,0x402b,9,0xd118,0x6012,0x6803,0xd218,
         0x3020,0x8b09,0xd017,0x2102,9,9,9,9,9,9,9,9,0xd013,0x400b,9,0x6903,
         0xd00f,0x3800,0x8b11,0xd011,0xd111,0x00a3,0x7020,0x3012,0x8bfb,
         0xd010,0x208b,0xd109,0x2102,9,9,9,9,9,9,9,9,0x6093,0x4f26,0x69f6,0x68f6,0xb,9,9)
def load(path):
    b = open(path, 'rb').read(); assert b[:7] == b'KUIRUN1'; p = b[0x40:]
    s = BASE + p.index(b'VERIFIED ZERO TAIL\0')
    slot = next(o for o in range(0, len(p) - 3, 4) if struct.unpack_from('<I', p, o)[0] == s)
    use = next(o for o in range(0, len(p) - 1, 2) if struct.unpack_from('<H', p, o)[0] >> 12 == 0xd and
               ((BASE + o) & ~3) + 4 + 4 * (struct.unpack_from('<H', p, o)[0] & 0xff) == BASE + slot)
    f = use
    while struct.unpack_from('<H', p, f)[0] != 0x2f86: f -= 2
    targets = []
    for o in range(f, use, 2):
        op = struct.unpack_from('<H', p, o)[0]
        if op >> 12 == 0xd: targets.append(struct.unpack_from('<I', p, ((BASE + o) & ~3) + 4 + 4 * (op & 0xff) - BASE)[0])
    scope = struct.pack('<54H', *SCOPE)
    via = None
    for i, t in enumerate(targets):
        if BASE <= t < BASE + len(p) - 140 and p[t - BASE:t - BASE + 108] == scope:
            via, targets[i] = t, struct.unpack_from('<I', p, t - BASE + 108 + 16)[0]
    zt = next(t for t in targets if BASE <= t < BASE + len(p) and
              any(struct.unpack_from('<I', p, x - BASE)[0] == 0xdeaddead for x in range(t, t + 0x400, 4)))
    print('%s: the select calls %s' % (path.rsplit('/', 1)[-1],
          'the zero-tail cache scope at %08X, whose proof literal names %08X' % (via, zt) if via else 'the proof directly'))
    return p, zt
(pa, za), (pb, zb) = load(sys.argv[1]), load(sys.argv[2])
# the proof's extent: from its start to the end of the literal pool after its last rts (the next function's push)
end = za - BASE
while not (struct.unpack_from('<H', pa, end)[0] == 0x000b and end - (za - BASE) > 0x200): end += 2
end += 4
while struct.unpack_from('<H', pa, end)[0] != 0x2f86 and struct.unpack_from('<H', pa, end)[0] != 0x6043: end += 2
n = end - (za - BASE)
A, B = pa[za - BASE: za - BASE + n], pb[zb - BASE: zb - BASE + n]
diff, reloc = [], 0
for i in range(0, n, 2):
    if A[i:i + 2] == B[i:i + 2]: continue
    j = i & ~3
    wa, wb = struct.unpack_from('<I', A, j)[0], struct.unpack_from('<I', B, j)[0]
    if BASE <= wa < BASE + len(pa) and BASE <= wb < BASE + len(pb) and wa - za == wb - zb: reloc += 1; continue
    diff.append(i)
print('proof at %08X in A, %08X in B; %d bytes compared (to its literal pool end)' % (za, zb, n))
print('halfwords differing only as a relocated address word (same offset from the proof): %d' % reloc)
print('other differing halfwords: %d %s' % (len(diff), ['+%X' % d for d in diff[:8]]))
print('SAME PROOF' if not diff else 'DIFFERENT')
# direct(): the one in-payload literal the proof loads that lies before it (its callee), with its 44 bytes and pool.
def callee(p, z):
    for o in range(z - BASE, z - BASE + 0x80, 2):
        op = struct.unpack_from('<H', p, o)[0]
        if op >> 12 == 0xd:
            t = struct.unpack_from('<I', p, ((BASE + o) & ~3) + 4 + 4 * (op & 0xff) - BASE)[0]
            if BASE <= t < z: return t
da, db = callee(pa, za), callee(pb, zb)
print('direct() at %08X in A, %08X in B; 44 bytes with its pool equal: %s; same offset below the proof: %s'
      % (da, db, pa[da - BASE:da - BASE + 44] == pb[db - BASE:db - BASE + 44], za - da == zb - db))
