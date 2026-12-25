# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study, question 3: syMalloc 1.01, the allocator of the pd 1.07 programs, and its start-up call.

For each of the owner's 426 programs, read in place:
  - every window that matches the 1.01 initializer's 28 halfwords (INIT below: 23 fixed words and the five
    MOV.L @(disp,PC) loads, register fixed, displacement a hole), and windows that match only its first
    four words (near misses, to show no other build is near);
  - for each match: the cells its five literals name and whether they sit where the reviewed cells sit
    (cursor, begin, bytes and copy at sentinel+0x20, +0x24, +0x28, +0x2C); the other entries (the stub at
    +0x34, allocate's two-word thunk at +0xA6, release's at +0x162, release's head at +0x166 with its mask
    literal); the identity literals at +0x148, +0x14C and +0x150; the alignment of the initializer and of
    release's head; the module's code compared with the first program's (+0x000 to +0x268, the module
    through release's two literals, with its two literal pools and their pads as holes), as one SHA-256 and
    the offsets of any other difference;
  - every image word and BSR, BRA or JSR literal that names an entry (initializer, stub, thunks, bodies);
  - the start-up call: each MOV.L of the slot (the one image word that holds the initializer's address) into
    R0 to R3 with a JSR through that register within 16 bytes, as K-UI's proof finds it, and each MOV.L of the
    slot followed by a JMP (a wrapper's tail jump), with the wrapper's start (the first address after the last
    RTS before the load that an image word names) and its literal JSR callers
    (src/core/vmu_native_heap.c, call_discover()); the instructions of the 48 bytes before the JSR that the
    proof does not admit (only their opcodes), and the delay slot. The values are worked out in C, with the
    production proof (landing107.c); this script only finds the place;
  - which routines the start-up routine calls before the allocator's call (as addresses), and whether the
    unrolled table initializer (sci107.py) lies in one of them or in a routine reached from one of them within
    four literal calls (a static read of the start order; the F-1 model never reached these calls).
Prints counts, addresses, offsets, opcodes and SHA-256 values only, never program bytes.

usage: python3 -I heap101.py GAMES_DIR SCI107.json OUT.json"""
import collections, hashlib, json, os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import LOAD, u16, u32, phys, forms, corpus

# The initializer, read in PenPen TriIcelon (J, 868): (offset, value, mask). A MOV.L @(disp,PC),Rn keeps its
# register (mask 0xff00); every other word is exact. +0x30 is BRA to +0x166 (release's head).
INIT = [(0x00, 0x2fe6, 0xffff), (0x02, 0x7420, 0xffff), (0x04, 0xd200, 0xff00), (0x06, 0xe3e0, 0xffff),
        (0x08, 0xd100, 0xff00), (0x0a, 0x2439, 0xffff), (0x0c, 0xd600, 0xff00), (0x0e, 0x2642, 0xffff),
        (0x10, 0x2242, 0xffff), (0x12, 0x2152, 0xffff), (0x14, 0xd400, 0xff00), (0x16, 0xe100, 0xffff),
        (0x18, 0xd200, 0xff00), (0x1a, 0x4509, 0xffff), (0x1c, 0x2242, 0xffff), (0x1e, 0x6343, 0xffff),
        (0x20, 0x2432, 0xffff), (0x22, 0x4509, 0xffff), (0x24, 0x1411, 0xffff), (0x26, 0x4501, 0xffff),
        (0x28, 0x6e62, 0xffff), (0x2a, 0x1e51, 0xffff), (0x2c, 0x64e3, 0xffff), (0x2e, 0x7420, 0xffff),
        (0x30, 0xa099, 0xffff), (0x32, 0x6ef6, 0xffff), (0x34, 0x000b, 0xffff), (0x36, 0x0009, 0xffff)]
LITS = {'begin_copy_cell': (0x04, 2), 'bytes_cell': (0x08, 1), 'begin_cell': (0x0c, 6), 'sentinel': (0x14, 4),
        'cursor_cell': (0x18, 2)}
CELL_AT = {'cursor_cell': 0x20, 'begin_cell': 0x24, 'bytes_cell': 0x28, 'begin_copy_cell': 0x2c}
STUB, STAT, ALLOC_THUNK, ALLOC, RELEASE_THUNK, RELEASE, REALLOC, EXTENT = \
    0x34, 0x38, 0xa6, 0xaa, 0x162, 0x166, 0x21e, 0x268
HEAD = [0x0002, None, 0x4009, 0x4009, 0xc90f, 0x6503, 0x0002, 0x2039, 0xcbf0, 0x400e]
# The two literal pools inside the module, and their pads: +0x144 (mask 0xFF0F, pad, five cells) and +0x260
# (release's mask, pad, cursor cell). Holes in the code comparison; their values are decoded above.
POOLS = [(0x144, 0x15c), (0x260, 0x268)]
# Instruction forms K-UI's start-up proof admits (call_expression()): (mask, value).
ADMITTED = [(0xffff, 0x0009), (0xf000, 0x9000), (0xf0f0, 0x50f0), (0xf0ff, 0x60f2), (0xf000, 0xd000),
            (0xf000, 0xe000), (0xf000, 0x7000), (0xf00f, 0x6002), (0xf00f, 0x6003), (0xff00, 0x1f00),
            (0xff0f, 0x2f02), (0xf00f, 0x2008), (0xff00, 0x8900), (0xff00, 0x8b00), (0xf00f, 0x2009),
            (0xf00f, 0x200b), (0xf00f, 0x3008), (0xf00f, 0x300c)]


def match(b, at):
    if at + EXTENT > len(b):
        return False
    return all(u16(b, at + o) & m == v for o, v, m in INIT)


def literal(b, at, reg):
    op = u16(b, at)
    if op & 0xff00 != 0xd000 | reg << 8:
        return None
    lit = ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD
    return u32(b, lit) if 0 <= lit <= len(b) - 4 else None


def mov_w(b, at):
    op = u16(b, at)
    if op & 0xf000 != 0x9000:
        return None
    lit = at + 4 + 2 * (op & 255)
    return u16(b, lit) if lit <= len(b) - 2 else None


def module_code(b, at):
    o = bytearray(b[at:at + EXTENT])
    for lo, hi in POOLS:
        o[lo:hi] = bytes(hi - lo)
    return bytes(o)


def branch_target(b, x):
    """BSR/BRA (12-bit) or BT/BF/BT.S/BF.S (8-bit): offset of the destination, else None."""
    op = u16(b, x)
    if op >> 12 in (0xa, 0xb):
        d = ((op & 0xfff) ^ 0x800) - 0x800
    elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
        d = ((op & 0xff) ^ 0x80) - 0x80
    else:
        return None
    return x + 4 + 2 * d


def refs(b, targets):
    """{name: (image words naming it, BSR/BRA reaching it)} for each entry offset."""
    words = collections.Counter()
    calls = collections.Counter()
    want = {}
    for name, off in targets.items():
        for f in forms(LOAD + off):
            want[f] = name
    for x in range(0, len(b) - 3, 4):
        v = u32(b, x)
        if v in want:
            words[want[v]] += 1
    back = {off: name for name, off in targets.items()}
    for x in range(0, len(b) - 1, 2):
        t = branch_target(b, x)
        if t in back and u16(b, x) >> 12 in (0xa, 0xb):
            calls[back[t]] += 1
    return {name: [words[name], calls[name]] for name in targets}


def admitted(op):
    return any(op & m == v for m, v in ADMITTED)


def calls(b, slot_off, init):
    """The proof's call sites: a MOV.L of the slot into R0..R3, a JSR @Rn within 16 bytes."""
    out = []
    for at in range(max(0, slot_off - 1024 + 4), min(slot_off, len(b) - 6), 2):
        op = u16(b, at)
        reg = op >> 8 & 15
        if op & 0xf000 != 0xd000 or reg > 3 or ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD != slot_off:
            continue
        for c in range(at + 2, min(at + 18, len(b) - 3), 2):
            if u16(b, c) == 0x400b | reg << 8:
                lo = max(0, c - 48)
                foreign = sorted({'%04x' % u16(b, x) for x in range(lo, c, 2) if not admitted(u16(b, x))})
                out.append({'load': '%08x' % (LOAD + at), 'reg': reg, 'jsr': '%08x' % (LOAD + c),
                            'return_pr': '%08x' % (LOAD + c + 4), 'delay_slot': '%04x' % u16(b, c + 2),
                            'not_admitted_in_48_bytes': foreign})
    return out


def tail_jumps(b, slot_off):
    """A MOV.L of the slot followed within 16 bytes by JMP @Rn (a wrapper that tail-jumps to the initializer):
    the wrapper's start (after the last RTS before it), the words that name the wrapper's start and their
    literal JSR callers."""
    out = []
    for at in range(max(0, slot_off - 1024 + 4), min(slot_off, len(b) - 6), 2):
        op = u16(b, at)
        reg = op >> 8 & 15
        if op & 0xf000 != 0xd000 or ((LOAD + at + 4) & ~3) + 4 * (op & 255) - LOAD != slot_off:
            continue
        for c in range(at + 2, min(at + 18, len(b) - 3), 2):
            if u16(b, c) == 0x402b | reg << 8:
                named = {phys(u32(b, x)) for x in range(0, len(b) - 3, 4) if u32(b, x) >> 29 in (4, 5)}
                w = next((y for y in range(rts_before(b, at), at, 2) if phys(LOAD + y) in named), at)
                callers = []
                for x in range(0, len(b) - 3, 4):
                    if u32(b, x) in forms(LOAD + w):
                        for y in range(max(0, x - 1024 + 4), x, 2):
                            q = u16(b, y)
                            if q & 0xf000 == 0xd000 and ((LOAD + y + 4) & ~3) + 4 * (q & 255) - LOAD == x:
                                r2 = q >> 8 & 15
                                for z in range(y + 2, min(y + 18, len(b) - 3), 2):
                                    if u16(b, z) == 0x400b | r2 << 8:
                                        callers.append(z)
                out.append({'load': '%08x' % (LOAD + at), 'jmp': '%08x' % (LOAD + c),
                            'delay_slot': '%04x' % u16(b, c + 2), 'wrapper': '%08x' % (LOAD + w),
                            'wrapper_callers': ['%08x' % (LOAD + z) for z in callers]})
    return out


def jsr_targets(b, lo, hi):
    """Targets of MOV.L @(disp,PC),Rn ... JSR @Rn (the load within 16 bytes before) and of BSR, in [lo, hi)."""
    out = []
    for c in range(lo, hi, 2):
        op = u16(b, c)
        if op >> 12 == 0xb:
            out.append((c, LOAD + branch_target(b, c)))
            continue
        if op & 0xf0ff != 0x400b:
            continue
        reg = op >> 8 & 15
        for at in range(c - 2, max(lo - 2, c - 18), -2):
            v = literal(b, at, reg)
            if v is not None:
                out.append((c, v))
                break
    return out


def rts_before(b, x):
    """Offset just after the delay slot of the last RTS before x (the routine holding x starts at or after it)."""
    for y in range(x - 2, 1, -2):
        if u16(b, y) == 0x000b:
            return y + 4
    return 0


def first_rts(b, t, limit=0x1000):
    for y in range(t, min(len(b) - 1, t + limit), 2):
        if u16(b, y) == 0x000b:
            return y + 4
    return min(len(b), t + limit)


def start_order(b, call_jsr, sci_at):
    """Is the table initializer (sci107.py) reached by a call that the start-up routine makes before the
    allocator's call? A static read of the start order (the F-1 model never reached these calls): from each
    literal JSR or BSR between the routine's start (after the last RTS before the call) and the call, follow
    literal JSRs and BSRs up to four calls down; a routine holds the window if no RTS lies between its entry
    and the window."""
    if sci_at is None:
        return {'table_set_before_call': None}
    start = rts_before(b, call_jsr)
    before = [v for c, v in jsr_targets(b, start, call_jsr)]
    found = depth = holder = None
    frontier, seen = [(phys(v) - phys(LOAD), v, 0) for v in before], set()
    while frontier:
        t, root, d = frontier.pop(0)
        if not 0 <= t < len(b) or t in seen:
            continue
        seen.add(t)
        if t <= sci_at and first_rts(b, t, sci_at - t + 2) > sci_at:
            found, depth, holder = '%08x' % root, d, '%08x' % (LOAD + t)
            break
        if d < 4:
            frontier += [(phys(v) - phys(LOAD), root, d + 1) for c, v in jsr_targets(b, t, first_rts(b, t))]
    return {'routine_start': '%08x' % (LOAD + start), 'calls_before': ['%08x' % v for v in before],
            'table_set_before_call': found, 'calls_down': depth, 'routine_holding_window': holder}


def main():
    games, sci_json, out = sys.argv[1:4]
    paths, meta = corpus(games)
    sci = json.load(open(sci_json))
    rows, near, reference = {}, {}, None
    order = sorted(paths, key=lambda k: (k != '868-T17001M-PENPEN-TRIICELON', k))
    for k in order:
        b = open(paths[k], 'rb').read()
        found, almost = [], []
        i = b.find(b'\xe6\x2f\x20\x74')
        while i >= 0:
            if i % 2 == 0:
                if match(b, i):
                    found.append(i)
                elif all(u16(b, i + o) & m == v for o, v, m in INIT[:4]) and i + 8 <= len(b):
                    almost.append(i)
            i = b.find(b'\xe6\x2f\x20\x74', i + 1)
        if almost:
            near[k] = ['%08x' % (LOAD + a) for a in almost]
        if not found:
            continue
        r = {'windows': ['%08x' % (LOAD + a) for a in found], 'program_bytes': len(b)}
        at = found[0]
        cells = {name: literal(b, at + off, reg) for name, (off, reg) in LITS.items()}
        r['cells'] = {name: '%08x' % v for name, v in cells.items()}
        r['cells_reviewed_places'] = all(cells[n] == cells['sentinel'] + d for n, d in CELL_AT.items())
        r['initializer'] = '%08x' % (LOAD + at)
        r['initializer_mod4'] = (LOAD + at) % 4
        r['stub_rts_nop'] = u16(b, at + STUB) == 0x000b and u16(b, at + STUB + 2) == 0x0009
        r['allocate_thunk_bra_nop'] = u16(b, at + ALLOC_THUNK) == 0xa000 and u16(b, at + ALLOC_THUNK + 2) == 9
        r['release_thunk_bra_nop'] = u16(b, at + RELEASE_THUNK) == 0xa000 and u16(b, at + RELEASE_THUNK + 2) == 9
        head = [u16(b, at + RELEASE + 2 * j) for j in range(10)]
        r['release'] = '%08x' % (LOAD + at + RELEASE)
        r['release_mod4'] = (LOAD + at + RELEASE) % 4
        r['release_head_v201_form'] = all(h is None or w == h for w, h in zip(head, HEAD)) and \
            head[1] & 0xff00 == 0x9300
        r['release_mask_literal'] = '%04x' % mov_w(b, at + RELEASE + 2)
        r['release_after_head'] = '%04x' % u16(b, at + RELEASE + 20)
        r['allocate'] = '%08x' % (LOAD + at + ALLOC)
        r['allocate_mask_literal'] = '%04x' % mov_w(b, at + ALLOC + 2)
        r['identity_literals'] = {('+%x' % o): '%08x' % u32(b, at + o) for o in (0x148, 0x14c, 0x150, 0x154, 0x158)}
        r['identity_literals_name_cells'] = [u32(b, at + 0x148), u32(b, at + 0x14c), u32(b, at + 0x150),
                                             u32(b, at + 0x154), u32(b, at + 0x158)] == \
            [cells['begin_cell'], cells['begin_copy_cell'], cells['bytes_cell'], cells['sentinel'],
             cells['cursor_cell']]
        r['release_cursor_literal'] = '%08x' % u32(b, at + 0x264)
        r['pads'] = ['%04x' % u16(b, at + 0x146), '%04x' % u16(b, at + 0x262)]
        code = module_code(b, at)
        r['module_sha256'] = hashlib.sha256(code).hexdigest()
        if reference is None:
            reference = code
        r['module_differs_from_868_at'] = ['+%x' % x for x in range(0, EXTENT, 2) if code[x:x + 2] != reference[x:x + 2]]
        entries = {'initializer': at, 'stub': at + STUB, 'stat': at + STAT, 'allocate_thunk': at + ALLOC_THUNK,
                   'allocate': at + ALLOC, 'release_thunk': at + RELEASE_THUNK, 'release': at + RELEASE,
                   'realloc': at + REALLOC}
        r['references_words_and_bsr_bra'] = refs(b, entries)
        slots = [x for x in range(0, len(b) - 3, 4) if u32(b, x) in forms(LOAD + at)]
        r['slots'] = ['%08x' % (LOAD + x) for x in slots]
        r['calls'] = {('%08x' % (LOAD + x)): calls(b, x, at) for x in slots}
        r['tail_jumps'] = {('%08x' % (LOAD + x)): tail_jumps(b, x) for x in slots}
        sci_row = sci.get(k, {})
        sci_at = None
        for c in sci_row.get('candidates', []):
            sci_at = int(c['at'], 16) - LOAD if isinstance(c, dict) and 'at' in c else sci_at
        r['start_order'] = {}
        for x in slots:
            for c in r['calls']['%08x' % (LOAD + x)]:
                r['start_order'][c['jsr']] = start_order(b, int(c['jsr'], 16) - LOAD, sci_at)
            for t in r['tail_jumps']['%08x' % (LOAD + x)]:
                for z in t['wrapper_callers']:
                    r['start_order'][z] = start_order(b, int(z, 16) - LOAD, sci_at)
        rows[k] = r
    summary = collections.Counter()
    for k, r in rows.items():
        summary[(len(r['windows']), r['cells_reviewed_places'], r['initializer_mod4'], r['release_mod4'],
                 r['release_head_v201_form'], r['release_mask_literal'], r['release_after_head'],
                 r['identity_literals_name_cells'], r['module_sha256'][:16], len(r['slots']))] += 1
    json.dump({'programs': rows, 'near_misses': near}, open(out, 'w'), indent=1, sort_keys=True)
    print('programs with the 1.01 initializer: %d' % len(rows))
    print('(windows, cells at the reviewed places, initializer mod 4, release head mod 4, head in 2.01 form, '
          'mask literal, word after the head, identity literals name the cells, module SHA-256/16, slots)')
    for key, n in sorted(summary.items(), key=lambda kv: -kv[1]):
        print('  %2d %s' % (n, key))
    print('programs with only the first four words: %d %s' % (len(near), sorted(near)))
    for k in sorted(rows):
        r = rows[k]
        print('  %-52s init %s release %s refs %s slots %s' % (k, r['initializer'], r['release'],
              json.dumps(r['references_words_and_bsr_bra'], sort_keys=True), r['slots']))
        for s, cs in sorted(r['calls'].items()):
            for c in cs:
                print('      call: load %s R%d jsr %s delay %s; not admitted %s; start order %s' % (
                    c['load'], c['reg'], c['jsr'], c['delay_slot'], c['not_admitted_in_48_bytes'],
                    json.dumps(r['start_order'].get(c['jsr']), sort_keys=True)))
        for s_, ts in sorted(r['tail_jumps'].items()):
            for t in ts:
                print('      tail jump: load %s jmp %s delay %s wrapper %s called from %s; start order %s' % (
                    t['load'], t['jmp'], t['delay_slot'], t['wrapper'], t['wrapper_callers'],
                    json.dumps([r['start_order'].get(z) for z in t['wrapper_callers']], sort_keys=True)))
        if r['module_differs_from_868_at']:
            print('      module differs from 868 at %s' % r['module_differs_from_868_at'])


main()
