# SPDX-License-Identifier: GPL-3.0-only
# S4 spec step 0 (docs/cdda-s4-family-reuse-spec.md 7): write program images to stdout for family_reuse.c, which
# opens no game file. One record per program: a line "<id> <file bytes> <executable bytes>", then the file's bytes.
# The executable bytes are the file's, except for the two late rows that name a zero-tail prefix (Dave Mirra PAL
# and US: the late table's sizes). Programs are the corpus's games/<id>-*/ folders; the boot file is named by IP.BIN.
# usage: python3 -I feed_all.py <corpus> [id ...]     (no id: every program, in id order)
import os, sys
C = sys.argv[1]; want = set(sys.argv[2:])
PREFIX = {'206': 3712448, '207': 3755200}
G = os.path.join(C, 'games')
dirs = sorted((d for d in os.listdir(G) if d.split('-', 1)[0].isdigit()), key=lambda d: int(d.split('-', 1)[0]))
out = sys.stdout.buffer
for d in dirs:
    k = d.split('-', 1)[0]
    if want and k not in want: continue
    p = os.path.join(G, d)
    try:
        name = open(os.path.join(p, 'IP.BIN'), 'rb').read(0x70)[0x60:0x70].decode('ascii', 'replace').strip()
        b = open(os.path.join(p, name), 'rb').read()
    except OSError:
        sys.stderr.write('skip %s (no IP.BIN or boot file)\n' % k); continue
    exe = PREFIX.get(k, len(b))
    if exe > len(b): exe = len(b)
    out.write(b'%s %d %d\n' % (k.encode(), len(b), exe)); out.write(b)
