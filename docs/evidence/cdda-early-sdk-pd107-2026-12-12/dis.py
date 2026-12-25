# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study: print the disassembly of one range of one program, read in place. For scratch output only:
its listings are never written into the repository (the study quotes a few short lines with their addresses).

usage: python3 -I dis.py GAMES_DIR ID LO HI     (LO and HI as hex addresses, the program loaded at 8c010000)"""
import os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import corpus, disasm

paths, meta = corpus(sys.argv[1])
for line in disasm(paths[sys.argv[2]], int(sys.argv[3], 16), int(sys.argv[4], 16)):
    print(line)
