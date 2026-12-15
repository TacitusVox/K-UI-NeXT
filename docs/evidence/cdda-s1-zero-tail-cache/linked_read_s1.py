# SPDX-License-Identifier: GPL-3.0-only
# Fix S1, check 4 (docs/cdda-s1-zero-tail-cache-spec.md 7): the S1 spec's linked_read.py
# (docs/evidence/cdda-s1-zero-tail-cache-spec/linked_read.py) on a reader that may hold two copies of the extent
# scope's 54 halfwords (the extent scope, then S1's zero-tail scope). Changes from the spec's script:
#  - every copy of the scope is listed with its literals; the base comes from the first copy's P2 literal and each
#    copy's own P2 literal must agree with it;
#  - where native_zero_tail_select's call names a scope copy, the proof is that copy's proof literal;
#  - with BASE.kui, native_zero_tail_select's bytes are compared with the base reader's: every differing word must be
#    its call literal (now the scope) or a word naming a stage address, 8CDFE000 to 8CF00000, in both (a relocated
#    literal: the payload or the stage's BSS after it).
# Our own module only. The KUIRUN1 payload (file offset 0x40) runs at 8CDFE000.
# usage: python3 -I linked_read_s1.py <reader.kui> <objdump> [<base.kui>]
import sys, struct, subprocess, tempfile, os, re
kui, objdump = sys.argv[1], sys.argv[2]
b = open(kui, 'rb').read(); assert b[:7] == b'KUIRUN1'; p = b[0x40:]
ops = (0x2f86,0x2f96,0x4f22,0xd019,0x402b,9,0xd118,0x6012,0x6803,0xd218,
       0x3020,0x8b09,0xd017,0x2102,9,9,9,9,9,9,9,9,0xd013,0x400b,9,0x6903,
       0xd00f,0x3800,0x8b11,0xd011,0xd111,0x00a3,0x7020,0x3012,0x8bfb,
       0xd010,0x208b,0xd109,0x2102,9,9,9,9,9,9,9,9,0x6093,0x4f26,0x69f6,0x68f6,0xb,9,9)
sc = struct.pack('<54H', *ops)
copies = []
at = p.find(sc)
while at >= 0: copies.append(at); at = p.find(sc, at + 1)
assert 1 <= len(copies) <= 2
at = copies[0]
lit = struct.unpack_from('<8I', p, at + 108)
base = lit[0] - 0x20000000 - 12 - at
print('payload %d bytes; %d copies of the extent scope\'s 54 halfwords, each %d bytes with its literals'
      % (len(p), len(copies), 108 + 32))
print('base from the first copy\'s P2 literal: %08X' % base)
A = lambda off: base + off
scopes = {}
for i, c in enumerate(copies):
    l = struct.unpack_from('<8I', p, c + 108)
    assert l[0] == A(c) + 12 + 0x20000000 and l[1:4] == (0xff00001c, 0x100, 0x909) and l[5:] == (0x8c000000, 0x8d000000, 0x808)
    scopes[A(c)] = l[4]
    print('%s scope %08X: literals P2 %08X CCR %08X expected %X on %X proof %08X RAM %08X..%08X restore-or %X'
          % (('extent', 'second (zero-tail)')[i], A(c), *l))
def u16(a): return struct.unpack_from('<H', p, a - base)[0]
def u32(a): return struct.unpack_from('<I', p, a - base)[0]
s = p.find(b'VERIFIED ZERO TAIL\0'); assert s >= 0 and p.find(b'VERIFIED ZERO TAIL', s + 1) < 0
slots = [o for o in range(0, len(p) - 3, 4) if struct.unpack_from('<I', p, o)[0] == A(s)]
print('"VERIFIED ZERO TAIL" at %08X; literal slots naming it: %s' % (A(s), ', '.join('%08X' % A(o) for o in slots)))
users = []
for o in range(0, len(p) - 1, 2):
    op = struct.unpack_from('<H', p, o)[0]
    if op >> 12 == 0xd and ((A(o) & ~3) + 4 + 4 * (op & 0xff)) in [A(x) for x in slots]: users.append(A(o))
print('loads of that slot: %s' % ', '.join('%08X' % u for u in users))
assert len(users) == 1
# The select function: back to the instruction after the previous rts and its slot, forward to its rts.
f = users[0]
while u16(f) != 0x2f86: f -= 2   # the function's first push (mov.l r8,@-r15)
e = users[0]
while u16(e) != 0x000b: e += 2
e += 4
def dis(lo, hi):
    fd, tmp = tempfile.mkstemp(suffix='.bin', dir=os.environ.get('TMPDIR', '/tmp'))
    try:
        os.write(fd, p); os.close(fd)
        out = subprocess.run([objdump, '-D', '-b', 'binary', '-m', 'sh4', '-EL', '--adjust-vma=0x%x' % base,
            '--start-address=0x%x' % lo, '--stop-address=0x%x' % hi, tmp], capture_output=True, text=True).stdout
    finally:
        os.unlink(tmp)
    return [l.strip() for l in out.splitlines() if re.match(r'^\s*[0-9a-f]+:\t', l)]
def calls(lo, hi):
    # each jsr @Rn with the literal of the nearest earlier mov.l @(d,pc),Rn in [lo, call); bsr marked as such
    r = []
    for a in range(lo, hi, 2):
        op = u16(a)
        if op & 0xf0ff == 0x400b:
            reg = (op >> 8) & 15
            for k in range(1, (a - lo) // 2 + 1):   # the nearest earlier load of that register in the function
                q = u16(a - 2 * k)
                if q >> 12 == 0xd and (q >> 8) & 15 == reg:
                    r.append((a, u32(((a - 2 * k) & ~3) + 4 + 4 * (q & 0xff)))); break
            else: r.append((a, None))
        elif op >> 12 == 0xb: r.append((a, 'bsr'))
    return r
print('\n== native_zero_tail_select %08X..%08X (%d bytes)' % (f, e, e - f))
for a, t in calls(f, e): print('  call at %08X -> %s' % (a, '%08X' % t if isinstance(t, int) else t))
called = [t for a, t in calls(f, users[0]) if isinstance(t, int)]
for t in called:
    if t in scopes: print('  call %08X is a scope copy; its proof literal names %08X' % (t, scopes[t]))
zt = [scopes.get(t, t) for t in called]
zt = [t for t in zt if any(u32(x) == 0xdeaddead for x in range(t, t + 0x400, 4))]
assert len(zt) == 1; zt = zt[0]
print('  the proof called before the line (the one whose literal pool holds DEADDEAD): %08X' % zt)
for l in dis(f, e): print('   ', l)
def body(start):
    # the last rts of the function: the proof has one return path in the linked code; stop at the literal pool.
    a = start; ends = []
    while True:
        if u16(a) == 0x000b: ends.append(a)
        if ends and a > ends[-1] + 2 and (u16(a) == 0x2f86 or a - ends[-1] > 0x200): break
        a += 2
        if a - start > 0x800: break
    return ends
STORE = re.compile(r'\bmov\.[bwl]\s+(r\d+|r0),@(?:-?(r\d+)|\(\d+,(r\d+)\)|\(r0,(r\d+)\))|\bsts\.l\s+\w+,@-(r\d+)|\bstc\.l\s+\w+,@-(r\d+)|\bmov\.[bwl]\s+r0,@\(\d+,(gbr)\)')
def pool(lo, hi):
    # PC-relative literal words the function loads (mov.l/mov.w/mova @(d,pc)): data, not instructions.
    d = set()
    for a in range(lo, hi, 2):
        if a in d: continue
        op = u16(a)
        if op >> 12 == 0xd: t = (a & ~3) + 4 + 4 * (op & 0xff); d.update((t, t + 2))
        elif op >> 12 == 0x9: d.add(a + 4 + 2 * (op & 0xff))
    return {x for x in d if lo <= x < hi}
def audit(name, lo, hi):
    data = pool(lo, hi)
    lines = [l for l in dis(lo, hi) if int(l.split(':')[0], 16) not in data]
    st = {}; frame = 0; c = 0; rts = 0; loads = set()
    for l in lines:
        ins = l.split('\t', 2)[-1]
        m = STORE.search(ins)
        if m:
            reg = next(g for g in m.groups()[1:] if g)
            st[reg] = st.get(reg, 0) + 1
        if re.search(r'@-r15', ins) and ('mov.l' in ins or 'sts.l' in ins): frame += 4
        m2 = re.match(r'add\s+#(-\d+),r15', ins)
        if m2: frame += -int(m2.group(1))
        if ins.startswith('jsr') or ins.startswith('bsr') or ins.startswith('jmp'): c += 1
        if ins.startswith('rts'): rts += 1
        m3 = re.search(r'!\s*([0-9a-f]+)$', ins)
        if m3 and ins.startswith('mov.'): loads.add(int(m3.group(1), 16))
    print('\n== %s %08X..%08X: %d instructions; stores by base register %s; frame %d bytes; calls %d; rts %d'
          % (name, lo, hi, len(lines), st, frame, c, rts))
    print('  literal values it loads: %s' % ', '.join('%X' % v for v in sorted(loads)))
    print('  %d halfwords of the range are its literal words, not read as instructions' % len(data))
    return lines
ends = body(zt)
zlines = audit('kui_vmu_native_program_zero_tail (linked)', zt, ends[-1] + 4)
for a, t in calls(zt, ends[-1] + 4): print('  call at %08X -> %s' % (a, '%08X' % t if isinstance(t, int) else t))
tg = {t for a, t in calls(zt, ends[-1] + 4) if isinstance(t, int)}
for t in sorted(tg):
    audit('callee %08X (direct())' % t, t, body(t)[-1] + 4)
print('\n== the zero-tail proof\'s loops (the word loop holds the first jsr after DEADDEAD\'s compare):')
for l in zlines: print('   ', l)
if len(sys.argv) > 3:
    q = open(sys.argv[3], 'rb').read(); assert q[:7] == b'KUIRUN1'; q = q[0x40:]
    bs = q.find(b'VERIFIED ZERO TAIL\0'); assert bs >= 0
    bslot = [o for o in range(0, len(q) - 3, 4) if struct.unpack_from('<I', q, o)[0] == base + bs]
    bu = [o for o in range(0, len(q) - 1, 2) if struct.unpack_from('<H', q, o)[0] >> 12 == 0xd and
          (((base + o) & ~3) + 4 + 4 * (struct.unpack_from('<H', q, o)[0] & 0xff)) - base in bslot]
    assert len(bu) == 1
    bf = bu[0]
    while struct.unpack_from('<H', q, bf)[0] != 0x2f86: bf -= 2
    be = bu[0]
    while struct.unpack_from('<H', q, be)[0] != 0x000b: be += 2
    be += 4
    # the function with its literal pool: to the next function's first push
    while struct.unpack_from('<H', q, be)[0] != 0x2f86: be += 2
    ne = e
    while u16(ne) != 0x2f86: ne += 2
    X, Y = q[bf:be], p[f - base:ne - base]
    print('\n== native_zero_tail_select against the base reader: base %08X, %d bytes with its pool; new %08X, %d bytes'
          % (base + bf, len(X), f, len(Y)))
    assert len(X) == len(Y)
    bc = [t for a, t in calls(f, users[0]) if isinstance(t, int) and t in scopes]
    other = []; reloc = 0; callw = 0
    for j in range(0, len(X), 4):
        wa, wb = struct.unpack_from('<I', X, j)[0], struct.unpack_from('<I', Y, j)[0]
        if wa == wb: continue
        if wb in bc and wa == scopes[wb]: callw += 1; continue
        if base <= wa < 0x8cf00000 and base <= wb < 0x8cf00000: reloc += 1; continue
        other.append('+%X %08X %08X' % (j, wa, wb))
    print('  differing words: the call literal (base: the proof; new: the scope) %d; relocated stage addresses %d; other %d %s'
          % (callw, reloc, len(other), other))
    for j in range(0, len(X), 4):
        wa, wb = struct.unpack_from('<I', X, j)[0], struct.unpack_from('<I', Y, j)[0]
        if wa != wb: print('    +%X %08X -> %08X (%+d)' % (j, wa, wb, wb - wa))
    print('SELECT EQUAL apart from its call literal and relocated words' if callw == 1 and not other else 'SELECT DIFFERS')
