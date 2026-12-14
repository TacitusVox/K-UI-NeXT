# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: what the second form's head check (startup_p2_form2_head in proto.patch) finds in
# a program: every halfword that decodes as BRA/BSR, BT/BF(/S) or MOVA with a target inside (head, head+0x96), and
# every aligned word that is a RAM address inside it. For a halfword, it also says whether it is half of an aligned
# word that is a RAM address, and which PC-relative MOV.L loads that word (then the halfword is data, not code).
# Prints addresses, kinds and offsets only.
# usage: python3 -I head_entries.py 1ST_READ.BIN HEAD_ADDRESS(hex) [LENGTH(hex), default 96]
import sys
p = open(sys.argv[1], 'rb').read(); base = 0x0c010000
head = int(sys.argv[2], 16) & 0x1fffffff; length = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x96
first, last = head, head + length
def ram(v): return (v & 0xe0000000) in (0x80000000, 0xa0000000, 0) and 0x0c000000 <= (v & 0x1fffffff) < 0x0d000000
def word(at): return int.from_bytes(p[at:at + 4], 'little')
found = 0
for at in range(0, len(p) - 1, 2):
    op = int.from_bytes(p[at:at + 2], 'little'); t = None; kind = None
    if op & 0xe000 == 0xa000:
        d = op & 0xfff; d -= 0x1000 if d & 0x800 else 0; t = base + at + 4 + 2 * d; kind = 'BSR' if op & 0x1000 else 'BRA'
    elif op & 0xff00 in (0x8900, 0x8b00, 0x8d00, 0x8f00):
        d = op & 255; d -= 256 if d & 128 else 0; t = base + at + 4 + 2 * d; kind = 'Bcc'
    elif op & 0xff00 == 0xc700:
        t = ((base + at + 4) & ~3) + 4 * (op & 255); kind = 'MOVA'
    if t is not None and first < t < last:
        found += 1
        line = 'halfword at %08x decodes as %s to %08x (head+%02x)' % (0x8c010000 + at, kind, t | 0x80000000, t - first)
        w = at & ~3
        if w + 4 <= len(p) and ram(word(w)):
            line += '; it is half of the word at %08x, %08x, a RAM address' % (0x8c010000 + w, word(w))
            loads = [0x8c010000 + i for i in range(0, len(p) - 1, 2)
                     if int.from_bytes(p[i:i + 2], 'little') & 0xf000 == 0xd000 and
                     ((base + i + 4) & ~3) + 4 * (int.from_bytes(p[i:i + 2], 'little') & 255) == base + w]
            line += '; loaded by MOV.L at %s' % (', '.join('%08x' % a for a in loads) or 'none')
        print(line)
    if at % 4 == 0 and at + 4 <= len(p):
        v = word(at)
        if ram(v) and first < (v & 0x1fffffff) < last:
            found += 1
            print('word at %08x is %08x (head+%02x)' % (0x8c010000 + at, v, (v & 0x1fffffff) - first))
print('entries %d' % found)
