# SPDX-License-Identifier: GPL-3.0-only
# Write one program's bytes to stdout for q2_counts (which opens no game file):
# a header line "<file bytes> <executable bytes>", then the file.
# usage: python3 -I feed.py <corpus> <id number> [executable bytes] | q2_counts
import sys, os
C, k = sys.argv[1], sys.argv[2]
D = [d for d in os.listdir(os.path.join(C, 'games')) if d.startswith(k + '-')]
assert len(D) == 1, D
d = os.path.join(C, 'games', D[0])
name = open(os.path.join(d, 'IP.BIN'), 'rb').read(0x70)[0x60:0x70].decode('ascii', 'replace').strip()
b = open(os.path.join(d, name), 'rb').read()
exe = int(sys.argv[3]) if len(sys.argv) > 3 else len(b)
sys.stdout.buffer.write(b'%d %d\n' % (len(b), exe) + b)
