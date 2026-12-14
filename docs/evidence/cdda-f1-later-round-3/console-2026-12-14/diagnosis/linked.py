# SPDX-License-Identifier: GPL-3.0-only
# Read the delivered CD music reader (our own build, in this repository) the
# way its relay runs: the KUIRUN1 payload (file offset 0x40) as one image.
# 1. Base check: for each candidate base, count the 4-aligned literal words
#    that a PC-relative load feeds straight into jsr (mov.l @(d,pc),rN; ...
#    jsr @rN within 6 instructions) and whose target, under that base, looks
#    like a function start: a push to the stack (mov.l rM,@-r15, sts.l
#    pr,@-r15, add #-n,r15) or the first instruction after an rts and its slot.
# 2. Disassemble a window under the chosen base (objdump, SH-4, little end).
# usage: python3 -I linked.py <reader.kui> bases
#        python3 -I linked.py <reader.kui> dis <base> <from> <to>
import sys, struct, subprocess, tempfile, os, re
b = open(sys.argv[1], 'rb').read()
assert b[:7] == b'KUIRUN1'
p = b[0x40:]
h = struct.unpack_from('<%dH' % (len(p) // 2), p)
if sys.argv[2] == 'bases':
    for base in (0x8c010000, 0x8cdfe000, 0x8ce00000):
        hit = total = 0
        for i, op in enumerate(h):
            if op >> 12 != 0xd: continue
            reg = (op >> 8) & 15
            if not any(i + k < len(h) and h[i + k] == (0x400b | reg << 8) for k in range(1, 7)): continue
            la = ((base + 2 * i) & ~3) + 4 + (op & 0xff) * 4
            o = la - base
            if not 0 <= o <= len(p) - 4: continue
            t = struct.unpack_from('<I', p, o)[0] - base
            if not (0 <= t < len(p)) or t & 1: continue
            total += 1
            op0 = h[t // 2]
            if (op0 & 0xff0f) == 0x2f06 or op0 == 0x4f22 or \
               (op0 >> 8 == 0x7f and op0 & 0x80) or (t >= 4 and h[t // 2 - 2] == 0x000b): hit += 1
        print('base %08X: %d of %d jsr literals inside the image name a function start' % (base, hit, total))
else:
    base, lo, hi = (int(x, 16) for x in sys.argv[3:6])
    fd, tmp = tempfile.mkstemp(dir='/dev/shm', suffix='.bin')
    try:
        os.write(fd, p); os.close(fd)
        out = subprocess.run(['sh4-linux-gnu-objdump', '-D', '-b', 'binary', '-m', 'sh4', '-EL',
            '--adjust-vma=0x%x' % base, '--start-address=0x%x' % lo, '--stop-address=0x%x' % hi, tmp],
            capture_output=True, text=True).stdout
    finally:
        os.unlink(tmp)
    for line in out.splitlines():
        if re.match(r'^\s*[0-9a-f]+:\t', line): print(line.strip())
