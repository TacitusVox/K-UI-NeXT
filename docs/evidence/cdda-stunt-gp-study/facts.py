# SPDX-License-Identifier: GPL-3.0-only
# facts.py CORPUS: the numbers of the page that come straight from the disc's inventory and the program.
# Prints addresses, sizes, counts and hashes only, never program bytes.
import glob, hashlib, json, os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from edit import ROW, PORT
G = sys.argv[1] + '/games/1252-T22904D-50-STUNT-GP'
d = open(G + '/1ST_READ.BIN', 'rb').read(); B = 0x8c010000; END = B + len(d)
BSS, BSS_END, CODE_END = 0x8c22acc0, 0x8c23eec0, 0x8c0cc000
w = lambda a: struct.unpack_from('<H', d, a - B)[0]
l = lambda a: struct.unpack_from('<I', d, a - B)[0]
up = lambda v: (v + 31) & ~31
phys = lambda a: a & 0x1fffffff
direct = lambda a: a >> 29 in (0, 4, 5) and 0x0c000000 <= phys(a) < 0x0d000000
def head(t): print('\n== ' + t)

head('the disc')
j = json.load(open(G + '/startup-info.json'))
print('%s, %s, %s, region %s, %s %s' % (j['title'], j['product'], j['version'], j['region'], j['data_encoding'], j['descriptor_format']))
for f in ('1ST_READ.BIN', 'AUDIO64.DRV', 'IP.BIN'):
    b = open(G + '/' + f, 'rb').read(); i = [x for x in j['inventory'] if x['path'].upper().endswith(f)]
    print('%-13s %9d bytes, CRC-32 %08X, SHA-256 %s%s' % (f, len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest(), ', sector %d' % i[0]['lba'] if i else ''))
data = [t['number'] for t in j['tracks'] if t['control'] == 4]; aud = [t['number'] for t in j['tracks'] if t['control'] != 4]
print('tracks %d: data %s, audio %s' % (len(j['tracks']), data, aud))
inv = sorted(j['inventory'], key=lambda x: -x['bytes']); files = [x for x in inv if not x['flags'] & 2]
print('files %d, folders %d; the largest: %s' % (len(files), len(inv) - len(files), ', '.join('%s %d' % (x['path'], x['bytes']) for x in files[:6])))
ext = {}
for x in files: k = os.path.splitext(x['path'])[1].upper() or 'no ending'; ext[k] = ext.get(k, 0) + 1
print('kinds: ' + ', '.join('%s %d' % (k, n) for k, n in sorted(ext.items(), key=lambda x: -x[1])))
same = [os.path.basename(os.path.dirname(p)) for p in glob.glob(sys.argv[1] + '/games/*/*') if os.path.isfile(p) and os.path.getsize(p) == len(d)]
print('files of %d bytes among the owner\'s 426 programs: %s' % (len(d), same))

head('where everything lies')
print('program file %08X..%08X; memory the start-up zeroes %08X..%08X (its end word is at 8C0D500C: %08X)' % (B, END, BSS, BSS_END, l(0x8c0d500c)))
print('bytes of the file after that end: %d' % (END - BSS_END))
begin = up(BSS_END) + 32; size = 0x8d000000 - begin
print('the pool the game asks for: %08X, %d bytes; %d bytes of the file lie in it' % (begin, size, END - begin))

head('every way into %08X..%08X from the rest of the program' % (BSS_END, END))
inside = lambda a: phys(BSS_END) <= phys(a) < phys(END)
for off in range(len(d) - 3):
    v = struct.unpack_from('<I', d, off)[0]
    if direct(v) and inside(v) and not inside(B + off): print('a word at %08X names %08X' % (B + off, v))
n = 0
for a in range(B, END - 1, 2):
    x = w(a); t = None
    if x >> 12 in (0xa, 0xb): t = a + 4 + 2 * ((x & 0xfff) - (0x1000 if x & 0x800 else 0))
    elif x >> 8 in (0x89, 0x8b, 0x8d, 0x8f): t = a + 4 + 2 * ((x & 255) - (256 if x & 128 else 0))
    elif x >> 12 == 0xd or x >> 8 == 0xc7: t = ((a + 4) & ~3) + 4 * (x & 255)
    elif x >> 12 == 9: t = a + 4 + 2 * (x & 255)
    if t and inside(t) and not inside(a): n += 1; print('branch or load at %08X into %08X' % (a, t))
print('branches and loads that reach into it: %d' % n)
far = {'with its distance in a literal': 0, 'without': 0}; hits = 0; odd = 0
# every word that a PC-relative load in the code fetches: a branch this far needs a 32-bit distance, and code gets one no other way
fetched = {l(t) for t in (((a + 4) & ~3) + 4 * (w(a) & 255) for a in range(B, CODE_END, 2) if w(a) >> 12 == 0xd) if t + 4 <= END}
for a in range(B, CODE_END, 2):
    x = w(a)
    if x & 0xf0ff not in (0x0003, 0x0023): continue
    r = (x >> 8) & 15; got = None
    for q in range(a - 2, max(B, a - 50), -2):
        o = w(q)
        if (o >> 8) & 15 != r: continue
        if o >> 12 == 0xd: t = ((q + 4) & ~3) + 4 * (o & 255); got = l(t) if t + 4 <= END else None; break
        if o >> 12 == 9: got = w(q + 4 + 2 * (o & 255)); got -= 0x10000 if got & 0x8000 else 0; break
        if o >> 12 == 0xe: got = ((o & 255) ^ 128) - 128; break
    far['with its distance in a literal' if got is not None else 'without'] += 1
    if got is None: odd += any(((t - a - 4) & 0xffffffff) in fetched for t in range(BSS_END, END, 2))
    if got is not None and inside((a + 4 + got) & 0xffffffff): hits += 1
print('computed branches (BSRF, BRAF): %s; into it: %d' % (', '.join('%d %s' % (v, k) for k, v in far.items()), hits))
print('of those without, the ones for which any literal of the program holds a distance that would land in it: %d' % odd)

def loads(cell):
    return ['%08X' % a for a in range(max(B, cell - 1024), cell, 2) if w(a) >> 12 == 0xd and ((a + 4) & ~3) + 4 * (w(a) & 255) == cell]
head('the two rows')
for off, old, new in ROW + PORT: print('file %06X, memory %08X: expected %04X (%s), new %04X' % (off, B + off, old, 'there' if w(B + off) == old else 'NOT THERE', new))
for cell in (0x8c03c7e8, 0x8c23f0bc, 0x8c03eb04, 0x8c03eb08): print('literal %08X = %08X, loaded at %s' % (cell, l(cell), ' '.join(loads(cell))))
for v in (0x8c0d500c, 0x8c19e64c, 0x8c19862c): print('words of the program that hold %08X: %s' % (v, ' '.join('%08X' % (B + o) for o in range(0, len(d) - 3, 4) if struct.unpack_from('<I', d, o)[0] == v)))

head('the controller buffers')
rx, tx, after, told = 0x8c19862c, 0x8c19e64c, 0x8c1a466c, l(0x8c0ba5b8)
print('receive %08X, send %08X, next variable %08X: %d and %d bytes; the library is told %d for each' % (rx, tx, after, tx - rx, after - tx, told))
print('the library uses receive %08X..%08X and send %08X..%08X: they overlap by %d bytes' % (up(rx), up(rx) + 0xc000, up(tx), up(tx) + 0x6000, up(rx) + 0xc000 - up(tx)))
print('bytes that are not zero in the file at %08X..%08X: %d' % (rx, after, sum(1 for x in d[rx - B:after - B] if x)))
new = 0x8c23f400
print('with the row: send %08X..%08X, past the file by %d bytes; receive ends %d bytes before %08X' % (new, new + 0x6000, new - END, after - up(rx) - 0xc000, after))

head('the pool with the row')
nb = 0x8c245420 + 32; ns = 0x8d000000 - nb
print('starts %08X, %d bytes: %d fewer; %d bytes after the send buffer' % (nb, ns, size - ns, nb - new - 0x6000))
lease = 0x47000 + 32; blocks = 0x200020 + 942080 + 73896 + 18600; worst = 7257264
print("the reader's memory %d bytes, then %d are left" % (lease, ns - lease))
print("the game's standing blocks %d (8C05AC50, 8C049F48, 8C04E3E8, 8C0342AC); the largest load, P_CATAL.WAD, %d more; %d left before the menu's models" % (blocks, worst, ns - lease - blocks - worst))
top = lambda start, end: max((x['bytes'], x['path'].split('/')[-1]) for x in files if x['path'].split('/')[-1].startswith(start) and x['path'].endswith(end))
part = [top('TRACK', '.PMD'), top('LEVEL', '.WAD'), top('OVERLAY', '.WAD'), top('MISC', '.WAD'), top('CAR', '.WAD')]
race = blocks + sum(b for b, _ in part) + 5 * part[4][0] + part[1][0]
print('a race, if %s and six of the largest car archives %s all stayed in main memory, and the level twice while it loads: %d with the standing blocks, %d left' % (
    ', '.join(n for _, n in part[:4]), part[4][1], race, ns - lease - race))

head('the port picker 8C060518')
print('count, the row\'s halfword at 8C060538: %04X; table 8C1EA558, 64 entries of 16 bytes; next-port cell 8C0AB9B4' % w(0x8c060538))
t = 0x8c0ab9d4; print('music numbers to CD tracks (8C0AB9D4): %s' % ' '.join(str(l(t + 4 * i) if l(t + 4 * i) < 100 else '-') for i in range(26)))
