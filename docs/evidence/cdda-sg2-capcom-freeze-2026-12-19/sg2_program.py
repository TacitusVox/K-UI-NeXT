# SPDX-License-Identifier: GPL-3.0-only
"""Star Gladiator 2 (J T1204M, trial 6107181): the game code on the path from
the health screen to the Capcom logo, read on the host. Prints addresses,
values, counts and short mnemonics only.
usage: python3 -I -B sg2_program.py BUNDLE   (BUNDLE/games/<row>/...)"""
import hashlib, json, os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sg2common as C  # noqa: E402

corpus = sys.argv[1]
J = C.load(corpus, 'J'); T = C.load(corpus, 'T')
out = []
P = out.append
P('# inputs')
for k, img in (('J', J), ('T', T)):
    P('%s 1ST_READ.BIN bytes %d crc32 %08X sha256 %s' % (k, img.size, img.crc, img.sha))

P('')
P('# 1. stack base: IP.BIN bootstrap literal 8C00E0F4 (IP loads at 8C008000)')
for k in ('J', 'T'):
    ip = open(os.path.join(C.row_dir(corpus, k), 'IP.BIN'), 'rb').read()
    P('%s IP.BIN crc32 %08X; word at 8C00E0F4 = %08X' % (k, zlib.crc32(ip) & 0xffffffff,
      struct.unpack_from('<I', ip, 0xE0F4 - 0x8000)[0]))

P('')
P('# 2. boot mode (J 8C866C00) state 1: card check loop, then the health screen loop')
C.excerpt(J, 0x8C866D36, 0x8C866D6E, out)
P('# health screen (J 8C8A2280): state 1 counts to 0x258, state 2 to 0xBB8 or Start (0x800)')
P('  @8C8A22E0 = %04X (%d frames)   @8C8A23A0 = %04X (%d frames)   @8C8A23A2 = %04X' % (
    J.h16(0x8C8A22E0), J.h16(0x8C8A22E0), J.h16(0x8C8A23A0), J.h16(0x8C8A23A0), J.h16(0x8C8A23A2)))
C.excerpt(J, 0x8C8A22B0, 0x8C8A22C2, out)
C.excerpt(J, 0x8C8A2300, 0x8C8A232C, out)
total = J.h16(0x8C8A22E0) + J.h16(0x8C8A23A0)
P('  longest health screen without Start: %d + %d = %d frames = %.1f s at 60 Hz' % (
    J.h16(0x8C8A22E0), J.h16(0x8C8A23A0), total, total / 60.0))

P('')
P('# 3. mode 2 (J 8C860200): first sub-screen 7 if (8C5F19E0+12)==1, else 2; sub-screen table')
C.excerpt(J, 0x8C860236, 0x8C860246, out)
C.excerpt(J, 0x8C860280, 0x8C860282, out)
for sub, sj, st in ((3, 0x8C86046C, 0x8C8603CC), (2, 0x8C860470, 0x8C8603D0), (5, 0x8C860474, 0x8C8603D4),
                    (7, 0x8C860478, 0x8C8603D8), ('6/other', 0x8C86047C, 0x8C8603DC)):
    P('  sub-screen %s -> J %08X  T %08X' % (sub, C.word(J, sj), C.word(T, st)))

P('')
P('# 4. the Capcom logo (J 8C861A20) loads its overlay through the loader')
s = C.word(J, 0x8C861AF8)
P('  slot 8C861AF8 = %08X -> "%s"' % (s, J.d[s - J.base:s - J.base + 16].split(b'\0')[0].decode()))
for k, img, ld in (('J', J, 0x8C85E5D8), ('T', T, 0x8C85E538)):
    calls = []
    pc = ld
    while pc < ld + 0x40:
        op = img.h16(pc)
        if (op & 0xF000) == 0xD000:
            lit = ((pc + 4) & ~3) + (op & 0xFF) * 4
            v = C.word(img, lit)
            if 0x8C800000 <= v < 0x8C900000: calls.append('%08X' % v)
        if op == 0x000B: break
        pc += 2
    P('  %s loader %08X calls in order: %s' % (k, ld, ' '.join(calls)))
P('  (8C806AB0 drive-ready wait; then open, size, read, close; return values not checked)')
for k, img, a in (('J', J, 0x8C861A56), ('T', T, 0x8C8619C0)):
    P('  %s overlay destination: literal %08X' % (k, C.word(img, ((a + 4) & ~3) + (img.h16(a) & 0xFF) * 4)))
P('# the logo, state 2: Ninja teardown, then sub-screen 3 (@8C5F19E0 = 3), the first screen after the logo')
C.excerpt(J, 0x8C861B40, 0x8C861B56, out)

P('')
P('# 5. drive-ready wait 8C806AB0 (same bytes in J and T: %s)' % (
    J.d[0x8C806AB0 - J.base:0x8C806AEC - J.base] == T.d[0x8C806AB0 - T.base:0x8C806AEC - T.base]))
C.excerpt(J, 0x8C806AB0, 0x8C806AEC, out)
P('  literals: r12 %08X (+88 status request) r11 %08X (+52 status handle) r13 %08X (get stat) r10 %08X (+84 drive status)' % (
    C.word(J, 0x8C806B3C), C.word(J, 0x8C806B38), C.word(J, 0x8C806B40), C.word(J, 0x8C806B34)))
P('# get stat J 8C8C57A4: returns handle+80 (no server call)')
C.excerpt(J, 0x8C8C57A4, 0x8C8C57BC, out)
IFJ = C.iface_table(J); IFT = C.iface_table(T)
P('  gdFs interface table J %08X T %08X' % (IFJ, IFT))
for off in (52, 72, 84, 88, 92, 100):
    P('    +%-3d J %08X  T %08X' % (off, C.word(J, IFJ + off), C.word(T, IFT + off)))

P('')
P('# 6. gdFsRead J 8C8C531E: request retried up to 0x4E20 times with a 0xC350-loop delay, then the wait')
P('  @8C8C53FE = %04X (%d)  @8C8C5400 = %08X (%d)' % (J.h16(0x8C8C53FE), J.h16(0x8C8C53FE), C.word(J, 0x8C8C5400), C.word(J, 0x8C8C5400)))
P('# wait J 8C8C50FC: server, then status; no growth of handle+24 for 0x4B0 ticks of @8C7CC560 -> -21')
C.excerpt(J, 0x8C8C510A, 0x8C8C511C, out)
C.excerpt(J, 0x8C8C5146, 0x8C8C5168, out)
P('# the tick: the gdFs V-blank callback J 8C8C40BC adds 1 (and runs the server when mode != 1)')
C.excerpt(J, 0x8C8C40BC, 0x8C8C40D2, out)

P('')
P('# 7. gdFsClose J 8C8C51F4: status 2, 3 or 4 (busy) -> stop J 8C8C57D2')
C.excerpt(J, 0x8C8C51FE, 0x8C8C5220, out)
P('# stop, first loop: calls the server directly while status is 2 or 4 (until +64 == 1 or a time limit)')
C.excerpt(J, 0x8C8C581C, 0x8C8C5858, out)
P('# stop, then: GD function at driver+20 with the request id (+60), then the wait (8C8C50FC)')
C.excerpt(J, 0x8C8C58AE, 0x8C8C58D2, out)
DRV = 0x8C0A0ED0
P('  J driver table %08X: +20 = %08X  +64 = %08X' % (DRV, C.word(J, DRV + 20), C.word(J, DRV + 64)))
C.excerpt(J, 0x8C8D1A30, 0x8C8D1A34, out)
for w in (0x8C8BC068, 0x8C8BC090, 0x8C8BC108):
    P('  wrapper %08X: r7 = %d (literal %08X), jumps through @8C0000BC' % (
        w, C.word(J, ((w + 2 + 4) & ~3) + (J.h16(w + 2) & 0xFF) * 4), ((w + 2 + 4) & ~3) + (J.h16(w + 2) & 0xFF) * 4))
P('  (r7 0 = request, 2 = exec server, 8 = abort)')
P('# the trial: same shapes, 0x100 lower (stop %08X..)' % 0x8C8C56D2)
P('  T stop loop words equal J: %s; T abort/wait words equal J: %s' % (
    T.d[0x8C8C571C - T.base:0x8C8C574A - T.base] == J.d[0x8C8C581C - J.base:0x8C8C584A - J.base],
    T.d[0x8C8C57AE - T.base:0x8C8C57CE - T.base] == J.d[0x8C8C58AE - J.base:0x8C8C58CE - J.base]))

P('')
P('# 8. the exec wrapper (driver+64) and the pages\' PR')
tdrv = None
for a in range(0x8C0A0000, 0x8C0A2000, 4):
    if C.word(T, a) == 0x8C8D1A62 and C.word(T, a - 64 + 20) == 0x8C8D1930:
        tdrv = a - 64
P('  T driver table %s: +64 = %08X' % ('%08X' % tdrv if tdrv else 'not found', C.word(T, tdrv + 64) if tdrv else 0))
for k, img, a in (('J', J, 0x8C8D1B62), ('T', T, 0x8C8D1A62)):
    P('  %s exec wrapper:' % k)
    C.excerpt(img, a, a + 8, out)
    P('    -> returns to %08X' % (a + 8))
P('  J page PR as transcribed, 8C8D186A, lies in:')
C.excerpt(J, 0x8C8D1862, 0x8C8D186E, out)

P('')
P('# 9. +88 and +92 issue a GD request before their exec (driver+60 and driver+40)')
C.excerpt(J, 0x8C8C4B06, 0x8C8C4B10, out)
C.excerpt(J, 0x8C8C4BFA, 0x8C8C4C02, out)

P('')
P('# 10. disc layout (startup-info.json, the bundler\'s file list; GDI LBA)')
for k in ('J', 'T'):
    d = json.load(open(os.path.join(C.row_dir(corpus, k), 'startup-info.json')))
    inv = {e['path']: e for e in d['inventory']}
    tr = d['tracks']
    P('%s: tracks %d; files %d; track 3 %d-%d; last track %d starts %d ends %d; track file bytes: t3 %d, last %d' % (
        k, len(tr), len(inv), tr[2]['start_lba'], tr[2]['end_lba'], tr[-1]['number'], tr[-1]['start_lba'],
        tr[-1]['end_lba'], tr[2]['file_bytes'], tr[-1]['file_bytes']))
    for name in ('CAP_LOGO.BIN', 'CAPCOM.ADX', 'BT_WARN.PVR', '1ST_READ.BIN'):
        e = inv.get(name)
        P('   %-14s %s' % (name, 'lba %d bytes %d' % (e['lba'], e['bytes']) if e else 'absent'))
    cl = sorted((e['lba'], p, e['bytes']) for p, e in inv.items() if p.upper().startswith('CAPLOGO/'))
    P('   CAPLOGO/: %d files, lba %d..%d' % (len(cl), cl[0][0], cl[-1][0]))
print('\n'.join(out))
