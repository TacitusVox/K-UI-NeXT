#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""An authored stand-in for GINXFER.BIN, for relaunch.py where no disc's own file is at hand.

usage: stand_in_xfer.py TREE OUT

It does what relaunch.py checks and nothing else: it copies the fresh program, whose address and number of sectors are
in its header's words +10h and +14h, over the running one, then stops. The real file, which earlier runs used, also puts
the block back that the program hands to its successor; relaunch.py leaves that block out of its comparison."""
import subprocess
import sys
import tempfile
from pathlib import Path
TOOLS = Path(sys.argv[1]) / '.deps/sh-elf/bin'
SOURCE = '''
        .section .text
        .long   0, 0, 0, 0x20, 0, 0, 0, 0       /* the program adds the word at +0Ch to the header's address and goes there */
        mov.l   @(16,r14),r4
        mov.l   @(20,r14),r5
        mov.l   base,r6
        shll8   r5
        shll    r5                              /* 512 words of four bytes in a sector */
copy:   mov.l   @r4+,r0
        mov.l   r0,@r6
        dt      r5
        bf.s    copy
        add     #4,r6
        .word   0xfffd                          /* the end: no instruction */
        .align  2
base:   .long   0x8c010000
'''
with tempfile.TemporaryDirectory() as tmp:
    source, obj = Path(tmp) / 'x.S', Path(tmp) / 'x.o'
    source.write_text(SOURCE)
    subprocess.run([TOOLS / 'sh-elf-as', '-little', '--isa=sh4', source, '-o', obj], check=True)
    subprocess.run([TOOLS / 'sh-elf-objcopy', '-O', 'binary', '-j', '.text', obj, sys.argv[2]], check=True)
