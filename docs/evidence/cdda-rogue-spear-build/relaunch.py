#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Checks 6 and 7 (docs/cdda-rogue-spear-study.md 6.5): the game's relaunch of itself, on the memory installer.py left.

usage: relaunch.py TREE BUILD RELEASE.BIN GINXFER.BIN RAM

The program's own last instructions before the jump, our carry routine and GINXFER.BIN's copy run in tests/sh4_mini.py,
twice over, with the fresh program read where the game reads it. After each: the program differs from the file in the
reader's and the row's words only, with the same values; the worker's own check passes on it; the borrowed call goes
straight to the game's hardware start-up. Then the list is broken on purpose, one entry at a time, and the worker's
check or the comparison must find it. GINXFER.BIN is another disc's: this disc's own was not supplied (the study, 8)."""
import hashlib
import struct
import sys
from pathlib import Path

TREE, BUILD, PROGRAM, XFER, RAM = (Path(a) for a in sys.argv[1:])
sys.path.insert(0, str(TREE / 'tests'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
from sh4_mini import Fault  # noqa: E402
from reader_ram import (CALL, LEASE, LEASE_END, LOAD, SHA, SIZE, SLOT, TARGET, Machine, carry_list, ram, word, words,  # noqa: E402
                        worker_check)

NM = str(TREE / '.deps/sh-elf/bin/sh-elf-nm')
STAGED, HEAD, SECTORS = 0x8CCB0000, 0x8CFD0000, 1571        # as carry.py
original, xfer, memory = PROGRAM.read_bytes(), XFER.read_bytes(), RAM.read_bytes()
assert hashlib.sha256(original).hexdigest() == SHA
START = memory[0x10000:0x10000 + SIZE]
CHANGED = {i for i in range(0, SIZE, 4) if START[i:i + 4] != original[i:i + 4]}
GINSU = range(0x8C25DF00 - LOAD, 0x8C25DF00 - LOAD + 0x2000)    # the block the program hands to its successor
hexes = lambda v: ' '.join('%08X' % (LOAD + x) for x in sorted(v)) or 'none'


def begin(m):
    """The state at the relaunch: the fresh program and GINXFER.BIN in memory, the program at its last instructions."""
    ram(m, STAGED, original + b'\x5A' * (SECTORS * 2048 - SIZE))
    ram(m, HEAD, xfer)
    ram(m, HEAD + 16, words(STAGED, SECTORS))
    m.r[14], m.r[9], m.r[13], m.r[15] = HEAD, HEAD, 0x8C2F10CA, 0x8C00F000
    ram(m, 0x8C00F010, words(0))
    m.pc = 0x8C010646


def compare(m):
    new = ram(m, LOAD, count=SIZE)
    other = {i for i in range(0, SIZE, 4) if new[i:i + 4] != original[i:i + 4] and i not in GINSU}
    values = {i for i in other & CHANGED if new[i:i + 4] != START[i:i + 4]}
    return CHANGED - other, other - CHANGED, values


def fresh():
    m = Machine()
    m.map(0x8C000000, memory)
    return m


bad = 0
m = fresh()
for turn in (1, 2):
    lease = ram(m, LEASE, count=LEASE_END - LEASE)
    begin(m)
    first = m.executed
    try:
        while True:
            m.step()
    except Fault as e:
        end = str(e)
    lost, more, values = compare(m)
    same = ram(m, LEASE, count=LEASE_END - LEASE) == lease
    print('relaunch %d: %d instructions, GINXFER.BIN ends at: %s' % (turn, m.executed - first, end))
    print('  reader\'s and row\'s words lost: %s; other words changed: %s; other values: %s; the reader\'s memory untouched: %s'
          % (hexes(lost), hexes(more), hexes(values), same))
    good, checked, wrong = worker_check(m, BUILD, NM)
    m.r[15], m.pr, m.pc = 0x8C00F3C0, 0x8C2129F0, CALL
    for _ in range(2):
        m.step()
    print('  the worker\'s own check of its %d words: %s; the borrowed call goes to %08X' %
          (len(checked), 'passes' if good else 'REFUSES', m.pc))
    bad += bool(lost or more or values or not same or not good or m.pc != TARGET)

print('broken on purpose, one list entry at a time (the entry names 8C010000 instead, which changes nothing there):')
entries = carry_list(START)
for at, where, count in entries:
    m = fresh()
    ram(m, at, words(LOAD))
    begin(m)
    while not HEAD <= m.pc < HEAD + len(xfer):
        m.step()
    ram(m, LOAD, ram(m, STAGED, count=SIZE))        # what GINXFER.BIN does
    ram(m, 0x8C25DF00, original[GINSU.start:GINSU.stop])
    lost, more, values = compare(m)
    good, _, wrong = worker_check(m, BUILD, NM)
    print('  without %08X (%d): lost %d words; the worker\'s check %s' % (where, count, len(lost), 'passes' if good else 'refuses'))
    # The 60 Hz list names two words that only a launch on a TV cable changes.
    bad += bool(lost) != bool(CHANGED & set(range(where - LOAD, where - LOAD + 4 * count, 4)))
print('RESULT %s' % ('as wanted' if not bad else 'BROKEN'))
sys.exit(1 if bad else 0)
