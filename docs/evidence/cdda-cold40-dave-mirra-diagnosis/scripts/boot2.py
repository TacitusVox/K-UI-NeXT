# SPDX-License-Identifier: GPL-3.0-only
# For each program: the SHA-256 of its IP.BIN bootstrap 2 area (0x6000..0x8000,
# run at 8C00E000), whether that area holds the routine "CCR = 0" (mov.l
# @(disp,PC) of FF00001C into R2, mov #0,R3, rts, mov.l R3,@R2) and the
# entry the bootstrap jumps to (its word at 8C00E004). Only digests and
# addresses are printed. usage: python3 -I boot2.py <corpus> <id> ...
import sys, os, hashlib, struct
C = sys.argv[1]
for k in sys.argv[2:]:
    d = [x for x in os.listdir(os.path.join(C, 'games')) if x.startswith(k + '-')][0]
    ip = open(os.path.join(C, 'games', d, 'IP.BIN'), 'rb').read()
    b2 = ip[0x6000:0x8000]
    off = b2.find(bytes.fromhex('01d200e30b003222'))
    lit = struct.unpack_from('<I', b2, off + 8)[0] if off >= 0 else None
    entry = struct.unpack_from('<I', b2, 4)[0]
    print('%-5s boot2 %s ccr0_routine %s entry %08x' % (k, hashlib.sha256(b2).hexdigest()[:16],
          ('8c%06x->%08x' % (0xe000 + off, lit)) if off >= 0 else 'none', entry))
