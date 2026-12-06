# Study tool (data-word proof): for each source in scanner-sources.txt, the island the proof forms around it and
# its shape: what opens it, its two-byte constants, alignment and words. Prints offsets, counts and kinds only, never program bytes.
# usage: B2_CORPUS=... python3 -I shapes.py SCANNER_SOURCES_TXT
import sys, os, re, struct
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus
C = corpus.load()
def h(d, a): return struct.unpack_from('<H', d, a)[0]
def w32(d, a): return struct.unpack_from('<I', d, a)[0]
def ram(v):
    area = v & 0xe0000000; p = v & 0x1fffffff
    return area in (0, 0x80000000, 0xa0000000) and 0x0c010000 <= p < 0x0d000000
def transfer(op):
    if op == 0x000b: return 'rts'
    if op & 0xf000 == 0xa000: return 'bra'
    if op & 0xf0ff == 0x402b: return 'jmp'
    return None
def branchlike(op):
    return (op & 0xe000) == 0xa000 or (op & 0xff00) in (0x8900, 0x8b00, 0x8d00, 0x8f00) or op in (0x000b, 0x002b) or \
        (op & 0xf0ff) in (0x402b, 0x400b, 0x0023, 0x0003)
def target(op, at):
    if op & 0xe000 == 0xa000:
        d = op & 0xfff; d = d - 0x1000 if d & 0x800 else d; return at + 4 + 2 * d
    if op & 0xff00 in (0x8900, 0x8b00, 0x8d00, 0x8f00):
        d = op & 0xff; d = d - 0x100 if d & 0x80 else d; return at + 4 + 2 * d
    return None
def reads(d):
    r = {}
    for a in range(0, len(d) - 1, 2):
        op = h(d, a)
        if op & 0xf000 == 0xd000: r[((a + 4) & ~3) + 4 * (op & 255)] = r.get(((a + 4) & ~3) + 4 * (op & 255), 0) | 1
        elif op & 0xff00 == 0xc700: r[((a + 4) & ~3) + 4 * (op & 255)] = r.get(((a + 4) & ~3) + 4 * (op & 255), 0) | 4
        elif op & 0xf000 == 0x9000: r[a + 4 + 2 * (op & 255)] = r.get(a + 4 + 2 * (op & 255), 0) | 2
    return r
def island(d, r, at, mova=True):
    for t in range(at - 4, max(-1, at - 1025), -2):
        if transfer(h(d, t)) and not branchlike(h(d, t + 2)):
            pos = t + 4
            while r.get(pos, 0) & 2 and not r.get(pos, 0) & 5: pos += 2
            split = pos; pad = False
            if pos & 3 and h(d, pos) in (0, 9) and not r.get(pos, 0): pos += 2; pad = True
            if not pos & 3:
                while pos - t < 1024 and (r.get(pos, 0) & 1 or (mova and r.get(pos, 0) & 4)) and not r.get(pos + 2, 0) & 7: pos += 4
            if t + 4 <= at < pos: return t, split, pad, pos
    return None
def describe(d, r, at):
    i = island(d, r, at)
    if not i: return 'no island'
    t, split, pad, end = i
    words = list(range(split + (2 if pad else 0), end, 4))
    slot = h(d, t + 2)
    slotk = 'nop' if slot == 9 else 'pop' if (slot & 0xf0ff) == 0x60f6 else 'other'
    selfb = sum(1 for a in range(t + 4, end, 2) if (lambda x: x is not None and t + 2 <= x < end)(target(h(d, a), a)))
    scal = sum(1 for x in words if not ram(w32(d, x)))
    mv = sum(1 for x in words if r.get(x, 0) & 4 and not r.get(x, 0) & 1)
    return ('opened by %s (delay slot: %s) at %d; %d two-byte constants%s, %d words (%d not RAM addresses%s); '
            'source in word %d of %d; %d halfwords of its own data read as branches into it'
            % (transfer(h(d, t)), slotk, t, (split - t - 4) // 2, ', an alignment halfword' if pad else '', len(words), scal,
               ', %d read by MOVA only' % mv if mv else '', (at & ~3) - words[0] >> 2 if words and at >= words[0] else -1,
               len(words), selfb))
txt = open(sys.argv[1]).read().split('\n\n')[1:]
for blk in txt:
    ls = blk.strip().split('\n'); m = re.match(r'(.*?) \((.*) at (\d+), (\d+) bytes\)', ls[0]); name = m.group(1)
    g = [g for g in C.values() if g['group'] == 'B' and g['product'].replace(' ', '') in name.replace(' ', '') and g['title'].split()[0] in name][0]
    d = open(g['path'], 'rb').read(); r = reads(d)
    print('%s (%s at %s)' % (name, m.group(2), m.group(3)))
    for l in ls[1:]:
        src = int(re.match(r'window \d+: source (\d+)', l).group(1))
        print('  source %d: %s' % (src, describe(d, r, src)))
