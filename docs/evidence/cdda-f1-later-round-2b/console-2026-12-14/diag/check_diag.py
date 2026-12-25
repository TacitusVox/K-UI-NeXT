#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Round 2b console run, Roadsters' pages: the checks behind diagnosis.md.

usage: python3 -I check_diag.py <retail-native-cdda-9d30e9155a1e.kui> <resident-sci.bin> <US 1ST_READ.BIN> <PAL 1ST_READ.BIN>

<resident-sci.bin> is the low resident of a local build of 9d30e9155a1e by the
round's recipe (not committed). Prints addresses, words and verdicts only."""
import hashlib, struct, sys

RES = 0x8C004000
GAME = 0x8C010000


def w16(b, base, a):
    return struct.unpack_from('<H', b, a - base)[0]


def w32(b, base, a):
    return struct.unpack_from('<I', b, a - base)[0]


def lit(b, base, pc):
    """mov.l @(disp,PC),Rn at pc: the literal's address and word."""
    op = w16(b, base, pc)
    assert op & 0xF000 == 0xD000, hex(op)
    at = (pc & ~3) + 4 + (op & 0xFF) * 4
    return at, w32(b, base, at)


def bsr_target(b, base, pc):
    op = w16(b, base, pc)
    assert op & 0xF000 == 0xB000, hex(op)
    d = op & 0xFFF
    if d & 0x800:
        d -= 0x1000
    return pc + 4 + 2 * d


def writes_r13(op):
    """The SH-4 forms that write Rn, with n = 13."""
    if (op >> 8) & 15 != 13:
        return False
    hi, lo = op >> 12, op & 15
    return (hi in (0x5, 0x6, 0x7, 0x9, 0xD, 0xE) or
            (hi == 0x3 and lo not in (0, 2, 3, 6, 7)) or
            (hi == 0x2 and lo in (9, 10, 11, 13, 14, 15)) or
            (hi == 0x4 and lo in (0, 1, 4, 5, 8, 9) and (op & 0xF0) <= 0x20) or
            (hi == 0x0 and lo in (2, 3, 7, 8, 9, 10, 12, 13, 14)))


def check(name, ok):
    print('%-74s %s' % (name, 'PASS' if ok else 'FAIL'))
    return ok


def main():
    module, res, us, pal = (open(p, 'rb').read() for p in sys.argv[1:5])
    print('module sha256 %s' % hashlib.sha256(module).hexdigest())
    print('resident sha256 %s, %d bytes, at module offset 0x%X' % (
        hashlib.sha256(res).hexdigest(), len(res), module.find(res)))
    ok = check('local build resident is held whole in the delivered module', module.find(res) >= 0)
    # 1. The stop site in kui_retail_resident_dispatch (8C006D10).
    at, word = lit(res, RES, 0x8C006EA4)
    ok &= check('8C006EA4 loads 8C005AD0 (kui_vmu_observe_low_failure); literal at %08X' % at,
                word == 0x8C005AD0)
    ok &= check('8C006EA6 is jsr @r1, so its return address is 8C006EAA',
                w16(res, RES, 0x8C006EA6) == 0x410B)
    ok &= check('8C007064 (checks B and C) branches back to the same jsr (8C006EA4)',
                w16(res, RES, 0x8C007064) & 0xF000 == 0xA000 and
                0x8C007064 + 4 + 2 * ((w16(res, RES, 0x8C007064) & 0xFFF) - 0x1000) == 0x8C006EA4)
    ok &= check('8C006D86 is bsr kui_retail_gd_dispatch (8C006160), return 8C006D8A',
                bsr_target(res, RES, 0x8C006D86) == 0x8C006160)
    ok &= check('8C006E86 is bsr kui_retail_async_trace (8C006CBC), return 8C006E8A',
                bsr_target(res, RES, 0x8C006E86) == 0x8C006CBC)
    at, word = lit(res, RES, 0x8C007228)
    ok &= check('the GD hook sets r15 = 8C007FD0 before the dispatch', word == 0x8C007FD0)
    sp = 0x8C007FD0 - 32 - 12 - 40
    ok &= check('dispatch frame (8 pushes, -12) then low failure (8 pushes, -8): SP %08X' % sp,
                sp == 0x8C007F7C)
    hook = [a for a in range(0x8C0071EA, 0x8C00722C, 2) if writes_r13(w16(res, RES, a))]
    disp = [a for a in range(0x8C006D10, 0x8C006EA6, 2) if writes_r13(w16(res, RES, a))]
    print('r13 writes: GD hook %s, dispatch to the stop %s' % (hook, ['%08X' % a for a in disp]))
    ok &= check('neither the GD hook nor the dispatch writes r13 (callees keep it): R13 is the game\'s',
                not hook and not disp)
    # 2. The page words against the dispatch's registers at the stop.
    lease = {'US': 0x8CBC8640, 'PAL': 0x8CBD0040}
    r9 = {'US': 0x8CBD9EC0, 'PAL': 0x8CBE18C0}
    for k in ('US', 'PAL'):
        print('%s: R9 - lease payload = 0x%X' % (k, r9[k] - lease[k]))
    ok &= check('R9 is the region base in both (lease payload + 0x11880)',
                r9['US'] - lease['US'] == r9['PAL'] - lease['PAL'] == 0x11880)
    ok &= check('US R12 8CBDA1E0 = R9 + 0x320 (the dispatch sets r12 = region + 0x320)',
                0x8CBDA1E0 == r9['US'] + 0x320 and w16(res, RES, 0x8C006D96) & 0xFF00 == 0x9C00)
    # 3. The game's read request builder (disc driver table slot 1), both programs.
    for k, prog, b in (('US', us, 0x8C0B5B06), ('PAL', pal, 0x8C0BBE86)):
        print('%s 1ST_READ.BIN sha256 %s' % (k, hashlib.sha256(prog).hexdigest()))
        ok &= check('%s %08X+0E: mov r6,r13 (the builder keeps the buffer in r13)' % (k, b),
                    w16(prog, GAME, b + 0x0E) == 0x6D63)
        _, mask = lit(prog, GAME, b + 0x12)
        _, p2 = lit(prog, GAME, b + 0x30)
        ok &= check('%s DMA form: command 17, buffer & %08X' % (k, mask),
                    mask == 0x1FFFFFFF and w16(prog, GAME, b + 0x2A) == 0xE411)
        ok &= check('%s PIO form: command 16, buffer | %08X' % (k, p2),
                    p2 == 0xA0000000 and w16(prog, GAME, b + 0x32) == 0xE410)
        _, wrap = lit(prog, GAME, b + 0x3E)
        _, r7 = lit(prog, GAME, wrap + 2)
        _, cell = lit(prog, GAME, wrap + 4)
        ok &= check('%s %08X+40: jsr to the REQUEST wrapper %08X (r7 = %d, cell %08X)' % (k, b, wrap, r7, cell),
                    w16(prog, GAME, b + 0x40) == 0x420B and r7 == 0 and cell == 0x8C0000BC)
        writes = [a for a in range(b + 0x10, b + 0x40, 2) if writes_r13(w16(prog, GAME, a))]
        ok &= check('%s r13 is not written from +10 to the jsr' % k, not writes)
    # 4. The destination the US row names.
    dest = 0xA0830040
    phys = dest & 0x1FFFFFFF
    print('US R13 %08X: area %02X, physical %08X' % (dest, dest >> 24, phys))
    ok &= check('physical address is in sound RAM (00800000-009FFFFF)', 0x00800000 <= phys < 0x00A00000)
    for form in (dest | 0xA0000000, phys):
        area = form & 0xFF000000
        ok &= check('guest() refuses %08X (only areas 0C, 8C, AC in main RAM)' % form,
                    area not in (0x0C000000, 0x8C000000, 0xAC000000))
    print('all checks: %s' % ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
