# SPDX-License-Identifier: GPL-3.0-only
# S1 spec (docs/cdda-s1-zero-tail-cache-spec.md, 4): the saving per zero-tail launch [estimate], by the round 3
# diagnosis's method and assumptions (diagnosis/bounds.py): SH-4 at 200 MHz; 15 to 30 cycles per uncached read;
# 10 to 20 per uncached write; 0.7 to 1 instruction per cycle; 30 to 60 cycles per operand-cache line fill.
# Loop passes by the function's own loop bounds (vmu_native_program.c:135, 139, 147), which the diagnosis's gcov
# counts for 206 and 207 confirm exactly: tail n-4-prefix+1, words prefix/4+1, halfwords prefix/2+1.
# Per pass, from the linked loops (diagnosis outputs/linked-reader.txt; the same code in 75805fbde542, linked-read.txt):
#   tail byte 7 instructions, 1 read; word 36 instructions, 8 reads, 4 writes; halfword 53 instructions, 11 reads.
# Operand cache on (S1): every literal and stack access hits; the image is read once by the tail loop and once by each
# of the word and halfword loops, one 32-byte line fill per line; plus the scope's whole-RAM OCBP loop
# (16 MiB / 32 = 524,288 passes of 4 instructions). The scope runs that loop from its P2 alias, so its instructions
# are fetched uncached: taken as 20 to 60 cycles a pass (not measured). No line is dirty (P1 is write-through).
# usage: python3 -I bounds_s1.py
HZ = 200e6
rows = (('1232 Star Wars Demolition PAL', 3812260, 3681216), ('1233 Star Wars Demolition US', 3813220, 3682176),
        ('1399 Vigilante 8 SO PAL', 3531172, 3400128), ('1400 Vigilante 8 SO US', 3530372, 3399328),
        ('206 Dave Mirra PAL', 3843492, 3712448), ('207 Dave Mirra US', 3886244, 3755200))
purge_lo, purge_hi = 524288 * 20, 524288 * 60
print('scope overhead (the whole-RAM OCBP loop from P2; two CCR writes): %.3f to %.3f s' % (purge_lo / HZ, purge_hi / HZ))
for name, whole, prefix in rows:
    tail, words, halves = whole - 4 - prefix + 1, prefix // 4 + 1, prefix // 2 + 1
    off_lo = tail * (7 + 15) + words * (36 + 8 * 15 + 4 * 10) + halves * (53 + 11 * 15)
    off_hi = tail * (7 + 30) + words * (36 + 8 * 30 + 4 * 20) + halves * (53 + 11 * 30)
    ins = tail * 7 + words * 36 + halves * 53
    fills = (whole - prefix + 2 * prefix) / 32
    on_lo = ins / 1.0 + fills * 30 + purge_lo
    on_hi = ins / 0.7 + fills * 60 + purge_hi
    print('%-30s tail %d words %d halfwords %d; instructions %.1f M; line fills %d' % (name, tail, words, halves, ins / 1e6, fills))
    print('%-30s off %.2f to %.2f s; on %.2f to %.2f s; saving %.2f to %.2f s' % ('', off_lo / HZ, off_hi / HZ,
          on_lo / HZ, on_hi / HZ, (off_lo - on_hi) / HZ, (off_hi - on_lo) / HZ))
