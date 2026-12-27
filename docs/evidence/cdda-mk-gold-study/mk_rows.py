# SPDX-License-Identifier: GPL-3.0-only
"""Mortal Kombat Gold: the rows that make it read a sound bank one sector at a time, and their test.

usage: B2_CORPUS=DIR python3 mk_rows.py rows | test

The form, the assembler and the checks are those of ../cdda-sound-memory-games-study
(read_rows.py, read_test.py); this file only names two more programs. The routine is
the same Sega sample routine with other registers. V1.006 has the sound library's
acG2Write; the older library of V1.001 has none, so the game's own copy does both
places there, as in Hydro Thunder (US). The European disc's program is not here.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "cdda-sound-memory-games-study"))
sys.dont_write_bytecode = True
import read_rows  # noqa: E402
import read_test  # noqa: E402

REGS = dict(two="r7", rem="r10", chunk="r8", buf="r11", dest="r12", handle="mov     r9,r0", handle2="mov.l   @(r0,r13),r4")
START = "        mov.l   TABLE,r13               ! the game's table of open files\n        shll2   r9\n"


def entry(name, version, size, crc, at, table, copy, write):
    body = read_rows.FIRST + START + read_rows.START_A + copy + read_rows.END_A
    return dict(name=name, size=size, crc=crc, product="T-9701N", version=version, area="U", entry=at, fail=at + 0x100,
                done=at + 0x12E, read=at + 0x170, copy=at + 0x17C, table=table, table_at=at + 0x154,
                write=write and (at + 0x16C, write), pieces=[(at + 0x64, at + 0x100, body)], regs=REGS)


MK = {
    "758-T-9701N-MORTAL-KOMBAT-GOLD": entry("mortal_kombat_gold_v1006", "V1.006", 6326337, 0x8FFA4F89, 0x8C061000,
                                            0x8C2E8960, read_rows.COPY_WRITER, 0x8C1746DA),
    "759-T-9701N-MORTAL-KOMBAT-GOLD": entry("mortal_kombat_gold_v1001", "V1.001", 6290273, 0x556A02EF, 0x8C0600A0,
                                            0x8C2E5AE8, read_rows.COPY_PLAIN, None),
}
read_rows.PROGRAMS.clear()
read_rows.PROGRAMS.update(MK)
read_test.HELPERS.update({
    "758-T-9701N-MORTAL-KOMBAT-GOLD": {0x8C178D08: "divf", 0x8C16FA9C: "print", 0x8C17539E: "pause", 0x8C1753D2: "resume",
                                       0x8C175670: "fill"},
    "759-T-9701N-MORTAL-KOMBAT-GOLD": {0x8C177068: "divf", 0x8C16E97C: "print", 0x8C1739E8: "fill"},
})

if __name__ == "__main__":
    what = sys.argv.pop(1)
    (read_rows if what == "rows" else read_test).main()
