# SPDX-License-Identifier: GPL-3.0-only
"""Writes heap_run.c's scripts for the three Speed Devils programs and prints what the game's own routines got.
usage: B2_CORPUS=DIR python3 -I -B heap_run.py TOOL SCRATCH [boot|cycles|pictures|pages|recorder|fonts|storm|pal60|sixty ...] > heap_run.txt
TOOL is heap_run.c built with `cc -O2 -w`. SCRATCH takes the scripts. Four setups for each program: no reader, the
reader's lease alone, the lease with the rows of 5b, the lease with the rows of rows.py."""
import json, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rows as R

LEASE = 0x47000
# the same routine in each program. init, alloc, free, cur: the SDK heap. ch, chf, chs, piece: the game's memory blocks
# (ask, give back, make current, hand out). me, mb, m1, m2, mf, mb2: the menu engine's start, its blocks, their two
# callbacks, its end. rest: see the script lines below.
A = {
 'us': dict(init=0x8C0E15C4, alloc=0x8C0E1672, free=0x8C0E1724, cur=0x8C3026F4, memset=0x8C0B0D10, memcpy=0x8C0B10D4, err=0x8C050B44,
            ch=0x8C01E0C0, chf=0x8C01E4C0, chs=0x8C01E208, me=0x8C0A8120, mb=0x8C0B4200, m1=0x8C07BD80, m2=0x8C07BD54, mf=0x8C0A8168, mb2=0x8C0B4276,
            end=0x8C1152F8, snd=0x8C045B80, s1=0x8C0C87AC, s2=0x8C0AD7C0, sfi=0x8C0173A0, gi=0x8C0DEFF0, gd=0x8C0DF89E, tab=0x8C05B140, tab2=0x8C05B160,
            stat=0x8C0DF5C4, read=0x8C0DF2A4, up=0x8C0D98BA, proc=0x8C0DADE0, room=0x8C0D9D40, surf=0x8C0D966C, busy=0x8C0D7A40),
 'pal': dict(init=0x8C0E1A10, alloc=0x8C0E1ABE, free=0x8C0E1B70, cur=0x8C302914, memset=0x8C0B2C70, memcpy=0x8C0B3034, err=0x8C050CA4,
            ch=0x8C01E260, chf=0x8C01E660, chs=0x8C01E3A8, me=0x8C0A8320, mb=0x8C0B6160, m1=0x8C07BEE0, m2=0x8C07BEB4, mf=0x8C0A8368, mb2=0x8C0B61D6,
            end=0x8C11550C, snd=0x8C045CE0, s1=0x8C0C89AC, s2=0x8C0AF720, sfi=0x8C0173A0, gi=0x8C0DF1F0, gd=0x8C0DFA9E, tab=0x8C05B2A0, tab2=0x8C05B2C0,
            stat=0x8C0DF7C4, read=0x8C0DF4A4, up=0x8C0D9ABA, proc=0x8C0DAFE0, room=0x8C0D9F40, surf=0x8C0D986C, busy=0x8C0D7C40),
 'jp': dict(init=0x8C0E1644, alloc=0x8C0E16F2, free=0x8C0E17A4, cur=0x8C3027B4, memset=0x8C0B0C30, memcpy=0x8C0B0FF4, err=0x8C050544,
            ch=0x8C01E0A0, chf=0x8C01E4A0, chs=0x8C01E1E8, me=0x8C0A8040, mb=0x8C0B4120, m1=0x8C07B760, m2=0x8C07B734, mf=0x8C0A8088, mb2=0x8C0B4196,
            end=0x8C115378, snd=0x8C045580, s1=0x8C0C86CC, s2=0x8C0AD6E0, sfi=0x8C0173A0, gi=0x8C0DF070, gd=0x8C0DF91E, tab=0x8C05AC20, tab2=0x8C05AC40,
            stat=0x8C0DF644, read=0x8C0DF324, up=0x8C0D993A, proc=0x8C0DAE60, room=0x8C0D9DC0, surf=0x8C0D96EC, busy=0x8C0D7AC0)}
LOADER_A, LOADER_B, CACHE_WB = 0x8C015740, 0x8C015BB0, 0x8C01017C  # the same address in all three
RACE_WORK = 0x2EF400  # the race's work area, as the game asks for it; the menus' is 0xC3520
# the menu engine's page loader; the four routines around its file read; its table of the four page files
PAGES = {'us': (0x8C0B2C00, 0x8C0B1F68, 0x8C01CED2, 0x8C01CF36, 0x8C0B2F82, 0x8C0B0EF0, 0x8C256510),
         'pal': (0x8C0B4B60, 0x8C0B3EC8, 0x8C01CED2, 0x8C01CF36, 0x8C0B4EE2, 0x8C0B2E50, 0x8C256730),
         'jp': (0x8C0B2B20, 0x8C0B1E88, 0x8C01CEF2, 0x8C01CF56, 0x8C0B2EA2, 0x8C0B0E10, 0x8C2565D4)}
# the menu engine's font pictures: first slot, find a slot, let all go, release a picture. 11 slots of 51,128 bytes
FONTS = {'us': (0x8C26AAB0, 0x8C0BB588, 0x8C0BB7E0, 0x8C0D9CE8), 'pal': (0x8C26ACD0, 0x8C0ACCA8, 0x8C0ACF00, 0x8C0D9EE8), 'jp': (0x8C26AB74, 0x8C0BB4A8, 0x8C0BB700, 0x8C0D9D68)}
# the game's boot routine, its call for block 0, the mode change it makes before that, the work area's routine, the system start
BOOT = {'us': (0x8C01DD60, 0x8C01DD8C, 0x8C01D8E0, 0x8C08B474, 0x8C01D6E0), 'pal': (0x8C01DE6A, 0x8C01DE98, 0x8C01D8E0, 0x8C08B674, 0x8C01D6E0),
        'jp': (0x8C01DD40, 0x8C01DD6C, 0x8C01D8C0, 0x8C08B574, 0x8C01D6E0)}
FIVEB = {'us': [(0xE198, 0x6800, 0x6000), (0xE19E, 0x90, 0x8C)], 'pal': [(0xE33E, 0x90, 0x8C)], 'jp': [(0xE178, 0x6800, 0x6000), (0xE17E, 0x90, 0x8C)]}


def new_rows(k):
    return [(a - R.BASE, e, n) for _, a, e, n, _ in R.rows(k)]


SETUPS = (('no reader', 0, lambda k: []), ("the lease, the program as it is", 1, lambda k: []),
          ('the lease, the rows of 5b', 1, lambda k: FIVEB[k]), ('the lease, the new rows', 1, new_rows))


def lit(g, site):
    """the longword a pc-relative load at SITE reads"""
    w = g.h(site)
    assert w >> 12 == 0xD, '%08x is not such a load' % site
    return g.w((site & ~3) + 4 + (w & 255) * 4)


class Script:
    def __init__(self, k, lease, pokes):
        self.k, self.a, self.g = k, A[k], R.Prog(k)
        self.fixed = any(off == 0x575C for off, _, _ in pokes)  # the picture buffer is not a request any more
        a = self.a
        self.cells = dict(state=lit(self.g, 0x8C01752A), sets=lit(self.g, a['tab2'] + 0x14), table=a['ch'] + 0x12)
        self.L = ['heap %x %x %x %x' % (a['init'], a['alloc'], a['free'], a['cur']), 'hook memset %x' % a['memset'], 'hook memcpy %x' % a['memcpy'],
                  'hook stat %x' % a['stat'], 'hook read %x' % a['read'], 'hook upload %x' % a['up'], 'hook room %x' % a['room'], 'quiet 1']
        # answered at once, because the hardware is not there. err: the game's error routine, empty in the three programs.
        # s1: the load of the sound driver, and s2: the console's stereo setting. Both ask the pool for memory (33 and 16 KB)
        # and give all of it back before they return. gi, gd: the disc library's list of a folder. proc, surf, busy: the
        # picture library's drawing set-up, a new picture, and "is the last transfer over?". CACHE_WB: the cache write-back
        for x, v in ((a['err'], 0), (a['s1'], 3), (a['s2'], 1), (a['gi'], 1), (a['gd'], 0), (a['proc'], 0), (a['surf'], 0), (a['busy'], 0), (CACHE_WB, 0)):
            self.L.append('stub %x %x' % (x, v))
        self.L += ['poke %x %x %x' % p for p in pokes]
        self.boot(lease)

    def add(self, *lines):
        self.L.extend(lines)

    def call(self, name, *args):
        self.add('call %x %s' % (self.a.get(name, name) if isinstance(name, str) else name, ' '.join('%x' % x for x in args)))

    def boot(self, lease):
        end = self.g.w(self.a['end'])
        base = ((end | 0x80000000) & 0xFFFFFFE0) + 0x20
        self.call('init', base, 0x8D000000 - base)
        if lease:
            self.add('lease %x' % LEASE)
        self.call('ch', 0)
        self.call('chs', 0)
        self.call('sfi')
        self.call('tab')
        self.call('snd')
        for name, size in (('work', 0xC3520), ('logo', 0x100000), ('logo', 0x100000)):
            self.add('take %s %x' % (name, size))
            if name == 'logo':
                self.add('give logo')
        self.add('give work', 'take film 180000', 'give film', 'take work c3520', 'take logo 100000', 'give logo')

    def menus(self, tag):
        self.call('me', 0xA)
        self.call('mb', self.a['m1'], self.a['m2'])
        self.add('take bank 34', 'take dat 1954', 'take osb d3e80', 'give osb', 'take bankobj 40')
        for c in range(3, 9):
            self.call('ch', c)
        self.add('left ' + tag)

    def menus_end(self):
        self.call('mb2')
        self.add('give bankobj', 'give dat', 'give bank')
        self.call('mf')
        for c in range(3, 9):
            self.call('chf', c)

    def race(self, tag):
        self.add('give work', 'take work %x' % RACE_WORK)
        self.call('ch', 1)
        # the race's small blocks, 22,944 bytes with their headers: more than the 8 to 16.5 KB of docs/cdda-speed-devils-fix-study.md, Q1
        self.add('take d1 1000', 'take d2 1000', 'take d3 1100', 'take d4 1100', 'take d5 1700')
        if not self.fixed:
            self.add('try 20000')
        self.add('left ' + tag, 'give d1', 'give d2', 'give d3', 'give d4', 'give d5', 'give work', 'take work c3520')
        self.call('chf', 1)

    def pictures(self):
        """an authored picture file of three pages through the game's own loader A, then the same pictures again through loader B"""
        self.call('chs', 3)
        self.call('tab2')
        self.add('file new', 'file str KUISET', 'file half ffff', 'file word 3', 'file word 0')
        for name, x1, y1, flags, size, skip in (('page', 0xFF, 0xFF, 0x1001, 0x20000, 0), ('packed', 0xFF, 0xFF, 0x40001801, 0x480C, 0xC), ('own', 0x7F, 0x3F, 0x40001001, 0x4000, 0)):
            self.add('file word 1', 'file rec %s %x %x %x' % (name, x1, y1, flags), 'file pix %x %x' % (size, skip))
        self.add('file word 0', 'say   loader A (%08x): a picture file of three pages' % LOADER_A, 'open %x' % self.cells['state'])
        self.call(LOADER_A, 1, 0)
        self.add('say   loader B (%08x): the same pictures again, as for another skin' % LOADER_B, 'open %x' % self.cells['state'])
        self.call(LOADER_B, 0, self.cells['sets'])

    def run(self, tool, scratch):
        p = os.path.join(scratch, 'script.txt')
        open(p, 'w').write('\n'.join(self.L) + '\n')
        o = subprocess.run([tool, R.path(self.k), p], capture_output=True, text=True)
        assert o.returncode == 0, o.stdout[-2000:] + o.stderr
        return o.stdout


def boot(k, tool, scratch):
    """the game's own boot routine up to its call for block 0, then the reader's lease, then that call. The hardware routines
    are left out; none of them can reach the pool's request routine (followed as reach.py does)"""
    from reach import Flow
    a, F, (start, site, mode, work, system) = A[k], Flow(k), BOOT[k]
    left_out = sorted((F.edges(start)[0] & {lit(F.g, x) for x in range(start, site, 2) if F.g.h(x) >> 12 == 0xD} | F.edges(system)[0] | F.edges(mode)[0])
                      - {a['init'], a['free'], a['ch'], mode, system, work, lit(F.g, site - 8)})
    print('-- %s: the routines left out of this run: %d, of them able to reach the pool\'s request routine: %d; that routine is reached from the mode change only through the work area\'s: %s'
          % (k, len(left_out), sum(a['alloc'] in F.reach([t]) for t in left_out), a['alloc'] not in F.reach([mode], {work})))
    for name, f in (('the program as it is', lambda k: []), ('the new rows', new_rows)):
        table = lit(F.g, a['ch'] + 0x12)
        s = ['heap %x %x %x %x' % (a['init'], a['alloc'], a['free'], a['cur']), 'hook memset %x' % a['memset'], 'stub %x 0' % work, 'stub %x 0' % a['s1']]
        s += ['stub %x 0' % t for t in left_out if t != a['s1']] + ['poke %x %x %x' % p for p in f(k)]
        s += ['say   ' + name, 'upto %x %x' % (start, site), 'hits calls_of_the_work_area\'s_routine_before_block_0 %x' % work, 'left the pool when block 0 is asked for, without the lease',
              'lease %x' % LEASE, 'left with the lease', 'call %x 0' % a['ch'], 'show block_0_begins_at %x' % table, 'show its_size %x' % (table + 8)]
        p = os.path.join(scratch, 'script.txt')
        open(p, 'w').write('\n'.join(s) + '\n')
        o = subprocess.run([tool, R.path(k), p], capture_output=True, text=True)
        assert o.returncode == 0, o.stdout[-2000:] + o.stderr
        print(o.stdout, end='')


def cycles(k, tool, scratch):
    for name, lease, f in SETUPS:
        s = Script(k, lease, f(k))
        s.menus('the menus, first visit')
        for i in (1, 2, 3):
            s.menus_end()
            s.race('race %d, all blocks taken' % i)
            s.menus('the menus after race %d' % i)
        print('-- %s: %s' % (k, name))
        print(s.run(tool, scratch), end='')


def pictures(k, tool, scratch):
    for name, lease, f in SETUPS:
        s = Script(k, lease, f(k))
        s.menus('the menus, before the pictures')
        table = lit(s.g, s.a['ch'] + 0x12)
        s.add('show boot_block_begins_at %x' % table, 'show boot_block_bytes %x' % (table + 8), 'show boot_block_handed_out %x' % (table + 12))
        if s.fixed:
            s.add('fill %x 20000 ee' % R.BUF)  # the rows drop the clearing: whatever was there must not matter
        s.pictures()
        s.add('left the menus, after the pictures')
        print('-- %s: %s' % (k, name))
        print(s.run(tool, scratch), end='')


def recorder(k, tool, scratch):
    p = R.P[k]
    g = R.Prog(k)
    rec, gho = p['rec'], p['gho']
    mode, cars = lit(g, rec + 0x26), lit(g, rec + 0x30)
    recbase, ghobase = lit(g, rec + 0x2C), next(lit(g, a) for a in range(gho, gho + 0x40, 2) if g.h(a) >> 8 == 0xDE)
    table = lit(g, A[k]['ch'] + 0x12)
    for name, lease, f in (SETUPS[0], SETUPS[3]):
        s = Script(k, lease, f(k))
        s.add('give work', 'take work %x' % RACE_WORK)
        s.call('ch', 1)
        s.call('chs', 1)
        print('-- %s: %s' % (k, name))
        for what, m, n in (('every mode but 1, 5 cars', 0, 5), ('mode 1, one car and a ghost', 1, 1)):
            s.add('say   ' + what, 'set %x %x' % (mode, m), 'setb %x %x' % (cars, n), 'show channel_1_used_before %x' % (table + 0x10 + 0xC))
            if m == 1:
                s.call(gho)
                s.add('show ghost %x' % (ghobase + 0x220))
            s.call(rec)
            s.add('show recorder %x' % (recbase + 0x220), 'show channel_1_used_after %x' % (table + 0x10 + 0xC))
        print(s.run(tool, scratch), end='')


def page_files(k):
    """the sizes of the four page files of each language, from the disc's file list"""
    d = {}
    for f in json.load(open(os.path.join(os.path.dirname(R.path(k)), 'startup-info.json')))['inventory']:
        m = re.fullmatch(r'DATABINDC/MENUS(\w+)/BLOC([0-3])\.BGF', f['path'])
        if m:
            d.setdefault(m.group(1), {})[int(m.group(2))] = f['bytes']
    return d


def pages(k, tool, scratch):
    """the menu engine's own page loader in the smaller block. File 2 stays; one of 0, 1 and 3 is beside it"""
    f, order = PAGES[k], [2, 0, 1, 0, 3, 1, 3, 0, 3, 2, 1, 0, 1, 3]

    def loads(sz, block):
        rows_ = [(o, e, n) for o, e, n in new_rows(k) if o not in (R.P[k]['big'] - R.BASE, R.P[k]['big'] + 2 - R.BASE)]
        s = Script(k, 1, rows_ + [(R.P[k]['big'] - R.BASE, 0x8D80, block & 0xFFFF), (R.P[k]['big'] + 2 - R.BASE, 0x5B, block >> 16)])
        s.call('me', 0xA)
        s.call('mb', s.a['m1'], s.a['m2'])
        # a delay loop, the opening of the page's file, its read, its close, and the making of its name
        s.add(*['stub %x %x' % x for x in ((f[1], 0), (f[2], 0x8C008000), (f[3], 0), (f[4], 0), (f[5], 0))])
        s.add('set %x 4' % f[6])
        for n in range(4):
            s.add('set %x %x' % (f[6] + 4 + 16 * n, n), 'set %x 0' % (f[6] + 8 + 16 * n), 'set %x %x' % (f[6] + 12 + 16 * n, sz[n]), 'set %x 0' % (f[6] + 16 + 16 * n))
        for b in order:
            s.call(f[0], b)
            s.add('show page %x' % (f[6] + 16 + 16 * b))
        got = [int(l.split()[1], 16) for l in s.run(tool, scratch).split('\n') if l.startswith('  page:')]
        assert len(got) == len(order)
        return sum(1 for x in got if x)
    worst = None
    for lang, sz in sorted(page_files(k).items()):
        need = sz[2] + max(sz[0], sz[1], sz[3])
        print('-- %-3s %-8s files %9d %9d %9d %9d, most held at once %9d: %d of %d loads got memory in %d'
              % (k, lang, sz[0], sz[1], sz[2], sz[3], need, loads(sz, R.BIG), len(order), R.BIG))
        worst = max(worst or (0,), (need, lang))
    sz, lo, hi = page_files(k)[worst[1]], worst[0] - 64, worst[0] + 4096
    assert loads(sz, hi) == len(order) > loads(sz, lo)
    while hi - lo > 4:
        mid = (lo + hi) // 2 & ~3
        lo, hi = (lo, mid) if loads(sz, mid) == len(order) else (mid, hi)
    print('   the smallest block that holds the largest (%s): %d, %d less than the rows leave' % (worst[1], hi, R.BIG - hi))


def fonts(k, tool, scratch):
    """what a race left in the font pictures' memory, then the next menu start, then the engine's own routines on it"""
    base, find, free_all, release = FONTS[k]
    s = Script(k, 1, new_rows(k))
    s.menus('the menus')
    s.menus_end()
    s.race('a race')
    # release gives a picture back to the picture chip's memory; it is counted, not run
    s.add('fill %x %x a5' % (R.OWN, 480000), 'fill %x %x 5a' % (R.GHOST, 96000), 'stub %x 0' % release)
    s.menus('the menus again')
    s.call(free_all)
    s.add('hits pictures_released_that_were_never_loaded %x' % release)
    for i in range(11):
        s.add('back slot_for_font_%d %x %x' % (i + 1, find, 0x100 + i))
    print('-- %s: %d bytes at %08x' % (k, 11 * 0xC7B8, base), 'hold both race buffers:', base <= R.OWN and R.OWN + 480000 <= base + 11 * 0xC7B8 and base <= R.GHOST and R.GHOST + 96000 <= base + 11 * 0xC7B8)
    print(s.run(tool, scratch), end='')


def storm(k, tool, scratch):
    for name, lease, f in (SETUPS[0], SETUPS[3]):
        s = Script(k, lease, f(k))
        s.menus('the menus')
        for cap, big in ((0x6000, 0x2000), (0x9000, 0x2400), (0xC000, 0x4000)):
            for seed in (1, 2, 3):
                s.add('storm %x %x %x %x' % (seed, 6000, cap, big))
        s.add('left after them')
        print('-- %s: %s' % (k, name))
        print(s.run(tool, scratch), end='')


def pal60(k, tool, scratch):
    """PAL only: the menus' 50/60 Hz choice (8C01DD68) and its test picture (8C01DD00) give channel 3 back and take it again"""
    if k != 'pal':
        return
    for name, lease, f in SETUPS:
        s = Script(k, lease, f(k))
        s.menus('the menus')
        for i in (1, 2):
            s.call('chf', 3)
            s.add('give work', 'take work c3520')
            s.call('ch', 3)
            s.add('left after change %d' % i, 'give work', 'take work c3520')
            s.call('chf', 3)
            s.add('take logo 100000', 'give logo')
            s.call('ch', 3)
            s.add('give work', 'take work c3520', 'left after test picture %d' % i)
        print('-- %s: %s' % (k, name))
        print(s.run(tool, scratch), end='')


def sixty(k, tool, scratch):
    """PAL only: the main menu's own command up to its return from the 50/60 Hz routine, then the options page's two choices,
    on a television cable; the console's picture standard is 0 (NTSC) or 1 (PAL)"""
    if k != 'pal':
        return
    mode_change, flag = 0x8C01D8E0, 0x8C0D1984
    for name, pokes in (('the program as it is', []), ('with the 60 Hz row', [(a - R.BASE, e, n) for _, a, e, n, _ in R.tv_rows(k)])):
        for console, standard in (('an NTSC console', 0), ('a PAL console', 1)):
            if pokes and standard:
                continue  # the reader does not use its 60 Hz table there
            s = Script(k, 0, pokes)
            # the rest of the main menu's command (pages, sounds, fades) and the mode change itself, which is counted
            s.add(*['stub %x 0' % x for x in (0x8C01BEA0, 0x8C0A6D44, 0x8C09E160, 0x8C01FF96, 0x8C0AC540, 0x8C0ACF00, 0x8C080B4C, 0x8C01E660, mode_change, 0x8C01E260,
                                              0x8C080C10, 0x8C01FED8, 0x8C09E034)])
            s.add('set 8C12AB0C 3', 'set %x %x' % (R.STANDARD[k], standard), 'set %x %x' % (flag, standard), 'setb %x 0' % R.CHOICE)
            for what, lines in (('the main menu starts', ['upto 8C07DF60 8C07DF86']), ('options page, 60 Hz', ['call %x 1' % R.SIXTY]), ('options page, 50 Hz', ['call %x 0' % R.SIXTY]),
                                ('the main menu again', ['upto 8C07DF60 8C07DF86'])):
                s.add('say   ' + what, *lines)
                s.add('show standard_(0_is_60_Hz,_1_is_50_Hz) %x' % R.STANDARD[k], 'show the_game\'s_own_50_Hz_timing %x' % flag, 'hits picture_mode_changes_so_far %x' % mode_change)
            print('-- %s: %s, %s' % (k, name, console))
            print(s.run(tool, scratch), end='')


if __name__ == '__main__':
    tool, scratch, what = sys.argv[1], sys.argv[2], sys.argv[3:] or ['boot', 'cycles', 'pictures', 'pages', 'recorder', 'fonts', 'storm', 'pal60', 'sixty']
    for w in what:
        print('== ' + w)
        for k in ('us', 'pal', 'jp'):
            globals()[w](k, tool, scratch)
