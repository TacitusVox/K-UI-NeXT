# SPDX-License-Identifier: GPL-3.0-only
"""census.py SDO.BIN STARTUP_INFO.JSON SPEED_DEVILS: who asks the game's memory pool for blocks, what is left beside the
reader's block, and how big the disc's sound tables and picture files are. Prints addresses, counts and sizes only.
STARTUP_INFO.JSON is the disc's file list in the start-up bundle (the European disc, id 1221). SPEED_DEVILS is the folder
of the forerunner in the same bundle (Speed Devils US, id 1220). The US disc's file list has to lie beside SDO.BIN."""
import json, os, struct, sys
data = open(sys.argv[1], 'rb').read(); base = 0x8C010000
u16 = lambda o: struct.unpack_from('<H', data, o)[0]
u32 = lambda o: struct.unpack_from('<I', data, o)[0]


def calls(target):
    """JSR, or a tail call's JMP, through a register that the 64 instructions before it load with TARGET. A call in
    between ends the search, unless the register is one that a call keeps"""
    out = []
    for o in range(0, len(data) - 1, 2):
        op = u16(o)
        if op & 0xF0FF not in (0x400B, 0x402B): continue
        r = op >> 8 & 15
        for k in range(1, 65):
            p = o - 2 * k
            if p < 0: break
            q = u16(p)
            if q & 0xFF00 == 0xD000 | r << 8:
                a = (p + 4 & ~3) + 4 * (q & 255)
                if a + 4 <= len(data) and u32(a) == target: out.append(base + o)
                break
            if q == 0x000B or q & 0xF0FF == 0x402B or (q & 0xF0FF == 0x400B and r < 8): break
    return out


REQUEST, WRAPPER, SOUND, SOUND4, MALLOC, REALLOC = 0x8C010150, 0x8C064174, 0x8C0F00F4, 0x8C0F0134, 0x8C01015A, 0x8C0102FA
for name, target in (('the pool request', REQUEST), ('the allocate-and-clear wrapper', WRAPPER), ("the sound engine's block request", SOUND),
                     ("the sound engine's smaller request", SOUND4), ("the C library's request, on the same pool", MALLOC),
                     ("the C library's request for another size", REALLOC)):
    c = calls(target)
    print('%s %08X is called from %d places: %s' % (name, target, len(c), ' '.join('%08X' % x for x in c)))
POOL, READER = 0x8D000000 - 0x8C30A1A0, 290880
cost = lambda n: (n + 31 & ~31) + 32  # what a block takes from the pool: its size in steps of 32, and 32 more
channels = [0x66800, 8 << 20, 1 << 20]
KEPT = sum(map(cost, channels))
SMALL, OBJECT, RECORD, REGION = 12, 8668, 12, 131072  # made at boot, before the first channel: outputs/startup-blocks.txt
START = SMALL * cost(16) + cost(OBJECT) + cost(RECORD) + cost(REGION)
print('pool %d; the three channels %s = %d with their headers' % (POOL, channels, KEPT))
print("the program's own C and C++ blocks, made at boot and kept: %d small ones, %d, %d and %d bytes = %d with their headers" % (
    SMALL, OBJECT, RECORD, REGION, START))
for mode, work in (('1 and 2', 3077120), ('3', 1600000), ('5 and 7', 800000), ('4 and 6', 0)):
    left = POOL - KEPT - START - (cost(work) if work else 0)
    print('picture mode %-8s work area %8d; left %8d alone, %8d beside the reader (%d)' % (mode, work, left, left - READER, READER))
files = [(i['path'], i['bytes']) for i in json.load(open(sys.argv[2]))['inventory'] if not i.get('flags', 0) & 2]
key = lambda p: p.rsplit('/', 1)[-1].upper()
ends = lambda e: sorted((b for p, b in files if p.upper().endswith(e)), reverse=True)
dat = sorted((b for p, b in files if key(p).startswith('BNK_') and key(p).endswith('.DAT')), reverse=True)
osb, chb = ends('.OSB'), ends('.CHB')
print('sound tables BNK_*.DAT: %d files, the six biggest %s = %d, the four biggest %d; the menus use number 53, %d' % (
    len(dat), dat[:6], sum(dat[:6]), sum(dat[:4]), [b for p, b in files if key(p) == 'BNK_53.DAT'][0]))
print('sound tables by size, biggest first: %s' % ', '.join('%d of %d' % (dat.count(n), n) for n in sorted(set(dat), reverse=True)))
print('sound banks *.OSB: %d files, the biggest %d' % (len(osb), osb[0]))
print('picture files *.CHB: %d files, over 131,072 bytes %d, over 262,144 %d, over 524,288 %d, the biggest %d' % (
    len(chb), sum(b > 131072 for b in chb), sum(b > 262144 for b in chb), sum(b > 524288 for b in chb), chb[0]))
# What a picture costs in the pool while it is loaded. The loader's compressed form has a fixed size for each width; the
# plain form is width x height x 2. A file of N compressed pictures and nothing else is 8 + 26 N + their sizes.
VQ = {64: 3072, 128: 6144, 256: 18432, 512: 67584}
print('compressed pictures: %s bytes for a width of %s' % (', '.join('%d' % v for v in VQ.values()), ', '.join('%d' % k for k in VQ)))
left = POOL - KEPT - START - cost(3077120) - READER
# A race loads six sound tables (8C07C88C), and the sound engine asks for 4 bytes more than each table has (8C0F0134)
tables = lambda sizes: sum(cost(n + 4) for n in sizes)
common = max(set(dat), key=dat.count)
SIX = (('the six biggest', tables(dat[:6])), ('the four big ones and two of the commonest size, %d' % common, tables(dat[:4] + [common] * 2)),
       ('three big ones and the next three', tables(dat[:3] + dat[4:7])))
spare = lambda n: '%d to spare' % n if n >= 0 else '%d short' % -n
for name, small in (('33500 bytes of small blocks (Speed Devils at boot)', 33500), ('50048 (the most measured in a race load of Speed Devils)', 50048)):
    print('beside the reader in mode 1: %d, less %s: %d' % (left, name, left - small))
    for w, h, n in ((256, 256, 131072), (512, 256, 262144), (512, 512, 524288)):
        print('  a plain %d x %d picture, %d with its header: %s beside the reader, %s without it' % (
            w, h, cost(n), *('%d to spare' % (r - cost(n)) if r >= cost(n) else '%d short' % (cost(n) - r) for r in (left - small, left - small + READER))))
    for what, n in SIX: print('  six sound tables, %s, %d with their headers: %s beside the reader' % (what, n, spare(left - small - n)))
    for cut in (32768, 131072):  # option E: the 8 MB block, whose size only 8C063E1A reads (word 8C063EE0), asks for that much less
        print('  the 8 MB block %d smaller: a plain 512 x 256 picture %s, the six biggest tables %s' % (
            cut, spare(left - small + cut - cost(262144)), spare(left - small + cut - SIX[0][1])))
credits = [b for p, b in files if key(p) == 'CREDITS3.CHB'][0]
print('CREDITS3.CHB: %d bytes = 8 + 25 x 26 + 24 x %d + %d: %s' % (credits, VQ[512], VQ[256], credits == 8 + 25 * 26 + 24 * VQ[512] + VQ[256]))


def compressed_only(size):
    """a number of pictures, 1 to 100, that makes SIZE a file of compressed pictures only (all their sizes are multiples
    of 3,072), or 0. A size taken at random fits one time in fifteen"""
    return next((n for n in range(1, 101) if size - 8 - 26 * n >= 3072 * n and not (size - 8 - 26 * n) % 3072 and
                 (size - 8 - 26 * n) // 3072 <= 22 * n), 0)


rest = [(p, b) for p, b in files if p.upper().endswith('.CHB') and '/CARS/' not in p.upper() and '/TRACKS/' not in p.upper()]
print('picture files that are neither a car nor a track: %d; compressed pictures only, by their size: %d; the others: %s' % (
    len(rest), sum(compressed_only(b) > 0 for p, b in rest), ' '.join(sorted({'%s (%d)' % (key(p), b) for p, b in rest if not compressed_only(b)}))))
for name, part in (('a car', '/CARS/'), ('a track', '/TRACKS/')):
    c = [b for p, b in files if p.upper().endswith('.CHB') and part in p.upper()]
    print('picture files of %s: %d; big enough for a plain 512 x 256 picture (262,144 bytes): %d; the biggest %d' % (
        name, len(c), sum(b >= 262144 + 30 for b in c), max(c)))
# The forerunner, Speed Devils (US). Its loader at 8C015740 reads each picture into one buffer, whose size is the word at
# 8C0157E4, so no picture of that disc is bigger
OLD = sys.argv[3]
print('Speed Devils (US) loads each picture through one buffer of %d bytes' % struct.unpack_from('<I', open(OLD + '/1ST_READ.BIN', 'rb').read(), 0x8C0157E4 - base)[0])
folder = lambda p: p.upper().split('/')[-2]
now = {folder(p): b for p, b in files if key(p) == 'DAY.CHB'}
then = {folder(i['path']): i['bytes'] for i in json.load(open(OLD + '/startup-info.json'))['inventory'] if key(i['path']) == 'CHPDAY.BIN'}
both = set(now) & set(then)
print('tracks: %d, and %d of them are on the Speed Devils (US) disc by name; the day pictures of those take %d bytes here and %d there' % (
    len(now), len(both), sum(now[t] for t in both), sum(then[t] for t in both)))
# The files that the page's section 9.5 asks for: here, and on the US disc (its file list lies beside SDO.BIN)
ASK = ('SDO.BIN GINSU.INI TRACKSSOUND.BIN CARSSOUND.BIN HARCADE.CHB TEXBASE.CHB DAY.CHB ANIM.CHB YEL1.CHB YEL3.CHB YEL4.CHB '
       'YEL6.CHB VERT7.CHB VERT8.CHB YEL9.CHB YEL11.CHB YEL16.CHB YEL21.CHB').split()
us = {i['path']: i['bytes'] for i in json.load(open(os.path.join(os.path.dirname(sys.argv[1]), 'startup-info.json')))['inventory']}
ask = [(p, b) for p, b in files if key(p) in ASK]
print('the files to ask for: %d, %d bytes, of which ANIM.CHB %d; with another size on the US disc: %s' % (
    len(ask), sum(b for p, b in ask), sum(b for p, b in ask if key(p) == 'ANIM.CHB'), ' '.join(p for p, b in ask if us.get(p) != b)))
cars = {}
for p, b in files:
    if '/CARS/' in p.upper() and key(p).endswith('.CHB'): cars.setdefault(folder(p), set()).add(b)
big = {c for c, s in cars.items() if max(s) >= 262144 + 30}
print('cars: %d; with files big enough for a plain 512 x 256 picture: %d, one size for all colours of a car: %s, asked for: %d' % (
    len(cars), len(big), all(len(cars[c]) == 1 for c in big), len({folder(p) for p, b in ask if '/CARS/' in p.upper()} & big)))
# Why file sizes cannot say how full a race fills the 8 MB block (option E): five of the files that a race on a track
# reads, by their names for one direction and one time of day, and the model of one car. The tracks' names are folders
race = {}
for p, b in files:
    if '/TRACKS/' in p.upper() and key(p) in ('RTE.BIN', 'ANIMODEL.BIN', 'SH2DAY.BIN', 'TRAJA.BIN', 'TRAJC.BIN'):
        race[folder(p)] = race.get(folder(p), 0) + b
order, model = sorted(race, key=race.get, reverse=True), [b for p, b in files if '/CARS/' in p.upper() and key(p) == 'GRAPHIC.BIN']
print("five files of a race, beside the 8 MB block of 8388608: %s; the smallest %s; the model of each of %d cars: %d to %d" % (
    ', '.join('%s %d' % (t, race[t]) for t in order[:3]), '%s %d' % (order[-1], race[order[-1]]), len(model), min(model), max(model)))
print("a track's dusk and night files differ from its day file by %.1f percent at most" % (
    100 * max(abs(b - now[folder(p)]) / now[folder(p)] for p, b in files if key(p) in ('DUSK.CHB', 'NIGHT.CHB'))))
