# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study, question 2: the pd 1.07 controller driver, read in the programs.

1. Over all 426 programs: every site S of the pd 1.07 submit window (63E2 9050 023E 12D6 E500 63E2), and of
   pd 1.09's (904E 63E2 023E 12D6 904F E500) and pd 1.46/1.50's (9028 63E2 023E 12C6 9029 63E2) for comparison.
2. In each program with exactly one pd 1.07 site, the driver's parts, found from S alone (offsets read in
   PenPen 868, then checked in every program):
     block        S-0x8E to S+0x12E: the DMA start routine, the window, the gate (S+0x90), the ready (S+0xF8)
                  and the consumer's first 0x20 bytes (S+0x10E);
     entry        S-0x3D2, 0x138 bytes (the driver entry and its literal pool);
     constructor  the entry's literal at +0x6E (MOV.L into R3, called at +0x70), 0x124 bytes;
     wrapper      the one image word holding the entry's address is loaded once; the wrapper starts 0x80
                  before that load, 0xF4 bytes;
     api          the one word holding the wrapper's address is loaded once; the API starts 0x88 before, 0xDC;
     server       the one CMP/PZ R12; BF/S; MOV #0,R13; MOV.L @(disp,PC),R2; JSR @R2; NOP; entry 0x38 before
                  the JSR, 0x40 bytes;
     timers       the syTmr registrations and dispatchers: TMU1 dispatcher D1 (TSTR literal FFD80004, TCR1
                  FFD8001C, AND #0xFD) and TMU2 dispatcher D2 (TCR2 FFD80028, AND #0xFB), as today's timers()
                  finds them; the registration at D1-0xB0 and D2+0x52, 0x10 bytes each.
   For each part: the halfword offsets where the programs differ, and whether each lies in a literal the part
   loads (MOV.L or MOV.W @(disp,PC)); the part's SHA-256 with those literal words zeroed.
3. Facts the hook and the reader's checks rest on, per program: S mod 4; the word at S+12 and its literal; the
   two MOV.W literals of the window; branches anywhere in the program whose target lies in S+2..S+11; the
   manager cell (the routine's R14 literal), the lock cell (the routine's load before TAS.B) and the static
   manager (the entry's R3 literal); cell - static; the lock cell's image word (lock + 4 expected) and every
   load of a word holding the lock cell's address followed within five instructions by a store through that
   register; the consumer, gate and ready from the server's slots against S+0x10E, S+0x90 and S+0xF8; the
   consumer slot's PC-relative loads and the image words naming the consumer.
4. PenPen 868's block, server and entry head against pd 1.09's reviewed tables in
   src/core/vmu_native_discovery_pd109.c: the longest common runs of instructions (PC-relative displacements
   masked), as a measure of how far apart the two shapes are.
Prints ids, addresses, offsets, opcodes of single words, counts and SHA-256 values only, never program bytes.

usage: python3 -I drv107.py GAMES_DIR OUT.json"""
import collections, difflib, hashlib, json, os, re, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-early-sdk-2026-12-12'))
from shlib import LOAD, REPO, u16, u32, phys, corpus

W107 = [0x63e2, 0x9050, 0x023e, 0x12d6, 0xe500, 0x63e2]
W109 = [0x904e, 0x63e2, 0x023e, 0x12d6, 0x904f, 0xe500]
W150 = [0x9028, 0x63e2, 0x023e, 0x12c6, 0x9029, 0x63e2]


def sites(b, words):
    out, first = [], bytes([words[0] & 255, words[0] >> 8])
    i = b.find(first)
    while i >= 0:
        if i % 2 == 0 and len(b) - i >= 12 and all(u16(b, i + 2 * k) == w for k, w in enumerate(words)):
            out.append(i)
        i = b.find(first, i + 1)
    return out


def lit_long(b, at, reg=None):
    op = u16(b, at)
    if op & 0xf000 != 0xd000 or (reg is not None and (op >> 8) & 15 != reg):
        return None
    slot = ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD
    return slot, u32(b, slot)


def word_refs(b, value):
    return [i for i in range(0, len(b) - 3, 4) if phys(u32(b, i)) == phys(value)]


def loads_of(b, slot):
    return [at for at in range(max(0, slot - 1024), slot, 2) if (lambda d: d and d[0] == slot)(lit_long(b, at))]


def pools(b, lo, n):
    """Byte offsets (relative to lo) of literal words loaded by MOV.L/MOV.W @(disp,PC) inside [lo, lo+n)."""
    out = set()
    for at in range(lo, lo + n, 2):
        op = u16(b, at)
        if op & 0xf000 == 0xd000:
            s = ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD
            out.update(range(s - lo, s - lo + 4))
        elif op & 0xf000 == 0x9000:
            s = at + 4 + 2 * (op & 255)
            out.update(range(s - lo, s - lo + 2))
    return out


def tas_lock(b, s):
    """The routine's lock cell: MOV.L @(disp,PC),R3 at S-0x66, then MOV.L @R3,R0 and TAS.B @R0 (PenPen 868)."""
    d = lit_long(b, s - 0x66, 3)
    if d and u16(b, s - 0x64) == 0x6032 and u16(b, s - 0x62) == 0x401b:
        return s - 0x66, d[1]
    return None, None


def stores_after_loads(b, lock):
    """Loads of a word holding the lock cell's address followed within five instructions by MOV.L Rm,@Rn."""
    words, loads, stores = word_refs(b, lock), 0, 0
    for w in words:
        for at in loads_of(b, w):
            loads += 1
            reg = (u16(b, at) >> 8) & 15
            for x in range(at + 2, at + 12, 2):
                op = u16(b, x)
                if op & 0xf00f == 0x2002 and (op >> 8) & 15 == reg:
                    stores += 1
    return len(words), loads, stores


def branch_into(b, lo, hi):
    out = []
    for x in range(0, len(b) - 1, 2):
        op = u16(b, x)
        if op & 0xf000 in (0xa000, 0xb000):
            d = (op & 0xfff) - (0x1000 if op & 0x800 else 0)
        elif op & 0xff00 in (0x8900, 0x8b00, 0x8d00, 0x8f00):
            d = (op & 0xff) - (0x100 if op & 0x80 else 0)
        else:
            continue
        t = x + 4 + 2 * d
        if lo <= t < hi:
            out.append('%08x' % (LOAD + x))
    return out


def server(b):
    out = []
    i = b.find(b'\x11\x4c\x46\x8f\x00\xed')
    while i >= 0:
        if i % 2 == 0 and u16(b, i + 6) & 0xff00 == 0xd200 and u16(b, i + 8) == 0x420b and u16(b, i + 10) == 0x0009:
            out.append(i + 8)
        i = b.find(b'\x11\x4c\x46\x8f\x00\xed', i + 1)
    return out


def timers(b):
    """Today's dispatcher witness (src/core/vmu_native_layout.c, timers()), without its registration check."""
    w = {2: 0x6030, 6: 0x2300, 10: 0xe3df, 12: 0x6241, 14: 0x2239, 16: 0x2421, 20: 0x6141, 22: 0x2129,
         24: 0x2411, 30: 0x6012, 32: 0x402b, 34: 0x6432}
    found = {0: [], 1: []}
    for s in range(0, len(b) - 36, 2):
        if u16(b, s) & 0xff00 != 0xd300 or u16(b, s + 2) != 0x6030 or any(u16(b, s + o) != v for o, v in w.items()):
            continue
        tstr, tcr = lit_long(b, s, 3), lit_long(b, s + 8, 4)
        cb, arg = lit_long(b, s + 26, 1), lit_long(b, s + 28, 3)
        if not (tstr and tcr and cb and arg) or tstr[1] != 0xffd80004 or arg[1] != cb[1] + 4:
            continue
        if u16(b, s + 4) == 0xc9fd and tcr[1] == 0xffd8001c:
            found[0].append((s, cb[1]))
        elif u16(b, s + 4) == 0xc9fb and tcr[1] == 0xffd80028:
            found[1].append((s, cb[1]))
    return found


def registration(b, handler, timer):
    """The pd 1.07 registration order read in PenPen 868, and today's order, at the same place."""
    if timer == 0:
        s = handler - 0xb0
        new = ({0: None, 2: 0x0122, 4: None, 6: 0x0126, 8: None, 10: 0x2352, 12: None, 14: 0x2262},
               {0: (2, 'handler'), 4: ('w', 0x244), 8: (3, 'callback'), 12: (2, 'argument')})
        old_s = handler - 0xae
    else:
        s = handler + 0x52
        new = ({0: 0x0222, 2: None, 4: None, 6: 0x0236, 8: None, 10: None, 12: 0x2242, 14: 0x2352},
               {2: (3, 'handler'), 4: ('w', 0x248), 8: (2, 'callback'), 10: (3, 'argument')})
        old_s = handler + 0x52
    return s, new, old_s


def check_registration(b, handler, timer, callback):
    s, (words, roles), old_s = registration(b, handler, timer)
    ok = all(v is None or u16(b, s + o) == v for o, v in words.items())
    for o, (reg, what) in roles.items():
        if reg == 'w':
            op = u16(b, s + o)
            ok = ok and op & 0xff00 == 0x9000 and u16(b, s + o + 4 + 2 * (op & 255)) == what
        else:
            d = lit_long(b, s + o, reg)
            want = {'handler': LOAD + handler, 'callback': callback, 'argument': callback + 4}[what]
            ok = ok and d is not None and phys(d[1]) == phys(want)
    # today's order (src/core/vmu_native_layout.c, timer_registration()): first words only
    today = {0: [(0, 0x0122), (8, 0x0126), (12, 0x2352), (14, 0x2262)],
             1: [(0, 0x0222), (6, 0x0236), (12, 0x2242), (14, 0x2352)]}[timer]
    return ok, all(u16(b, old_s + o) == v for o, v in today), s


def mask(op):
    """An instruction with its PC-relative displacement masked."""
    if op & 0xf000 in (0x9000, 0xd000) or op & 0xff00 in (0xc700, 0x8900, 0x8b00, 0x8d00, 0x8f00):
        return op & 0xff00
    if op & 0xf000 in (0xa000, 0xb000):
        return op & 0xf000
    return op


def c_table(path, name):
    src = open(os.path.join(REPO, path)).read()
    m = re.search(r'static const uint16_t %s\[[^]]*\]=\{(.*?)\};' % re.escape(name), src, re.S)
    return [int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]+)', m.group(1))]


def survey(b):
    row = {'w107': [LOAD + s for s in sites(b, W107)], 'w109': len(sites(b, W109)), 'w150': len(sites(b, W150))}
    if len(row['w107']) != 1:
        return row, None
    s = row['w107'][0] - LOAD
    f = row['facts'] = {}
    f['S'] = '%08x' % (LOAD + s)
    f['S_mod4'] = (LOAD + s) % 4
    f['S+12'] = '%04x' % u16(b, s + 12)
    f['S+2_literal'] = '%04x' % u16(b, s + 2 + 4 + 2 * (u16(b, s + 2) & 255))
    f['S+12_literal'] = '%04x' % u16(b, s + 12 + 4 + 2 * (u16(b, s + 12) & 255)) if u16(b, s + 12) & 0xf000 == 0x9000 else None
    f['S+14'] = '%04x' % u16(b, s + 14)
    f['branches_into_window'] = branch_into(b, s + 2, s + 12)
    cell = lit_long(b, s - 0x86, 14)
    f['routine_r14_literal_at'] = '%08x' % (LOAD + s - 0x86) if cell else None
    cell = cell[1] if cell else None
    lock_at, lock = tas_lock(b, s)
    f['cell'] = '%08x' % cell if cell else None
    f['lock'] = '%08x' % lock if lock else None
    f['lock_load_at'] = '+%x' % (lock_at - s) if lock_at else None
    entry = s - 0x3d2
    static = lit_long(b, entry + 4, 3)
    f['static'] = '%08x' % static[1] if static else None
    f['cell_minus_static'] = '%x' % (cell - static[1]) if cell and static else None
    f['entry_cell_literal'] = bool(lit_long(b, entry + 0x16, 14)) and lit_long(b, entry + 0x16, 14)[1] == cell
    lw = (phys(lock) - phys(LOAD)) if lock else None
    f['lock_image_word_is_lock_plus_4'] = bool(lock) and 0 <= lw < len(b) - 3 and u32(b, lw) == lock + 4
    f['lock_words_loads_stores'] = stores_after_loads(b, lock) if lock else None
    # cells and locks loaded in gate, ready, consumer
    f['gate_ready_consumer_cell_loads'] = [
        '+%x' % (x - s) for x in range(s + 0x90, s + 0x12e, 2) if (lambda d: d and d[1] == cell)(lit_long(b, x))]
    f['gate_ready_consumer_lock_loads'] = [
        '+%x' % (x - s) for x in range(s + 0x90, s + 0x12e, 2) if (lambda d: d and d[1] == lock)(lit_long(b, x))]
    calls = server(b)
    f['servers'] = len(calls)
    parts = {'block': (s - 0x8e, 0x1bc), 'entry': (entry, 0x138)}
    if len(calls) == 1:
        call = calls[0]
        e = call - 0x38
        slot, consumer = lit_long(b, call - 2, 2)
        gate, ready = u32(b, slot - 12), u32(b, slot + 16)
        f['server_entry'] = '%08x' % (LOAD + e)
        f['consumer_is_S+10e'] = phys(consumer) == phys(LOAD + s + 0x10e)
        f['gate_is_S+90'] = phys(gate) == phys(LOAD + s + 0x90)
        f['ready_is_S+f8'] = phys(ready) == phys(LOAD + s + 0xf8)
        f['consumer_slot_loads'] = len(loads_of(b, slot))
        f['consumer_words'] = len(word_refs(b, consumer))
        parts['server'] = (e, 0x40)
    con = lit_long(b, entry + 0x6e, 3)
    if con and u16(b, entry + 0x70) == 0x430b:
        parts['constructor'] = (phys(con[1]) - phys(LOAD), 0x124)
    ew = word_refs(b, LOAD + entry)
    f['entry_words'] = len(ew)
    if len(ew) == 1 and len(loads_of(b, ew[0])) == 1:
        wl = loads_of(b, ew[0])[0]
        wrapper = wl - 0x80
        parts['wrapper'] = (wrapper, 0xf4)
        f['wrapper'] = '%08x' % (LOAD + wrapper)
        f['wrapper_capacity'] = '%x' % lit_long(b, wrapper + 0x7c, 7)[1] if lit_long(b, wrapper + 0x7c, 7) else None
        aw = word_refs(b, LOAD + wrapper)
        f['wrapper_words'] = len(aw)
        if len(aw) == 1 and len(loads_of(b, aw[0])) == 1:
            api = loads_of(b, aw[0])[0] - 0x88
            parts['api'] = (api, 0xdc)
            f['api'] = '%08x' % (LOAD + api)
            f['api_words'] = len(word_refs(b, LOAD + api))
    t = timers(b)
    f['dispatchers'] = [len(t[0]), len(t[1])]
    if len(t[0]) == 1 and len(t[1]) == 1:
        for i in (0, 1):
            h, cb = t[i][0]
            ok107, today, reg = check_registration(b, h, i, cb)
            f['timer%d' % (i + 1)] = {'dispatcher': '%08x' % (LOAD + h), 'callback': '%08x' % cb,
                                      'pd107_registration': ok107, 'today_registration_words': today}
            parts['timer%d_registration' % (i + 1)] = (reg, 0x10)
            parts['timer%d_dispatcher' % (i + 1)] = (h, 0x24)
    return row, parts


if __name__ == '__main__':
    paths, meta = corpus(sys.argv[1])
    out, partsof, images = {}, {}, {}
    for k in sorted(paths):
        b = open(paths[k], 'rb').read()
        row, parts = survey(b)
        row['w107'] = ['%08x' % a for a in row['w107']]
        out[k] = row
        if parts:
            partsof[k], images[k] = parts, b
    # Cross-program comparison of each part, PenPen 868 as the reference.
    ref = '868-T17001M-PENPEN-TRIICELON'
    comparison = {}
    for name, (lo, n) in sorted(partsof[ref].items()):
        rb = images[ref]
        pool = pools(rb, lo, n)
        differ, missing = set(), []
        for k, parts in partsof.items():
            if name not in parts or parts[name][1] != n:
                missing.append(k)
                continue
            plo = parts[name][0]
            for o in range(0, n, 2):
                if u16(images[k], plo + o) != u16(rb, lo + o):
                    differ.add(o)
        code = sorted(o for o in differ if o not in pool)
        pads = [o for o in code if all(u16(images[k], parts[name][0] + o) in (0, 0xffff)
                                       for k, parts in partsof.items() if name in parts)]
        code = [o for o in code if o not in pads]
        hashes = collections.Counter()
        for k, parts in partsof.items():
            if name in parts and parts[name][1] == n:
                x = bytearray(images[k][parts[name][0]:parts[name][0] + n])
                for o in differ:
                    x[o:o + 2] = b'\0\0'
                hashes[hashlib.sha256(bytes(x)).hexdigest()] += 1
        comparison[name] = {'bytes': '%x' % n, 'programs': len(partsof) - len(missing), 'missing': missing,
                            'differing_halfwords': len(differ), 'differing_outside_literals': ['+%x' % o for o in code],
                            'differing_pads_0000_or_ffff': ['+%x' % o for o in pads],
                            'hash_with_differing_zeroed': dict(hashes),
                            'mod4': dict(collections.Counter((LOAD + p[name][0]) % 4 for p in partsof.values()
                                                             if name in p))}
    # The wrapper's versions: its first 0x8C bytes (through the BSR after the entry call) with every PC-relative
    # displacement masked, and whether the words after that BSR load A05F6920 (a write of 0x3000 there).
    versions = collections.defaultdict(list)
    for k, parts in partsof.items():
        if 'wrapper' in parts:
            lo = parts['wrapper'][0]
            h = hashlib.sha256(b''.join(mask(u16(images[k], lo + o)).to_bytes(2, 'little')
                                        for o in range(0, 0x8c, 2))).hexdigest()
            tail = lit_long(images[k], lo + 0x8c)
            versions[(h, bool(tail and tail[1] == 0xa05f6920))].append(k)
    comparison['wrapper_versions'] = [{'masked_hash_0_8c': h, 'sets_A05F6920_after_call': t, 'programs': sorted(v)}
                                      for (h, t), v in sorted(versions.items())]
    # PenPen 868 against pd 1.09's reviewed tables.
    rb, (blo, bn) = images[ref], partsof[ref]['block']
    pd109 = c_table('src/core/vmu_native_discovery_pd109.c', 'pd109_block')
    server109 = c_table('src/core/vmu_native_discovery_pd109.c', 'pd109_server')
    entry109 = c_table('src/core/vmu_native_discovery_pd109.c', 'pd109_entry_head')
    mine = [mask(u16(rb, blo + o)) for o in range(0, bn, 2)]
    sm = difflib.SequenceMatcher(None, mine, [mask(x) for x in pd109], autojunk=False)
    blocks = [(m.size) for m in sm.get_matching_blocks() if m.size]
    slo, sn = partsof[ref]['server']
    srv = [u16(rb, slo + o) for o in range(0, sn, 2)]
    elo, _ = partsof[ref]['entry']
    ent = [u16(rb, elo + o) for o in range(0, 32, 2)]
    versus = {'block_halfwords': len(mine), 'pd109_block_halfwords': len(pd109),
              'common_instructions_masked': sum(blocks), 'longest_common_run': max(blocks),
              'server_equal_to_pd109_server': [mask(x) for x in srv] == [mask(x) for x in server109],
              'server_differs_at': ['+%x' % (2 * i) for i in range(len(srv)) if mask(srv[i]) != mask(server109[i])],
              'entry_head_equal_to_pd109': ent == entry109,
              'entry_head_common_masked': sum(m.size for m in difflib.SequenceMatcher(
                  None, [mask(x) for x in ent], [mask(x) for x in entry109], autojunk=False).get_matching_blocks())}
    json.dump({'programs': out, 'parts': comparison, 'pd107_vs_pd109': versus}, open(sys.argv[2], 'w'), indent=1,
              sort_keys=True)
    # Summary.
    print('programs read:', len(out))
    c107 = collections.Counter(len(r['w107']) for r in out.values())
    print('pd 1.07 windows per program:', dict(c107), '; pd 1.09 windows in', sum(r['w109'] > 0 for r in out.values()),
          'programs; pd 1.46/1.50 windows in', sum(r['w150'] > 0 for r in out.values()), 'programs')
    for k in sorted(partsof):
        f = out[k]['facts']
        print(' ', k, json.dumps({x: f.get(x) for x in sorted(f)}, sort_keys=True))
    print('parts compared over the programs with one pd 1.07 window (reference', ref + '):')
    for name, c in sorted(comparison.items()):
        print('  %-20s %s' % (name, json.dumps(c, sort_keys=True)))
    print('PenPen 868 against pd 1.09\'s tables:', json.dumps(versus, sort_keys=True))
