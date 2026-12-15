# SPDX-License-Identifier: GPL-3.0-only
# Time arithmetic for docs/evidence/cdda-cold40-dave-mirra-diagnosis [estimate].
# Inputs: the gcov pass counts of c40_run.sh (outputs/counts-*.txt) [count]; the
# per-pass instructions and uncached accesses of each scan's common path, read
# from the delivered reader's linked stage (75805fbde542, rebuilt byte for byte;
# outputs/loops.txt) [code]; the zero-tail check's per-pass costs and counts
# from the round 3 diagnosis (bounds.py, q2-counts.txt) and its console time
# (S1 baseline, M3 - M2) [record, console]; assumptions named below.
# usage: python3 -I bounds_c40.py counts.txt [counts.txt ...]
import sys, re
HZ = 200e6
# (file, line) -> (name, instructions, uncached reads, uncached writes) per pass,
# for the TU that runs it: 'route' = the discovery, 'family' = the finder.
LOOPS = {
    ('route', 'native_sdk_sci_route.c', 157): ('discovery vector prefix (4-byte)', 29, 5, 0),
    ('route', 'native_sdk_sci_family.inc', 293): ('discovery early stub (4-byte)', 29, 5, 0),
    ('route', 'native_sdk_sci_family.inc', 312): ('discovery reviewed initializer (2-byte)', 18, 3, 0),
    ('route', 'native_sdk_sci_family.inc', 322): ('discovery loop initializer (2-byte)', 21, 4, 0),
    ('route', 'native_sdk_sci_family.inc', 333): ('discovery unrolled initializer (2-byte)', 18, 3, 0),
    ('route', 'native_sdk_sci_route.c', 211): ('discovery full-family initializer (2-byte)', 18, 3, 0),
    ('family', 'native_sdk_sci_family.c', 34): ('finder vector prefix (4-byte)', 32, 7, 1),
    ('family', 'native_sdk_sci_family.inc', 293): ('finder early stub (4-byte)', 32, 7, 0),
    ('family', 'native_sdk_sci_family.inc', 312): ('finder reviewed initializer (2-byte)', 19, 5, 0),
    ('family', 'native_sdk_sci_family.c', 66): ('finder full-family initializer (2-byte)', 19, 5, 0),
}
def load(paths):
    c = {}
    for p in paths:
        for line in open(p):
            m = re.match(r'(\S+) (route|family)\.gcda##(\S+)\.gcov (\d+) (\d+)$', line.strip())
            if m: c.setdefault(m.group(1), {})[(m.group(2), m.group(3), int(m.group(4)))] = int(m.group(5))
    return c
def cost(rows, finder=True):
    I = D = W = lines = 0
    for key, (name, i, d, w) in LOOPS.items():
        if key[0] == 'family' and not finder: continue
        n = rows.get(key, 0)
        if not n: continue
        I += n * i; D += n * d; W += n * w
        step = 4 if '4-byte' in name else 2
        lines += n * step / 32
    return I, D, W, lines
def s(lo, hi): return '%5.2f to %5.2f s' % (lo / HZ, hi / HZ)
# Calibration: the zero-tail check (relay, CCR 0x908: instruction cache on,
# operand cache off). Diagnosis counts on 206: tail 131,041 passes (7 instr,
# 1 read), words 928,113 (36, 8 reads, 4 writes), halfwords 1,856,225 (53, 11).
ZI = 131041 * 7 + 928113 * 36 + 1856225 * 53
ZR = 131041 + 928113 * 8 + 1856225 * 11
ZW = 928113 * 4
print('== Calibration: the zero-tail check, operand cache off (console M3 - M2, 3 to 4 s on the four videos)')
for t in (3.0, 4.0):
    for ipc in (1.0, 0.7):
        r = (t * HZ - ZI / ipc) / (ZR + ZW * 2 / 3)
        print('  %.0f s at %.1f instr/cycle -> %.1f cycles per uncached read (writes 2/3 of that)' % (t, ipc, r))
print('  The range used below: R = 15 to 30 cycles per uncached read (the earlier documents\' assumption);')
print('  the calibration above gives about 13 to 22.')
counts = load(sys.argv[1:])
print()
print('== COLD 40 to COLD 41 per program: passes of the delivered scans, and time under each cache state')
print('   cached: 0.7 to 1 instr/cycle, 30 to 60 cycles per 32-byte line fill of the image')
print('   operand cache off only: + R per uncached data read (R 15 to 30), writes 10 to 20')
print('   both caches off: + one uncached 32-bit fetch per two instructions, also R')
for pid, finder in (('206', True), ('207', True), ('1284', True), ('1285', True), ('425', True), ('1399', False), ('1232', False)):
    rows = counts.get(pid)
    if not rows: continue
    I, D, W, L = cost(rows, finder)
    lo_c, hi_c = I + L * 30, I / 0.7 + L * 60
    lo_o, hi_o = I + D * 15 + W * 10, I / 0.7 + D * 30 + W * 20
    lo_b, hi_b = I * (1 + 15 / 2) + D * 15 + W * 10, I * (1 / 0.7 + 30 / 2) + D * 30 + W * 20
    print('%-5s %s: %.1f M instructions, %.1f M data reads, %.2f M writes' % (
        pid, 'discovery + finder (waiting route)' if finder else 'discovery only (binds; no finder)', I / 1e6, D / 1e6, W / 1e6))
    print('      caches on %s | operand cache off %s | both off %s' % (s(lo_c, hi_c), s(lo_o, hi_o), s(lo_b, hi_b)))
    if finder:
        fr = {k: v for k, v in rows.items() if k[0] == 'family'}
        fI, fD, fW, fL = cost(fr)
        print('      the finder alone (what S4 removes): %.1f M instructions, %.1f M reads; caches on %s | both off %s' % (
            fI / 1e6, fD / 1e6, s(fI + fL * 30, fI / 0.7 + fL * 60),
            s(fI * 8.5 + fD * 15 + fW * 10, fI * (1 / 0.7 + 15) + fD * 30 + fW * 20)))
print()
print('== What the console\'s 18 s implies for Dave Mirra PAL (206), both caches off')
rows = counts['206']; I, D, W, L = cost(rows)
for t in (17.0, 19.0):
    for r in (13.0, 22.0):
        f = (t * HZ - D * r - W * r * 2 / 3) / I
        print('  %.0f s with R = %.0f: %.1f cycles per instruction fetched uncached' % (t, r, f))
fr = {k: v for k, v in rows.items() if k[0] == 'family'}
fI, fD, fW, fL = cost(fr)
print('  The same fit split between the two searches (what S4 alone would remove is the finder):')
for t in (17.0, 19.0):
    for r in (13.0, 22.0):
        f = (t * HZ - D * r - W * r * 2 / 3) / I
        ft = (fI * f + fD * r + fW * r * 2 / 3) / HZ
        print('  %.0f s, R = %.0f: finder %.2f s, discovery %.2f s' % (t, r, ft, t - ft))
