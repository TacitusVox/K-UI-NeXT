# SPDX-License-Identifier: GPL-3.0-only
# S1 spec (docs/cdda-s1-zero-tail-cache-spec.md, 3 and 4): read the delivered CD music reader's linked stage, as the
# round 3 diagnosis's linked.py does: the KUIRUN1 payload (file offset 0x40) run at 8CDFE000. Our own module only.
#  1. The base, from the extent cache scope's own first literal (its P2 continuation = scope + 12 + 0x20000000).
#  2. The extent scope: offset, its eight literals, and the proof it calls.
#  3. native_zero_tail_select: the code that loads the "VERIFIED ZERO TAIL" line's address, and every
#     mov.l @(d,pc),Rn ... jsr @Rn call in that function, with the target.
#  4. The zero-tail proof (the target whose body tests 0xDEADDEAD) and its callee direct(): every store, every call,
#     every rts, the literal words it loads, and the frame.
# usage: python3 -I linked_read.py <reader.kui> <objdump>
import sys, struct, subprocess, tempfile, os, re
kui, objdump = sys.argv[1], sys.argv[2]
b = open(kui, 'rb').read(); assert b[:7] == b'KUIRUN1'; p = b[0x40:]
ops = (0x2f86,0x2f96,0x4f22,0xd019,0x402b,9,0xd118,0x6012,0x6803,0xd218,
       0x3020,0x8b09,0xd017,0x2102,9,9,9,9,9,9,9,9,0xd013,0x400b,9,0x6903,
       0xd00f,0x3800,0x8b11,0xd011,0xd111,0x00a3,0x7020,0x3012,0x8bfb,
       0xd010,0x208b,0xd109,0x2102,9,9,9,9,9,9,9,9,0x6093,0x4f26,0x69f6,0x68f6,0xb,9,9)
sc = struct.pack('<54H', *ops)
at = p.find(sc); assert at >= 0 and p.find(sc, at + 1) < 0
lit = struct.unpack_from('<8I', p, at + 108)
base = lit[0] - 0x20000000 - 12 - at
print('payload %d bytes; extent scope at payload +%X, %d bytes with its literals' % (len(p), at, 108 + 32))
print('base from the scope\'s P2 literal: %08X' % base)
A = lambda off: base + off
print('extent scope %08X: literals P2 %08X CCR %08X expected %X on %X proof %08X RAM %08X..%08X restore-or %X'
      % ((A(at),) + lit))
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
zt = [t for a, t in calls(f, users[0]) if isinstance(t, int) and
      any(u32(x) == 0xdeaddead for x in range(t, t + 0x400, 4))]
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
