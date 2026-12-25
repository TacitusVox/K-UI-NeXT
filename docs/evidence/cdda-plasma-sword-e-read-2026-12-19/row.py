# SPDX-License-Identifier: GPL-3.0-only
# Plasma Sword (E), T7005D 50: the facts this read rests on, each checked in
# the program at the address named, and the second-start row a reader would
# carry, checked as the stage's start-row proof checks it
# (src/loader/native_heap_restart_stage.inc: native_start_ok and
# native_restart_init_holds with KUI_NATIVE_HEAP_RESTART_DIRECT), on the
# program as read and again with design M's six edits applied in memory.
# Prints addresses, sizes, counts and yes/no only.
# usage: python3 -I -B row.py PROGRAM
import os, sys, struct, hashlib, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target
from flow import walk
raw = open(sys.argv[1], 'rb').read()
yes = lambda c: 'yes' if c else 'NO'
print('program: %d bytes, CRC-32 %08X, SHA-256 %s' % (len(raw), zlib.crc32(raw) & 0xffffffff, hashlib.sha256(raw).hexdigest()))
# Design M's edits for 890 (docs/cdda-sg2-plasma-study.md 6.1): (offset, expected, new).
M = ((0x7f6fa0, 0x7000, 0x5000), (0x7f6fa2, 0x0017, 0x0016), (0x85368c, 0x0900, 0x3f40),
     (0x85368e, 0x0900, 0x8c92), (0x8536ac, 0x06b4, 0x368c), (0x8536ae, 0x8c0a, 0x8c86))
ed = bytearray(raw)
ok = True
for o, e, n in M:
    ok &= struct.unpack_from('<H', ed, o)[0] == e; struct.pack_into('<H', ed, o, n)
print('design M\'s six edits: every expected halfword found: %s' % yes(ok))
SLOT, LOAD, PR, REG = 0x8c8636b8, 0x8c86361c, 0x8c86362c, 2
R2 = (0x20e9, 0x3508, 0x6403, 0x1f03, 0x75e0)   # kui_native_heap_start_r2
INIT, COPY, BEGIN, BYTES = 0x8c8c6f04, 0x8c7cccb4, 0x8c7cccac, 0x8c7cccb0
for name, data in (('as read', bytes(raw)), ('with design M', bytes(ed))):
    img = Image(data); H = img.h16; W = img.h32
    print('== the start row, %s' % name)
    op = H(LOAD)
    print('  load %08x: %04x, a long load into r%d naming %08x: %s' % (LOAD, op, REG, lit_addr(LOAD, op),
          yes((op & 0xff00) == (0xd000 | REG << 8) and lit_addr(LOAD, op) == SLOT)))
    print('  the slot %08x holds %08x (the initializer %08x): %s' % (SLOT, W(SLOT), INIT, yes(W(SLOT) == INIT)))
    print('  the five between are the R2 form\'s: %s' % yes(all(H(LOAD + 2 + 2 * i) == R2[i] for i in range(5))))
    print('  JSR @r%d at the return - 4 (%04x), ADD #32,R4 at the return - 2 (%04x): %s' % (REG, H(PR - 4), H(PR - 2),
          yes(H(PR - 4) == (0x400b | REG << 8) and H(PR - 2) == 0x7420)))
    w = [H(INIT + 2 * i) for i in range(6)]
    six = (w[0] == 0x741f and (w[1] & 0xff00) == 0xd300 and w[2] == 0xe6e0 and (w[3] & 0xff00) == 0xd700 and
           w[4] == 0x2469 and (w[5] & 0xff00) == 0xd200)
    cells = (W(lit_addr(INIT + 2, w[1])), W(lit_addr(INIT + 6, w[3])), W(lit_addr(INIT + 10, w[5])))
    print('  the initializer\'s six are DIRECT32\'s (%s): %s; copy, begin and bytes cells %08x %08x %08x: %s' % (
          ' '.join('%04x' % x for x in w), yes(six), cells[0], cells[1], cells[2], yes(cells == (COPY, BEGIN, BYTES))))
    # Every PC-relative long load or MOVA of the slot in the program.
    n = 0
    for o in range(0, len(data) - 1, 2):
        pc = img.base + o; o16 = H(pc)
        if (o16 >> 12 == 0xd or (o16 >> 8) == 0xc7) and lit_addr(pc, o16) == SLOT: n += 1
    print('  loads or MOVAs of the slot in the program: %d' % n)
    # The pool both calls get: the start-up's arithmetic from its end-word literal.
    lit = W(0x8c8636ac); end = W(lit)
    top = (end & 0xe0000000) | 0x0d000000; begin = (end | 0x80000000) & ~31
    print('  end-word literal 8c8636ac names %08x, which holds %08x: pool %08x + 0x%x (to %08x)' % (lit, end, begin + 32, top - begin - 32, top))
    if name == 'with design M':
        lease = 0x47000 + 64
        print('  the lease (0x47000 + 64) at the pool\'s bottom: %08x..%08x, at both starts (one start-up, one literal)' % (begin + 32, begin + 32 + lease))
    # The row's halfwords and the initializer's six against the edits.
    touched = [o for o, _, _ in M if LOAD <= 0x8c010000 + o < PR or INIT <= 0x8c010000 + o < INIT + 12]
    print('  design M\'s edits inside the row\'s call or the initializer\'s six: %d' % len(touched))
img = Image(raw); H = img.h16; W = img.h32
print('== the two start-up calls')
for site in (0x8c8b3fca, 0x8c806e4c):
    op = H(site - 4)
    print('  %08x: JSR, loading %08x: %s' % (site, W(lit_addr(site - 4, op)) if op >> 12 == 0xd else 0, yes(op >> 12 == 0xd and W(lit_addr(site - 4, op)) == 0x8c8635e0)))
print('== the driver across the restart')
fs = {
 'pad init 8c8b4b80 sets the flag 8c7ae181 to 1 (8c8b4bc2) and calls 8c8b756c with r4 = its r6, r5 = its r5':
    W(lit_addr(0x8c8b4bbe, H(0x8c8b4bbe))) == 0x8c7ae181 and H(0x8c8b4bc0) == 0xe301 and H(0x8c8b4bc2) == 0x2230 and
    W(lit_addr(0x8c8b4bc4, H(0x8c8b4bc4))) == 0x8c8b756c and H(0x8c8b4bc6) == 0x55f1 and H(0x8c8b4bca) == 0x64f2 and
    H(0x8c8b4b9c) == 0x1f51 and H(0x8c8b4ba0) == 0x2f62,
 'the start-up passes r5 = 8c6c61c0 and r6 = 8c6d21e0 (8c86363e, 8c863640)':
    W(lit_addr(0x8c86363e, H(0x8c86363e))) == 0x8c6c61c0 and W(lit_addr(0x8c863640, H(0x8c863640))) == 0x8c6d21e0,
 'the driver entry 8c8befb0 stores the static manager 8c7cb8d8 (cell 8c7cc9cc - 0x10F4) at 8c8befc8':
    W(lit_addr(0x8c8befb2, H(0x8c8befb2))) == 0x8c7cc9cc and W(lit_addr(0x8c8befb4, H(0x8c8befb4))) == 0x8c7cb8d8 and H(0x8c8befc8) == 0x2e32,
 'it sets manager+0xFB8 (ready) to 1 at 8c8bf060 and MDEN (base+0x14) to 1 at 8c8bf08e':
    H(0x8c8bf05a) == 0xe401 and H(0x8c8bf060) == 0x0346 and H(lit_addr(0x8c8bf058, H(0x8c8bf058))) == 0x0fb8 and H(0x8c8bf08e) == 0x1245,
 'the DMA start routine 8c8bf2f8 returns -3 unless manager+0xFB8 is 1 (8c8bf306..8c8bf30e)':
    H(0x8c8bf308) == 0x8801 and H(0x8c8bf30e) == 0xe0fd,
 'and sets it to 0 after the window (8c8bf3fa)': H(0x8c8bf3fa) == 0x0356 and H(lit_addr(0x8c8bf3f4, H(0x8c8bf3f4))) == 0x0fb8,
 'the gate 8c8bf40c returns -3 when manager+0xFB8 is not 0': H(0x8c8bf416) == 0x2228 and H(0x8c8bf41e) == 0xe0fd,
 'the server 8c8b77bc calls the consumer only when the gate\'s result (r12) is 0 or more (8c8b77ec CMP/PZ, BF/S)':
    H(0x8c8b77da) == 0x6c03 and H(0x8c8b77ec) == 0x4c11 and H(0x8c8b77ee) == 0x8f46,
 'the driver exit 8c8b78d8 masks (8c8b78f2), clears A05F6920 bits 12 and 13 (8c8b78fc), deletes the four handlers, then calls the finish':
    H(0x8c8b78f2) == 0x400e and H(lit_addr(0x8c8b78f4, H(0x8c8b78f4))) == 0xcfff and H(0x8c8b78fc) == 0x2312 and
    W(lit_addr(0x8c8b7912, H(0x8c8b7912))) == 0x8c8bf5ee,
 'the second DMA-end handler 8c8b74da writes 0x1000 to ISTNRM (acknowledges bit 12)':
    W(lit_addr(0x8c8b74da, H(0x8c8b74da))) == 0xa05f6900 and H(lit_addr(0x8c8b74dc, H(0x8c8b74dc))) == 0x1000 and H(0x8c8b74e0) == 0x2232,
 'the shut-down masks interrupts (IMASK 15) at its end, 8c863756': H(0x8c863754) == 0xcbf0 and H(0x8c863756) == 0x400e,
 'the start-up masks at 8c8635fe and clears IMASK at 8c863652 (AND 0xFF0F, no OR)':
    H(0x8c8635fa) == 0xcbf0 and H(0x8c8635fe) == 0x400e and H(0x8c863650) == 0x2039 and H(0x8c863652) == 0x400e,
 'the 50/60 Hz screen ends by setting the vertical-blank callback to 0 (8c8b4028: 8c8ca0cc with r4 = 0)':
    W(lit_addr(0x8c8b4028, H(0x8c8b4028))) == 0x8c8ca0cc and H(0x8c8b402c) == 0xe400,
 'the start-up\'s hardware init 8c8b5600 calls 8c8d4154 (8c8b560e)': W(lit_addr(0x8c8b5608, H(0x8c8b5608))) == 0x8c8d4154 and H(0x8c8b560e) == 0x410b,
 'and 8c8d4154 writes its default handler 8c8e5e08 to VBR+0x1C8..+0x2C0 in steps of 4 (8c8d42ae..8c8d42cc: 0x200, 0xFE40, 0x820)':
    H(lit_addr(0x8c8d42ae, H(0x8c8d42ae))) == 0x200 and H(lit_addr(0x8c8d42b2, H(0x8c8d42b2))) == 0xfe40 and
    H(lit_addr(0x8c8d42b4, H(0x8c8d42b4))) == 0x820 and W(lit_addr(0x8c8d42b6, H(0x8c8d42b6))) == 0x8c8e5e08 and H(0x8c8d42ca) == 0x23e2,
}
for k, v in fs.items(): print('  %s: %s' % (k, yes(v)))
# manatee.drv: who loads the name, and where that call sits in 8c8a0d20.
name = raw.find(b'manatee.drv')
print('== the sound driver\'s name at %08x' % (0x8c010000 + name))
for o in range(0, len(raw) - 1, 2):
    pc = 0x8c010000 + o; op = H(pc)
    if op >> 12 == 0xd and W(lit_addr(pc, op)) == 0x8c010000 + name: print('  loaded at %08x' % pc)
calls, _, _, _ = walk(img, 0x8c8a0d20)
print('  8c8a0d20\'s first ten calls in order (the first leads to the second start-up; 8c85d092 loads the driver): %s' % ' '.join('%08x' % t for _, k, t in calls[:10] if t))
print('  the name\'s load at 8c85d0a4 lies in 8c85d092, called from 8c8a0d20 after the second start: %s' % yes(0x8c85d0a4 in walk(img, 0x8c85d092)[3] and [t for _, k, t in calls].index(0x8c85d092) > [t for _, k, t in calls].index(0x8c806bb4)))
