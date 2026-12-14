# SPDX-License-Identifier: GPL-3.0-only
# The arithmetic behind diagnosis.md's time bounds [estimate]. Inputs:
#  - outputs/q2-counts.txt: loop passes of the stage's own C (gcov) [count];
#  - per-pass instructions and memory accesses read from the delivered
#    reader's linked code (outputs/linked-reader.txt) [code];
#  - outputs/timing-rates.txt: K-UI's console rates from earlier builds;
#  - assumptions, named below: 200 MHz; 15 to 30 cycles per uncached read
#    (docs/cdda-unreal-round-2-delivery.md, not measured on this console);
#    10 to 20 cycles per uncached write; 0.7 to 1 instruction per cycle;
#    30 to 60 cycles per operand-cache line fill.
# usage: python3 -I bounds.py <outputs dir>
import sys, os, re
O = sys.argv[1]
HZ = 200e6
def counts(prog):
    c = {}
    for line in open(os.path.join(O, 'q2-counts.txt')):
        if not line.startswith(prog + ' '): continue
        m = re.match(r'\S+ (\S+)\.gcov: +(\d+)\*?: +(\d+):', line)
        if m: c[(m.group(1), int(m.group(3)))] = int(m.group(2))
    return c
def rate(k):
    for line in open(os.path.join(O, 'timing-rates.txt')):
        m = re.match(r'median %s: ([\d.]+) ms per KiB' % k, line)
        if m: return float(m.group(1))
def s(lo, hi): return '%.2f to %.2f s' % (lo, hi)
print('== The stage: the zero-tail check (kui_vmu_native_program_zero_tail)')
for prog in ('206', '207'):
    c = counts(prog)
    tail, words, halves = c[('vmu_native_program.c', 135)], c[('vmu_native_program.c', 139)], c[('vmu_native_program.c', 147)]
    # linked loops: tail 7 instructions + 1 read; word 36 + 8 reads + 4 writes;
    # halfword 53 + 11 reads (the common path of each).
    lo = tail * (7 + 15) + words * (36 + 8 * 15 + 4 * 10) + halves * (53 + 11 * 15)
    hi = tail * (7 + 30) + words * (36 + 8 * 30 + 4 * 20) + halves * (53 + 11 * 30)
    cached = tail * 8 + words * 45 + halves * 55
    print('%s: passes tail %d, words %d, halfwords %d; operand cache off %s; on, about %.2f s'
          % (prog, tail, words, halves, s(lo / HZ, hi / HZ), cached / HZ))
print('== At the heap call: COLD 40 to COLD 41 (two whole-image family proofs)')
for prog in ('206', '207', '1284', '1285', '425'):
    c = counts(prog)
    vec = c.get(('native_sdk_sci_route.c', 157), 0) + c.get(('native_sdk_sci_family.c', 34), 0)
    init = c.get(('native_sdk_sci_route.c', 211), 0) + c.get(('native_sdk_sci_family.c', 66), 0)
    stub = c.get(('native_sdk_sci_family.inc', 293), 0)
    half = sum(c.get(('native_sdk_sci_family.inc', k), 0) for k in (312, 322, 333))
    # vector scan 29 instructions a pass (linked), stub scan about 20,
    # halfword scans 12 to 16; line fills: each whole-image pass reads
    # image_bytes/32 lines (vector scan bytes = 4 * passes).
    image = 4 * c.get(('native_sdk_sci_route.c', 157), 0)
    scans = 2 * (1 + (1 if stub else 0) + (3 if half else 0) + (1 if init else 0))
    fills = scans * image / 32
    ilo = vec * 29 + stub * 20 + (half + init) * 12
    ihi = vec * 29 + stub * 20 + (half + init) * 16
    lo = ilo / 1.0 + fills * 30
    hi = ihi / 0.7 + fills * 60
    print('%s: vector passes %d, stub %d, halfword %d, initializer %d; %d whole-image scans; %s'
          % (prog, vec, stub, half, init, scans, s(lo / HZ, hi / HZ)))
print('== K-UI before the bootstrap (rates: medians of outputs/timing-rates.txt)')
r, h, crc, d = rate('read'), rate('sha'), rate('crc'), rate('disc')
for prog, whole, prefix in (('206', 3843492, 3712448), ('207', 3886244, 3755200)):
    kw, kp = whole / 1024, prefix / 1024
    print('%s: every launch of this size: read %.1f s, SHA-256 %.1f s, CRC-32 %.2f s' % (prog, kw * r / 1e3, kw * h / 1e3, kw * crc / 1e3))
    c = counts(prog)
    check = (c[('vmu_native_program.c', 135)] * 8 + c[('vmu_native_program.c', 139)] * 45 +
             c[('vmu_native_program.c', 147)] * 55) / HZ
    print('    zero-tail rows only: the zero-tail check about %.1f s (caches on); a second SHA-256 of the prefix %.1f s;'
          % (check, kp * h / 1e3))
    print('    and full discovery, as the record is not stored: %.1f s at the median rate, %.1f s at 2.5 ms per KiB'
          % (kp * d / 1e3, kp * 2.5 / 1e3))
