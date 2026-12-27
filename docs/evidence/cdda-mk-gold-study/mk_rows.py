# SPDX-License-Identifier: GPL-3.0-only
"""Mortal Kombat Gold: the rows that make it read a sound bank one sector at a time, and their test.

usage: B2_CORPUS=DIR python3 mk_rows.py rows | test | channels

The form, the assembler and the checks are those of ../cdda-sound-memory-games-study
(read_rows.py, read_test.py); this file only names two more programs. The routine is
the same Sega sample routine with other registers. V1.006 has the sound library's
acG2Write; the older library of V1.001 has none, so the game's own copy does both
places there, as in Hydro Thunder (US). The European disc (V1.006, 757) is US
V1.006's code at the same places; only what lies above it moved.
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


def entry(name, version, size, crc, at, table, copy, write, product="T-9701N", area="U"):
    body = read_rows.FIRST + START + read_rows.START_A + copy + read_rows.END_A
    return dict(name=name, size=size, crc=crc, product=product, version=version, area=area, entry=at, fail=at + 0x100,
                done=at + 0x12E, read=at + 0x170, copy=at + 0x17C, table=table, table_at=at + 0x154,
                write=write and (at + 0x16C, write), pieces=[(at + 0x64, at + 0x100, body)], regs=REGS)


MK = {
    "758-T-9701N-MORTAL-KOMBAT-GOLD": entry("mortal_kombat_gold_v1006", "V1.006", 6326337, 0x8FFA4F89, 0x8C061000,
                                            0x8C2E8960, read_rows.COPY_WRITER, 0x8C1746DA),
    "759-T-9701N-MORTAL-KOMBAT-GOLD": entry("mortal_kombat_gold_v1001", "V1.001", 6290273, 0x556A02EF, 0x8C0600A0,
                                            0x8C2E5AE8, read_rows.COPY_PLAIN, None),
    "757-T9701D-MORTAL-KOMBAT-GOLD": entry("mortal_kombat_gold_eu_v1006", "V1.006", 6327873, 0x5E5E3C93, 0x8C061000,
                                           0x8C2E8F40, read_rows.COPY_WRITER, 0x8C174B9A, "T9701D", "E"),
}
read_rows.PROGRAMS.clear()
read_rows.PROGRAMS.update(MK)
read_test.HELPERS.update({
    "758-T-9701N-MORTAL-KOMBAT-GOLD": {0x8C178D08: "divf", 0x8C16FA9C: "print", 0x8C17539E: "pause", 0x8C1753D2: "resume",
                                       0x8C175670: "fill"},
    "759-T-9701N-MORTAL-KOMBAT-GOLD": {0x8C177068: "divf", 0x8C16E97C: "print", 0x8C1739E8: "fill"},
    "757-T9701D-MORTAL-KOMBAT-GOLD": {0x8C1791C8: "divf", 0x8C16FF5C: "print", 0x8C17585E: "pause", 0x8C175892: "resume",
                                      0x8C175B30: "fill"},
})

# The reader's music is on sound channels 62 and 63 (../cdda-mk-gold-channels). V1.006 plays each sound on the next
# channel, 0 to 63 and round again: the two places where it wraps, cmp/eq #64,r0 to cmp/eq #62,r0. V1.001 asks the
# sound library for the first free one: the limit of that search, mov r13,r0 (64) to mov #62,r0.
CHANNELS = {
    "758-T-9701N-MORTAL-KOMBAT-GOLD": [(0x8C0606D4, 0x8840, 0x883E), (0x8C060858, 0x8840, 0x883E)],
    "759-T-9701N-MORTAL-KOMBAT-GOLD": [(0x8C172F9E, 0x60D3, 0xE03E)],
    "757-T9701D-MORTAL-KOMBAT-GOLD": [(0x8C0606D4, 0x8840, 0x883E), (0x8C060858, 0x8840, 0x883E)],
}


def channels(ident):
    return [(address - read_rows.BASE, old, new) for address, old, new in CHANNELS[ident]]


if __name__ == "__main__":
    what = sys.argv.pop(1)
    if what == "channels":
        for name in CHANNELS:
            _, program = read_rows.program(name)
            read_rows.patched(program, channels(name))  # stops where an old halfword is not there
            print(name, " ".join(f"{{0x{o:06x}, 0x{a:04x}, 0x{b:04x}}}" for o, a, b in channels(name)))
        sys.exit()
    (read_rows if what == "rows" else read_test).main()
