#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter RET study: find, by pattern, the routines on the path from
the game's start to its BIOS menu exit, in each of the four startup
programs, and model the disc check's header parse on two memory states.

Reads the owner's programs and IP.BIN files in place (run with python3 -I).
Prints addresses, small values, the IP header's text fields and four bytes
of the boot record's track table; never program bytes.

usage: python3 -I find_sites.py <games folder> <out.json>
"""
import hashlib
import json
import struct
import sys
import zlib

BASE = 0x8C010000
VEC_SYSTEM = 0x8C0000E0
HDR_BOOT, HDR_CURRENT = 0x8C008000, 0x8C008100

# id: (folder, 1ST_READ.BIN SHA-256, IP.BIN SHA-256); the program hashes
# are those of docs/evidence/cdda-b1-lease-home-study/README.md.
DISCS = {
    '226': ('226-T17704D-05-DEEP-FIGHTER',
            '6df88948f8a95e79c1d62be816bd68e7289588afd74309943f1d61731b5e6193',
            '070e1e55704e13242d6aa330023210ee6267b4ad20d2f2c7e5263704c664e720'),
    '228': ('228-T17704D-09-DEEP-FIGHTER',
            '36e8b89de0a01bbb27e24b333a4e2e23ff5cc3fdea43183d0e22d2f440529953',
            'b60b4bcccc49323160af89c02f8fc06dd2ca6f2864d5bcf5f529acf28440c9e5'),
    '230': ('230-T17704D-18-DEEP-FIGHTER',
            '2081464dda70a3a1c28170bf82fdae9a0895e74bc528e7812dccce6ba6222641',
            '3581e47772e440c3af2bc9deaee517c476ed04ab6f689b64911c66b2e714a9f1'),
    '232': ('232-T17705N-DEEP-FIGHTER',
            'c97ac5a5b6d1c2eaff761cde9e7353b6e9f6d2853ec8660b6ea0f31c4dc647c3',
            '659e1369f6a5e6322ba6c114f4b890e5c23b07243572fa49519f0e07b2f2026f'),
}

# What was read by hand in 226's disassembly; the finder must agree.
EXPECT_226 = {
    'exit_fn1': 0x8C183140, 'disc_check_fn2': 0x8C183148,
    'parse_boot': 0x8C186640, 'parse_current': 0x8C186656,
    'identity_check': 0x8C141D46, 'idle_helper': 0x8C183FE0,
    'startup_init': 0x8C085700, 'startup_fail_return': 0x8C0859BA,
    'outer_routine': 0x8C092DA0, 'main': 0x8C11FAFA,
    'main_exit_jsr': 0x8C11FBB2, 'skeleton_term_call': 0x8C1208F6,
    'rw_engine_start': 0x8C130370,
}


class Prog:
    def __init__(self, data):
        self.b = data
        self.n = len(data)
        self.loads = []      # (pc, register, literal value) for mov.l @(d,PC),Rn
        self.bsr = []        # (pc, target)
        for o in range(0, self.n - 1, 2):
            op = data[o] | data[o + 1] << 8
            pc = BASE + o
            if op & 0xF000 == 0xD000:
                lit = (pc & ~3) + 4 + (op & 0xFF) * 4
                if self.inside(lit, 4):
                    self.loads.append((pc, (op >> 8) & 15, self.l(lit)))
            elif op & 0xF000 == 0xB000:
                d = op & 0xFFF
                self.bsr.append((pc, pc + 4 + 2 * (d - 0x1000 if d & 0x800 else d)))
        # call targets: a literal loaded into Rn and then used by jsr @Rn
        # within the next seven instructions, or a bsr target
        self.calls = {}
        for pc, rn, v in self.loads:
            for k in range(1, 8):
                a = pc + 2 * k
                if not self.inside(a):
                    break
                if self.w(a) == (0x400B | rn << 8):
                    self.calls.setdefault(v, []).append(pc)
                    break
        for pc, t in self.bsr:
            self.calls.setdefault(t, []).append(pc)

    def inside(self, a, k=2):
        return BASE <= a and a - BASE + k <= self.n

    def w(self, a):
        o = a - BASE
        return self.b[o] | self.b[o + 1] << 8

    def l(self, a):
        return struct.unpack_from('<I', self.b, a - BASE)[0]

    def cstr(self, a, limit=32):
        o = a - BASE
        e = self.b.index(b'\0', o)
        return self.b[o:min(e, o + limit)]

    def loads_of(self, value):
        return [pc for pc, rn, v in self.loads if v == value]

    def load_in(self, lo, hi, value=None, reg=None):
        return [(pc, rn, v) for pc, rn, v in self.loads if lo <= pc < hi
                and (value is None or v == value) and (reg is None or rn == reg)]

    def entry_of(self, at, span):
        """The nearest call target at or below `at`, no further than `span`
        bytes, whose first instruction saves a register (a function entry)."""
        best = None
        for t in self.calls:
            if at - span <= t <= at and self.inside(t) and \
               (self.w(t) & 0xF00F == 0x2006 or self.w(t) == 0x4F22):
                if best is None or t > best:
                    best = t
        return best


def one(items, what):
    if len(items) != 1:
        raise SystemExit('%s: %d candidates %s' % (what, len(items),
                         [hex(x) if isinstance(x, int) else x for x in items]))
    return items[0]


def find(p):
    s = {}
    # Two routines name the BIOS system vector: function 1 and function 2.
    fn1, fn2 = [], []
    for pc in p.loads_of(VEC_SYSTEM):
        window = [p.w(pc + 2 * k) for k in range(0, 4)]
        if window[1:] == [0x6322, 0x432B, 0xE401]:          # mov.l @r2,r3; jmp @r3; mov #1,r4
            fn1.append(pc)
        if p.w(pc + 2) == 0xE402 and p.w(pc - 8) == 0x4F22:  # mov #2,r4 after a pr save
            fn2.append(pc - 8)
    s['exit_fn1'] = one(fn1, 'function 1 routine')
    s['disc_check_fn2'] = one(fn2, 'function 2 routine')
    # The header parses: sts.l pr; add #-4,r15; mov r4,r5; mov.l r4,@r15; mov.l lit,r4.
    shape = [0x4F22, 0x7FFC, 0x6543, 0x2F42]
    for name, hdr in (('parse_boot', HDR_BOOT), ('parse_current', HDR_CURRENT)):
        s[name] = one([pc - 8 for pc, rn, v in p.loads if v == hdr and rn == 4 and
                       [p.w(pc - 8 + 2 * k) for k in range(4)] == shape], name)
    # The literal word the current-header parse loads 8C008100 from, and every
    # load of that word (a single 32-bit write there would redirect the parse).
    at = s['parse_current'] + 8
    s['parse_current_literal'] = (at & ~3) + 4 + (p.w(at) & 0xFF) * 4
    s['parse_current_literal_loaded_by'] = ' '.join(
        '%#x' % pc for pc, rn, v in p.loads
        if (pc & ~3) + 4 + (p.w(pc) & 0xFF) * 4 == s['parse_current_literal'])
    # Every place that loads the menu-exit routine's address (or branches to it).
    s['exit_fn1_reached_from'] = ' '.join(
        '%#x' % pc for pc in sorted(p.loads_of(s['exit_fn1']) + [b for b, t in p.bsr if t == s['exit_fn1']]))
    # The identity check: a function entry that loads both the function 2
    # routine and the current-header parse within its first 0x40 bytes.
    idc = [t for t in p.calls if p.inside(t) and
           p.load_in(t, t + 0x40, s['disc_check_fn2']) and p.load_in(t, t + 0x40, s['parse_current'])]
    s['identity_check'] = one(idc, 'identity check')
    t = s['identity_check']
    first_jsr = next(a for a in range(t, t + 0x20, 2) if p.w(a) & 0xF0FF == 0x400B)
    rn = (p.w(first_jsr) >> 8) & 15
    s['idle_helper'] = one([v for pc, r, v in p.load_in(t, first_jsr, reg=rn)], 'idle helper')
    # Its call sites: r5 = mov #k,r5 within the three instructions before the
    # jsr or in its delay slot; r4 = a literal loaded in that window.
    sites = []
    for pc in p.loads_of(t):
        rn = None
        for pcl, r, v in p.loads:
            if pcl == pc:
                rn = r
        jsr = next((a for a in range(pc + 2, pc + 14, 2) if p.w(a) == (0x400B | rn << 8)), None)
        if jsr is None:
            continue
        r5 = [p.w(a) & 0xFF for a in range(jsr - 6, jsr + 4, 2) if p.w(a) & 0xFF00 == 0xE500]
        r4 = [v for a, r, v in p.load_in(pc - 6, jsr + 4, reg=4)]
        sites.append({'load': pc, 'jsr': jsr, 'r5': r5[-1] if r5 else None,
                      'product_at': r4[-1] if r4 else None,
                      'product': p.cstr(r4[-1]).decode('latin1') if r4 else None})
    s['identity_sites'] = sites
    # The start-up pair: disc 1 then disc 2 within 0x80 bytes.
    pair = [(a, b) for a in sites for b in sites
            if a['r5'] == 1 and b['r5'] == 2 and 0 < b['load'] - a['load'] < 0x80]
    a, b = one(pair, 'disc 1 / disc 2 call pair')
    s['startup_disc1_site'], s['startup_disc2_site'] = a['jsr'], b['jsr']
    s['startup_product'], s['startup_product_at'] = a['product'], a['product_at']
    s['startup_init'] = p.entry_of(a['load'], 0x100)
    # After the disc 2 call: tst r0,r0; bf; bra <return 0>.
    j = b['jsr'] + 4
    if p.w(j) == 0x2008 and p.w(j + 2) & 0xFF00 == 0x8B00 and p.w(j + 4) & 0xF000 == 0xA000:
        d = p.w(j + 4) & 0xFFF
        tgt = j + 4 + 4 + 2 * (d - 0x1000 if d & 0x800 else d)
        if p.w(tgt + 2) == 0xE000:                               # its delay slot: mov #0,r0
            s['startup_fail_return'] = tgt
    # Who calls the start-up routine, and who calls that: main.
    caller = one(p.loads_of(s['startup_init']), 'start-up routine caller')
    s['outer_routine'] = p.entry_of(caller, 0x40)
    s['outer_calls_startup_at'] = caller
    outer_site = one(p.loads_of(s['outer_routine']), 'outer routine caller')
    s['main'] = p.entry_of(outer_site, 0x100)
    s['main_calls_outer_at'] = outer_site
    # main's exit: the function 1 routine loaded into a register, then jsr @Rn.
    ex = p.load_in(s['main'], s['main'] + 0x100, s['exit_fn1'])
    pc, rn, v = one(ex, 'main exit register')
    s['main_exit_jsr'] = one([a for a in range(pc, s['main'] + 0x100, 2)
                              if p.w(a) == (0x400B | rn << 8)], 'main exit jsr')
    # main's next call after the outer routine: the RenderWare skeleton's end.
    nxt = [v for a, r, v in p.load_in(outer_site + 2, outer_site + 12)]
    s['skeleton_term_call'] = nxt[0] if nxt else None
    # RwEngineStart: the call just before the load of "RwEngineStart failed".
    msg = p.b.find(b'RwEngineStart failed\0')
    starts = []
    for pc in p.loads_of(BASE + msg):
        starts += [v for a, r, v in p.load_in(pc - 12, pc) if v in p.calls]
    s['rw_engine_start'] = one(sorted(set(starts)), 'RwEngineStart')
    # The parse's N/M reader and the character table it tests.
    helper = next(t2 for pc2, t2 in p.bsr if s['parse_current'] <= pc2 < s['parse_current'] + 16)
    s['parse_helper'] = helper
    s['nm_reader'] = next(t2 for pc2, t2 in p.bsr if helper <= pc2 < helper + 0x40)
    s['ctype_table'] = one([v for a, r, v in p.load_in(s['nm_reader'], s['nm_reader'] + 0x20, reg=8)],
                           'character table')
    return s


def nm_parse(field, table):
    """8C1866BC in 226, as the code does it: up to two characters before '/',
    up to two after, stopping at a space; any non-digit clears 'valid'."""
    def sb(c):
        return c - 256 if c >= 128 else c
    valid, first, second, i = 1, 0, 0, 0
    while True:
        c = field[i]
        if c == 0x2F:
            break
        if not table[c] & 4:
            valid = 0
        first = (first * 10 + sb(c) - 48) & 0xFFFFFFFF
        i += 1
        if i >= 2:
            break
    i += 1
    count = 0
    while True:
        c = field[i]
        if c == 0x20:
            break
        if not table[c] & 4:
            valid = 0
        second = (second * 10 + sb(c) - 48) & 0xFFFFFFFF
        i += 1
        count += 1
        if count >= 2:
            break
    return valid, first, second


def check_model(p, ip, s, memory_at_8100, disc):
    """The identity check on a given 256-byte block at 8C008100."""
    table = [p.b[s['ctype_table'] - BASE + c] for c in range(256)]
    valid, n, m = nm_parse(memory_at_8100[0x2B:0x33], table)
    product_read = memory_at_8100[0x40:0x4A]
    ok = valid == 1 and product_read == s['startup_product'].encode('latin1') and n == disc
    return {'valid': valid, 'disc_read': n if valid else None, 'of': m if valid else None,
            'product_matches': product_read == s['startup_product'].encode('latin1'),
            'returns': 1 if ok else 0}


def main():
    games, out = sys.argv[1], sys.argv[2]
    result = {}
    for disc_id, (folder, psha, isha) in DISCS.items():
        prog = open('%s/%s/1ST_READ.BIN' % (games, folder), 'rb').read()
        ip = open('%s/%s/IP.BIN' % (games, folder), 'rb').read()
        got_p, got_i = hashlib.sha256(prog).hexdigest(), hashlib.sha256(ip).hexdigest()
        if got_p != psha or got_i != isha:
            raise SystemExit('%s: input hash differs' % disc_id)
        p = Prog(prog)
        s = find(p)
        if disc_id == '226':
            for k, v in EXPECT_226.items():
                if s.get(k) != v:
                    raise SystemExit('226 %s: found %s, read %s' % (k, s.get(k), hex(v)))
        ip_fields = {'device': ip[0x20:0x30].decode('latin1'), 'disc_field': ip[0x2B:0x2E].decode('latin1'),
                     'area': ip[0x30:0x38].decode('latin1'), 'product': ip[0x40:0x4A].decode('latin1'),
                     'at_12b_hex': ip[0x12B:0x12F].hex(), 'at_100': ip[0x100:0x104].decode('latin1')}
        models = {}
        for name, block in (('kui_leaves_ip_toc', ip[0x100:0x200]), ('bios_writes_header', ip[0x000:0x100])):
            models[name] = {str(d): check_model(p, ip, s, block, d) for d in (1, 2)}
        result[disc_id] = {
            'program': {'sha256': got_p, 'bytes': len(prog), 'crc32': '%08X' % (zlib.crc32(prog) & 0xFFFFFFFF)},
            'ip': dict(sha256=got_i, **ip_fields),
            'sites': {k: (hex(v) if isinstance(v, int) else v) for k, v in s.items() if k != 'identity_sites'},
            'identity_sites': [{k: (hex(v) if isinstance(v, int) and k in ('load', 'jsr', 'product_at') else v)
                                for k, v in x.items()} for x in s['identity_sites']],
            'check_model': models,
        }
    json.dump(result, open(out, 'w'), indent=1, sort_keys=True)
    for disc_id, r in result.items():
        s = r['sites']
        print('== %s %s  program %s %s bytes  IP device %r product %r area %r'
              % (disc_id, DISCS[disc_id][0], r['program']['crc32'], r['program']['bytes'],
                 r['ip']['device'], r['ip']['product'], r['ip']['area'].strip()))
        print('  8C008100 as K-UI leaves it: %r..., bytes at +2B %s' % (r['ip']['at_100'], r['ip']['at_12b_hex']))
        for k in ('main', 'outer_routine', 'startup_init', 'identity_check', 'idle_helper',
                  'disc_check_fn2', 'parse_current', 'parse_boot', 'exit_fn1', 'main_exit_jsr',
                  'startup_fail_return', 'skeleton_term_call', 'rw_engine_start', 'ctype_table'):
            print('  %-22s %s' % (k, s.get(k)))
        print('  menu-exit routine %s is loaded or branched to from: %s' % (s['exit_fn1'], s['exit_fn1_reached_from']))
        print('  current-header parse loads 8C008100 from the word at %s (loaded by: %s)'
              % (s['parse_current_literal'], s['parse_current_literal_loaded_by']))
        print('  start-up calls the check: disc 1 at %s, disc 2 at %s, product %r'
              % (s['startup_disc1_site'], s['startup_disc2_site'], s['startup_product']))
        print('  all identity check call sites:', [(x['jsr'], x['r5']) for x in r['identity_sites']])
        for name, m in r['check_model'].items():
            print('  model %-20s disc 1 -> %s  disc 2 -> %s' % (name, m['1'], m['2']))


if __name__ == '__main__':
    main()
