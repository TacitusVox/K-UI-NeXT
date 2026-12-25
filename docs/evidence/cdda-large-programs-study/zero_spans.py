# SPDX-License-Identifier: GPL-3.0-only
"""Where a program is empty: runs of zero bytes of at least MIN bytes, and the sum of bytes that are not in one.
usage: B2_CORPUS=... python3 -I zero_spans.py MIN ID..."""
import os, re, sys
root = os.environ['B2_CORPUS'] + '/games'; least = int(sys.argv[1], 0)
for i in sys.argv[2:]:
    d = [x for x in os.listdir(root) if x.split('-')[0] == i][0]
    ip = open('%s/%s/IP.BIN' % (root, d), 'rb').read()
    b = open('%s/%s/%s' % (root, d, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
    spans = [(m.start(), m.end()) for m in re.finditer(rb'\0{%d,}' % least, b)]
    zero = sum(e - s for s, e in spans)
    print(d, len(b), 'bytes;', len(spans), 'runs of zeros of %d or more, %d bytes; the rest %d' % (least, zero, len(b) - zero))
    for s, e in sorted(spans, key=lambda x: x[0] - x[1])[:14]:
        print('   %08X-%08X %9d' % (0x8c010000 + s, 0x8c010000 + e, e - s))
