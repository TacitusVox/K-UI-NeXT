# Round 3 console result, 14 December 2026 (first part)

K-UI `24e67e824a4c`, CD music reader `40a75f064390` (every page names
BUILD 40A75F064390, HYBRID, NATIVE). STREAM.TXT not yet received.

## The owner's words

"Cold 40 sdk route bind begin takes forever. As well as the zero tail and
entering the bootstrap to begin with. Both Dave Mirras failed."

## Dave Mirra Freestyle BMX, both pressings: the 0x100 page (a caught exit)

Transcribed from the owner's photos [console].

| Field | PAL (206) | US (207) |
|---|---|---|
| FAULT CODE | 00000100 | 00000100 |
| AT | 8CD76580 | 8CD76580 |
| VALUE | 8CD76580 | 8CD76580 |
| EXPECT | 8C39A5E0 | 8C3A4CE0 |
| RESULT | 00000000 | 00000000 |
| HEAP RESTARTS | 00000000 | 00000000 |
| GAME PR | 8C087DDA | 8C08BBDA |
| R14 | 8C00F2B4 | 8C00F2B0 |
| R13 | 8C17B450 | 8C185B50 |
| R12 | 8C087DA0 | 00000000 ("R12 NOT IN RAM") |
| R11 | 8C76F264 | 8C76F280 |
| R10 | 8C204FCC | 8C20F6CC |
| R9 | 8C035860 | 8C035860 |
| R8 | 8C0441A4 | 8C0441A4 |
| SP | AC007FB8 | AC007FB8 |
| FROM (page 1 / page 2) | 8C0881B0 / 8C055988 | 00000410 / 00000410 (no bytes shown) |

- EXPECT is each pool's begin + 0x20, the lease's payload (spec 3.9:
  `8C39A5C0`, `8C3A4CC0`) [record].
- The bytes rows are in memory order (page 1 holds SH code: `862F` is
  `mov.l r8,@-r15`). What FROM names is not yet read from the code.
- PAL page 2's last bytes are text:
  "\nmwPly Ver.2.01 Build:Aug 26 1999 12:29:16\n\0mw@ng:too many
  library\0\nmwMng Ver.2" (the game's CRI middleware strings) [console].
- PAL page 1's bytes (from `8C0881B0`):
  7638048C 303F168C 243F168C 203F168C 143F168C 0C3F168C B459058C
  A859058C A459058C 9859058C 9059058C 00000000 862F15D1 E62F224F
  0B41F36E 08201E8F 01E012D1 0B4101E4 11D112D8 0B418364 08200D8B
  10D10B41 090010D1 0B410900 0DA000E0 09000900 09000900 09000900
  0BD1F87F 122F0BD1 0B41811F 01E0E36F.
- PAL page 2's other words: 8000018C A000018C 8092058C E0A6058C
  E0A6058C E0A6058C E0A6058C E0A6058C 9CA4318C 90A5398C A0A5398C
  A0A5398C, then the text above.

Not yet known: the other three programs and the two controls; the
report rows; the cause of the exit; the slow "COLD 40 SDK ROUTE BIND
BEGIN" phase.
