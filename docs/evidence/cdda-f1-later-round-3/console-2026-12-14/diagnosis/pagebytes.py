# SPDX-License-Identifier: GPL-3.0-only
# Compare the PAL 0x100 page's two byte rows (transcribed from the owner's
# photos, console-2026-12-14/README.md) with the program's own bytes at the
# same addresses. Prints the comparison only, never the program's bytes.
# usage: python3 -I pagebytes.py <corpus>
import sys, os
C = sys.argv[1]
b = open(os.path.join(C, 'games', '206-T8120D-50-DAVE-MIRRA-FREESTYLE-BMX', '1ST_READ.BIN'), 'rb').read()
LOAD = 0x8c010000
page1 = ('7638048C 303F168C 243F168C 203F168C 143F168C 0C3F168C B459058C '
         'A859058C A459058C 9859058C 9059058C 00000000 862F15D1 E62F224F '
         '0B41F36E 08201E8F 01E012D1 0B4101E4 11D112D8 0B418364 08200D8B '
         '10D10B41 090010D1 0B410900 0DA000E0 09000900 09000900 09000900 '
         '0BD1F87F 122F0BD1 0B41811F 01E0E36F').split()
page2w = ('8000018C A000018C 8092058C E0A6058C E0A6058C E0A6058C E0A6058C '
          'E0A6058C 9CA4318C 90A5398C A0A5398C A0A5398C').split()
def cmp(addr, words, label):
    got = b[addr - LOAD: addr - LOAD + 4 * len(words)]
    want = bytes.fromhex(''.join(words))
    same = sum(1 for i in range(len(words)) if got[4*i:4*i+4] == want[4*i:4*i+4])
    print('%s from %08X: %d of %d words equal the program' % (label, addr, same, len(words)))
    for i in range(len(words)):
        if got[4*i:4*i+4] != want[4*i:4*i+4]:
            print('  differs at %08X' % (addr + 4*i))
cmp(0x8c0881b0, page1, 'page 1')
cmp(0x8c055988, page2w, 'page 2 (its first 12 words)')
# Page 2's last 80 bytes as transcribed (README.md). Align them with the
# program's bytes from 8C0559B8 (difflib) and print only the differences,
# a few characters each, not the text itself.
import difflib
want = (b'\nmwPly Ver.2.01 Build:Aug 26 1999 12:29:16\n\x00mw@ng:too many library\x00'
        b'\nmwMng Ver.2')
at = 0x8c055988 + 48
got = b[at - LOAD: at - LOAD + len(want) + 2]
m = difflib.SequenceMatcher(None, want, got, autojunk=False)
same = sum(x.size for x in m.get_matching_blocks())
print('page 2 text from %08X: %d bytes transcribed, %d match the program in order' % (at, len(want), same))
for op, a1, a2, b1, b2 in m.get_opcodes():
    if op != 'equal' and (a1 < len(want) or b1 < len(want)) and not (op == 'insert' and a1 == len(want)):
        print('  %s at %08X: transcribed %r, program %r' % (op, at + b1, want[a1:a2].decode('latin-1'),
              got[b1:b2].decode('latin-1')))
