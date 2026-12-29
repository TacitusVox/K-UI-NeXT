# SPDX-License-Identifier: GPL-3.0-only
# second_read.py PROGRAM: what the second reader looked at in the program that the page did not have: the stack, the ways out,
# what happens when memory runs short, second starts, and the library's limit on controller transfers.
# Two of the answers come from running the game's own functions in the repository's small SH-4 interpreter (tests/sh4_mini.py).
# Prints addresses, counts and answers only, never program bytes. usage: python3 -I -B second_read.py PROGRAM
import itertools, json, os, struct, subprocess, sys, tempfile
H = os.path.dirname(os.path.abspath(__file__)); E = os.path.dirname(H)
sys.path.insert(0, os.path.join(E, '..', '..', 'tests'))
from sh4_mini import Machine
d = open(sys.argv[1], 'rb').read(); B = 0x8c010000; END = B + len(d); CODE_END = 0x8c0cc000
w = lambda a: struct.unpack_from('<H', d, a - B)[0]
l = lambda a: struct.unpack_from('<I', d, a - B)[0]
heads = []
def head(t): print(('\n' if heads else '') + '== ' + t); heads.append(t)
def lit(a):                       # what the PC-relative load at a fetches
    assert w(a) >> 12 == 0xd, hex(a)
    return l(((a + 4) & ~3) + 4 * (w(a) & 255))
def users(t):                     # every load of t's address and every near branch to t, in the code
    out = []
    for a in range(B, CODE_END, 2):
        x = w(a)
        if x >> 12 == 0xd and ((a + 4) & ~3) + 4 * (x & 255) + 4 <= END and lit(a) == t: out.append(a)
        elif x >> 12 in (0xa, 0xb) and a + 4 + 2 * ((x & 0xfff) - (0x1000 if x & 0x800 else 0)) == t: out.append(a)
    return ' '.join('%08X' % a for a in out) or 'none'

head('the stack')
top, low = lit(0x8c0b1268), lit(0x8c0b126c)
print('the start code sets it at %08X and marks it from %08X up: %d bytes' % (top, low, top - low))
with tempfile.TemporaryDirectory() as t:
    subprocess.run([sys.executable, '-I', '-B', E + '/cdda-viva-stack-study-2026-12-19/whole.py', sys.argv[1], t], check=True, stdout=subprocess.DEVNULL)
    g = json.load(open(t + '/graph.json'))
sys.setrecursionlimit(20000); memo = {}; walking = set()
def deepest(f):
    if f in memo: return memo[f]
    v = g.get(f)
    if v is None or f in walking: return 0, (f,)
    walking.add(f); best = (-v['min_off'], (f,))
    for c in v['calls'] + v['tails']:
        n, path = deepest(c[-1])
        if n - c[1] > best[0]: best = (n - c[1], (f,) + path)
    walking.discard(f); memo[f] = best; return best
n, path = deepest('%08x' % B); seen = set(); todo = ['%08x' % B]
while todo:
    f = todo.pop()
    if f not in seen and f in g: seen.add(f); todo += [c[-1] for c in g[f]['calls'] + g[f]['tails']]
print('deepest way down by direct calls: %d bytes, to %08X; it ends in %s' % (n, top - n, ' > '.join(p.upper() for p in path[-3:])))
print('from there down to the end of the reader\'s low part (8C008000): %d bytes' % (top - n - 0x8c008000))
print('the largest single frames: %s' % ', '.join('%d' % x for x in sorted((-v['min_off'] for f, v in g.items() if v['clean'] and f in seen), reverse=True)[:5]))
print('calls through a register that were not followed: %d' % sum(len(g[f]['icalls']) + len(g[f]['ijumps']) for f in seen))

LEAVE = 0x8c03c878
head('the ways out')
print('the function that leaves the game, %08X, is used at %s' % (LEAVE, users(LEAVE)))
CHECK, MODE, SCREEN = 0x8c05e990, 0x8c1d33e4, 0x8c2173d4   # MODE: 1 a race, 2 the menus
print('the button check %08X is used at %s' % (CHECK, users(CHECK)))
STUBS = (0x8c053ee6, 0x8c04f800, 0x8c06bc04, LEAVE, 0x8c084540)   # the last one prints debug text
SLOT, NAME = (12, 10, 9, 4, 11), 'XYAB'                             # the check's five entries in the first button table
slot = lambda k: d[0x8c099294 - B + SLOT[k]]                         # 8C03E34E fills slots 0-3 while held, 4 when Start is let go
def run(pressed, mode, screen):
    m = Machine(); image = bytearray(d)
    for s in STUBS: image[s - B:s - B + 4] = b'\x0b\x00\x09\x00'          # return at once
    m.map(B, image + bytes(0x8c300000 - END)); m.map(0x8cf00000, bytes(0x1000))
    pad = 0x8c1e95d0; at = pad + 44 + 60
    m.write(pad, 1, 4); m.write(MODE, mode, 4)                            # one controller
    for k, on in enumerate(pressed): m.write(at + slot(k), on, 1)
    m.write(0x8c09fd78, 0, 4); m.write(SCREEN, 0x8cf00100, 4); m.write(0x8cf00104, screen, 4)
    m.r[15] = 0x8cf00f00; m.pr = m.RETURN; m.pc = CHECK; went = []
    while m.pc != m.RETURN:
        if m.pc in STUBS[:4]: went.append(m.pc)
        m.step()
    return went
ways = [p for p in itertools.product((0, 1), repeat=5) if run(p, 1, 1) or run(p, 2, 1)]
print('it looks at five buttons, %s; of the 32 ways to press them it acts on %d: %s' % (
    ' '.join(sorted((NAME + 'S')[slot(k)].replace('S', 'Start') for k in range(5))), len(ways), 'all five' if ways == [(1,) * 5] else ways))
for name, mode, screen in (('in a race', 1, 1), ('in the menus, first screen', 2, 1), ('in the menus, another screen', 2, 2)):
    went = run((1,) * 5, mode, screen)
    print('  %-32s %s' % (name + ':', 'LEAVES THE GAME' if LEAVE in went else 'back to the first screen, by ' + ' '.join('%08X' % a for a in went)))

head('if memory runs short')
def tested(a):                    # is the answer in R0 tested in the first instructions after the call at a?
    return any(w(q) in (0x2008, 0x8800) for q in range(a + 4, a + 12, 2))
for name, a in (('the file loader\'s own buffer', 0x8c03ccb6), ('the archive that stays in memory', 0x8c03cf58), ('the wrapper 8C04A500', 0x8c04a52c)):
    print('%-34s request at %08X, answer %s' % (name, a, 'tested' if tested(a) else 'NOT tested'))
stops = lit(0x8c03ccc0), lit(0x8c03ccf4)
print('no buffer: %08X; %d failed reads in a row: %08X' % (stops[0], w(0x8c03ccde) & 255, stops[1]))
def steps(f):                     # instructions from f to the way out
    m = Machine(); m.map(B, d); m.r[15] = 0x8cf00f00; m.pc = f
    for n in range(1, 9):
        m.step()
        if m.pc == LEAVE: return n
print('both go straight to the way out, %08X, in %s instructions: nothing is shown' % (LEAVE, ' and '.join(str(steps(f)) for f in stops)))

head('second starts')
for name, a in (('the pool', 0x8c0b428c), ('the hardware', 0x8c03c70e), ('the controllers', 0x8c03ea3c), ('the sound', 0x8c0609ac), ('the one-time set-up around it', 0x8c04fc50), ('the controllers\' stop', 0x8c03e9d6)):
    print('%-30s %08X, used at %s' % (name, a, users(a)))
def controllers(done):            # does the start-up reach the library when its flag says so?
    m = Machine(); image = bytearray(d); image[0x8c084540 - B:0x8c084540 - B + 4] = b'\x0b\x00\x09\x00'
    m.map(B, image + bytes(0x8c300000 - END)); m.map(0x8cf00000, bytes(0x1000))
    m.write(lit(0x8c03ea3c), done, 4); m.r[15] = 0x8cf00f00; m.pr = m.RETURN; m.pc = 0x8c03ea3c
    while m.pc not in (m.RETURN, 0x8c0b3704): m.step()
    return 'starts them' if m.pc != m.RETURN else 'returns at once'
print('the controllers\' start, flag %08X clear: %s; set: %s' % (lit(0x8c03ea3c), controllers(0), controllers(1)))

head('the memory that a controller transfer may use')
keys = [a for a in range(B, END - 3, 4) if l(a) >> 16 == 0x6155 and l(a) & 0x7f >= l(a) >> 8 & 0x7f]
print('the library opens it with a fixed number, at %s: %s' % (' '.join('%08X' % a for a in keys),
    ' '.join(sorted({'%08X..%08X' % (0x08000000 + ((l(a) >> 8 & 0x7f) << 20), 0x08000000 + ((l(a) & 0x7f) + 1 << 20)) for a in keys}))))
