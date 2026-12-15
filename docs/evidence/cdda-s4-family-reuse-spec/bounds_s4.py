# SPDX-License-Identifier: GPL-3.0-only
# S4 spec (docs/cdda-s4-family-reuse-spec.md 6): COLD 40 to COLD 41 today and with S4, by the round 3 diagnosis's
# method and assumptions (its bounds.py: 200 MHz; 0.7 to 1 instruction per cycle; 30 to 60 cycles per operand-cache
# line fill; vector scan 29 instructions a pass, stub scan 20, halfword scans 12 to 16; each whole-image scan reads
# image/32 lines), from its gcov counts (outputs/q2-counts.txt), split as the delivered reader compiles the two
# searches (S4 spec 5.2): the discovery with the pd 1.09 and pd 1.07 initializer scans, the finder without them.
# The diagnosis's host build compiled both with them; gcov adds the two calls' counts of the shared .inc lines.
# usage: python3 -I bounds_s4.py <the diagnosis's outputs/q2-counts.txt>
import re, sys
HZ = 200e6
def counts(prog):
    c = {}
    for line in open(sys.argv[1]):
        if not line.startswith(prog + ' '): continue
        m = re.match(r'\S+ (\S+)\.gcov: +(\d+)\*?: +(\d+):', line)
        if m: c[(m.group(1), int(m.group(3)))] = int(m.group(2))
    return c
def cost(vec, stub, half, scans, image):
    fills = scans * image / 32
    lo = (vec * 29 + stub * 20 + half * 12) / 1.0 + fills * 30
    hi = (vec * 29 + stub * 20 + half * 16) / 0.7 + fills * 60
    return lo / HZ, hi / HZ
print('program: per proof, passes; COLD 40 today (the delivered reader); the second search; the diagnosis\'s figure')
for prog, name in (('206', 'Dave Mirra PAL'), ('207', 'Dave Mirra US'), ('1284', 'Suzuki PAL'), ('1285', 'Suzuki US'),
                   ('425', 'F1 Racing Championship')):
    c = counts(prog)
    vec = c.get(('native_sdk_sci_route.c', 157), 0)          # the discovery's vector scan (one call)
    image = 4 * vec
    full = c.get(('native_sdk_sci_route.c', 211), 0)         # the full family's initializer scan (one call)
    stub = c.get(('native_sdk_sci_family.inc', 293), 0) // 2  # the early stub scan, per call (both calls)
    rev = c.get(('native_sdk_sci_family.inc', 312), 0) // 2   # the reviewed initializer scan, per call
    loop = c.get(('native_sdk_sci_family.inc', 322), 0) // 2  # pd 1.09's: the discovery only, in the reader
    unr = c.get(('native_sdk_sci_family.inc', 333), 0) // 2   # pd 1.07's: the discovery only, in the reader
    if stub:   # early family
        d = (vec, stub, rev + loop + unr, 5); f = (vec, stub, rev, 3)
    else:      # full family: no early code; both searches scan the vector prefix and the initializer
        d = (vec, 0, full, 2); f = (vec, 0, full, 2)
    today = cost(d[0] + f[0], d[1] + f[1], d[2] + f[2], d[3] + f[3], image)
    second = cost(f[0], f[1], f[2], f[3], image)
    diag = cost(2 * vec, 2 * stub, 2 * (rev + loop + unr) if stub else 2 * full, 10 if stub else 4, image)
    print('%-22s image %d bytes; discovery %d scans, second search %d scans' % (name, image, d[3], f[3]))
    print('    COLD 40 today %.2f to %.2f s; S4 removes %.2f to %.2f s (%d of %d scans); leaves %.2f to %.2f s'
          % (today[0], today[1], second[0], second[1], f[3], d[3] + f[3], today[0] - second[0], today[1] - second[1]))
    print('    the diagnosis counted both searches with the pd 1.07/1.09 scans: %.2f to %.2f s' % diag)
