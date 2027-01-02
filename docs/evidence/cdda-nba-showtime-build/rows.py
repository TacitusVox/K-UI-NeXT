# SPDX-License-Identifier: GPL-3.0-only
"""The memory-fit rows of reader sm3: NBA Showtime, one program for the US and the European disc.

usage: python3 -I rows.py [--rows FILE]     (GAMES and KUI_SH as for ../cdda-sound-memory-2-build/rows.py)

Two things stop this program under the readers, and each gets its own rows:
  - Sounds: the Sega sample routine that NFL Blitz 2000 has too, here built without optimisation: every value stands on
    the stack. It reads a file's whole sectors with one request straight to the place that the caller names, which is
    sound memory for its .KAT files. Our body takes every sector through the routine's own buffer, and from there to its
    place: into sound memory with the sound library's own writer (acG2Write), into main memory with the game's own copy
    routine. It stands in the routine's padding; the old code jumps to it after its checks of the arguments.
  - The controller library's lock: the game's start-up makes the library's pointer to its lock uncached. The library is
    the one of NFL Blitz 2000, instruction for instruction (library.py), and there the pointer stays as the program has
    it. The one instruction that writes the changed pointer back becomes a NOP, so it stays so here too. K-UI's launch
    record and the reader's checks are then the ones of NFL Blitz 2000's kind.

The functions are those of sm2's generator, with this table. Prints addresses, counts and our own halfwords only."""
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location("sm2_rows", os.path.join(os.path.dirname(HERE), "cdda-sound-memory-2-build", "rows.py"))
sm2 = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sm2)

# The routine's own places on its stack.
FILE, DEST, LEFT, PIECE, SECTOR, BUFFER = 40, 36, 32, 28, 24, 12
SOURCE = f"""
        mov.l   LOCK,r3
        jsr     @r3                     ! the library's hold on the disc, as before the routine's own reads
        mov     #1,r4
1:      mov.l   @({LEFT},r15),r2        ! bytes still to read
        mov.l   @({SECTOR},r15),r1
        cmp/hs  r1,r2
        bf      2f
        mov     r1,r2
2:      mov.l   r2,@({PIECE},r15)       ! this piece: a sector, or a file's shorter rest
        mov.l   @({BUFFER},r15),r6
        add     #31,r6
        mov     #-32,r0
        and     r0,r6
        mov.l   r6,@({BUFFER},r15)      ! the routine's own buffer, on a 32 byte line
        mov.l   @({FILE},r15),r4
        shll2   r4
        mov.l   TABLE,r0
        mov.l   @(r0,r4),r4             ! the file's handle
        mov.l   READ,r3
        jsr     @r3                     ! gdFsRead(handle, 1, buffer)
        mov     #1,r5
        tst     r0,r0
        bf      FAIL
        mov.l   @({DEST},r15),r4
        mov     r4,r0
        shll2   r0                      ! bit 29: an uncached address, which is how the game names sound memory
        mov.l   COPY,r3
        cmp/pz  r0
        bt      3f
        mov.l   WRITE,r3
3:      mov.l   @({BUFFER},r15),r5
        jsr     @r3                     ! copy(destination, buffer, piece)
        mov.l   @({PIECE},r15),r6
        mov.l   @({PIECE},r15),r2
        mov.l   @({DEST},r15),r1
        add     r2,r1
        mov.l   r1,@({DEST},r15)
        mov.l   @({LEFT},r15),r1
        sub     r2,r1
        tst     r1,r1
        bf.s    1b
        mov.l   r1,@({LEFT},r15)
        bra     DONE
        nop
"""
NBA = dict(name="nba_showtime", size=3175076, crc=0x26543994, product="T-9706N", version="V1.003", area="U",
           entry=0x8C0F9DE0, fail=0x8C0F9F84, done=0x8C0FA01A, table=0x8C440008, buffer=0x8C440088,
           marks=dict(READ=0x8C0F9F4C, COPY=0x8C0FA04C, WRITE=0x8C0F9F40, LOCK=0x8C0F9F44, TABLE=0x8C0F9F48),
           writer=0x8C0F7A4C, piece=(0x8C0F9EC8, 0x8C0F9F40, SOURCE),
           numbers=[(0x8C0F9E80, 0x50F651F8, 0x0009A022),   # the routine after its checks: bra 8C0F9EC8; nop
                    (0x8C0E0650, 0x2312212B, 0x0009212B)])  # start-up: mov.l r1,@r3 (the changed pointer) becomes nop
# The same program, and the same rows, on the European disc. The folder numbers are those of the collected programs.
PROGRAMS = {"028": NBA, "027": dict(NBA, product="T-9706D-50", version="V1.001", area="E")}
NUMBERS = {}
sm2_programs = sm2.PROGRAMS
sm2.PROGRAMS, sm2.NUMBERS = PROGRAMS, NUMBERS
TOOLS, BASE, find, program, word, assemble, rows, patched = (
    sm2.TOOLS, sm2.BASE, sm2.find, sm2.program, sm2.word, sm2.assemble, sm2.rows, sm2.patched)


def main():
    listing = sys.argv[2] if sys.argv[1:2] == ["--rows"] else None
    sys.argv[1:] = ["--rows", listing] if listing else []
    sm2.main()
    if listing:  # one list for both discs
        with open(listing) as f:
            text = f.read()
        part = text.split("static const ")[1:]
        profiles = part[1].split("};\n", 1)[1]
        assert len(part) == 2 and part[1].startswith(part[0][:part[0].index("};") + 2])
        with open(listing, "w") as f:
            f.write("static const " + part[0] + profiles)


if __name__ == "__main__":
    main()
