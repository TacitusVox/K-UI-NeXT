#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Do K-UI's two refusals of the browser have one cause? (second reader)

usage: python3 -I one_cause.py <1ST_READ.BIN> <folder with layout_steps and admit>

The folder is the output of ../cdda-b2-seven-games-study/build.sh. The start-up routine sets the floating-point mode again
before six of its seven calls. This script takes that arithmetic out of a copy that exists in memory only, and asks K-UI's own
checks again. Nothing is written to disk. It prints addresses and answers, no program bytes.
"""
import os
import re
import struct
import subprocess
import sys
import zlib

BASE = 0x8C010000
START, END = 0x8C06DC4C, 0x8C06DD1A           # the start-up routine
CALL = 0x8C06DCCA                             # its call to the controller routine
MASK = 0xFFE7FFFF                             # clears the precision and transfer-size bits of the mode
NOP = 0x0009


def main():
    prog, tools = sys.argv[1:3]
    data = open(prog, 'rb').read()
    half = lambda a: struct.unpack_from('<H', data, a - BASE)[0]
    word = lambda a: struct.unpack_from('<I', data, a - BASE)[0]
    literal = lambda a: word((a & ~3) + 4 + 4 * (half(a) & 255)) if half(a) >> 12 == 0xD else None

    # One set is: read the mode, load a mask, AND, write the mode.
    out, sets = set(), 0
    for a in range(START, END, 2):
        if half(a) & 0xF0FF != 0x006A:
            continue
        reg, masks, sets = half(a) >> 8 & 15, set(), sets + 1
        out.add(a)
        for b in range(a - 6, a + 20, 2):
            if literal(b) == MASK:
                out.add(b)
                masks.add(half(b) >> 8 & 15)
        for b in range(a + 2, a + 24, 2):
            if half(b) & 0xF00F == 0x2009 and half(b) >> 8 & 15 == reg and half(b) >> 4 & 15 in masks:
                out.add(b)
            if half(b) == 0x406A | reg << 8:
                out.add(b)
                break
    calls = [a for a in range(START, END, 2) if half(a) & 0xF0FF == 0x400B]
    print('program: %s bytes, CRC-32 %08X' % (format(len(data), ','), zlib.crc32(data)))
    print('start-up routine %08X to %08X: %d calls through a register, %d sets of mode arithmetic, %d instructions'
          % (START, END, len(calls), sets, len(out)))
    loads = {literal(a): a for a in range(CALL - 16, CALL, 2) if literal(a)}
    print('controller call %08X: buffer 1 is loaded %d place before it, buffer 2 %d places; K-UI reads 4 places back'
          % (CALL, (CALL - loads[0x8C30BA60]) // 2, (CALL - loads[0x8C317A80]) // 2))

    def ask(name, image):
        fd = os.memfd_create('trial')
        os.write(fd, bytes(image))
        r = subprocess.run([os.path.join(tools, 'admit'), '37ff'], pass_fds=(fd,), stdout=subprocess.PIPE, check=True,
                           input=('1440 trial\t/proc/self/fd/%d\n' % fd).encode())
        os.close(fd)
        text = r.stdout.decode('latin1')
        root = re.search(r'layout=yes.* root=([0-9A-F]{8})', text)
        pool = re.search(r'start-up call proved yes at ([0-9A-F]{8})', text)
        print('%-55s | controller %-14s | pool start %-15s | whole launch check %s' % (
            name, 'found ' + root.group(1) if root else 'refused', 'proved ' + pool.group(1) if pool else 'not proved',
            'yes' if 'the whole launch proof: A RECORD' in text else 'no'))

    def copy(blank, close_up):
        image = bytearray(data)
        for a in blank:
            struct.pack_into('<H', image, a - BASE, NOP)
        if close_up:                          # buffer 2's load moves one place on, over the AND; its literal stays the same
            a = loads[0x8C317A80]
            struct.pack_into('<HH', image, a - BASE, NOP, half(a))
        return image

    near = {a for a in out if CALL - 10 <= a < CALL}
    ask('as it is', data)
    ask('mode arithmetic out', copy(out, False))
    ask('only at the controller call: arithmetic out, loads close', copy(near, True))
    ask('mode arithmetic out, loads close', copy(out, True))


main()
