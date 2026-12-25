#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The instruction words that bound each port a game does not pass as a
constant.

usage: python3 -I port_bounds.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. Printed: addresses, opcode words and constants. No game bytes.

port_sweep.py finds, for each program, the calls of its sound routines
where the port is not a constant on every path. Here each of those calls
is named under a bound, with the words that make the bound, read by eye
in the listing and checked against the file:

  word    the 16-bit instruction at an address
  load    a PC-relative load at an address, and the literal it reads
  holds   every value a register can have on arrival at an address, over
          all paths (paths.py)
  frame   in a range, the instructions that store through r15 or copy
          r15: the list must be exactly the one given, so nothing else
          writes the loop's counters

The calls bounded here must be exactly the calls port_sweep.py finds.

For Bangai-O the engine keeps its own map of ports. Its words are listed
the same way: the three immediates the row changes, the check of the
direct channel, and the loops over all 64 handles.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from paths import Paths  # noqa: E402
from port_sweep import constant, survey  # noqa: E402
from programs import BASE, TREASURE, half, load, word  # noqa: E402
from sh4dis import dis  # noqa: E402


def W(address, value, meaning=""):
    return ("word", address, value, meaning)


def L(address, register, literal, meaning=""):
    return ("load", address, register, literal, meaning)


def LW(address, register, literal, meaning=""):
    return ("loadw", address, register, literal, meaning)


def H(address, register, values, meaning=""):
    return ("holds", address, register, set(values), meaning)


def F(low, high, addresses, meaning=""):
    return ("frame", low, high, sorted(addresses), meaning)


def frame_touch(op):
    """Stores through r15, pushes, and copies of r15."""
    return (op & 0xFF00 == 0x1F00 or op & 0xFFF0 in (0x80F0, 0x81F0)
            or (op & 0xFF00 == 0x2F00 and op & 15 in (0, 1, 2, 4, 5, 6))
            or (op & 0xFF00 == 0x0F00 and op & 15 in (4, 5, 6))
            or (op & 0xFF00 == 0xFF00 and op & 15 in (7, 0xA, 0xB))
            or op & 0xFF0F in (0x4F02, 0x4F03) or op & 0xF0FF == 0x60F3)


def coaster_loop(S, row, r9_zero):
    """The speed-sound loop of the Coaster Works engine, from the status
    call S. It keeps a count in the frame at 8, the play port at 4 and the
    index at 12."""
    return [
        W(S - 0x8E, 0xE405, "mov #5,r4: the most ports the loop takes"),
        W(S - 0x68, 0x035A, "sts fpul,r3: the count, from the car's speed"),
        W(S - 0x66, 0x3347, "cmp/gt r4,r3"),
        W(S - 0x64, 0xA020, "bra S-0x20"),
        W(S - 0x62, 0x1F32, "mov.l r3,@(8,r15): the count"),
        W(S - 0x20, 0x8F01, "bf.s S-0x1a: when the count is 5 or less"),
        W(S - 0x1E, 0x0009, "nop"),
        W(S - 0x1C, 0x1F42, "mov.l r4,@(8,r15): else the count is 5"),
        W(S - 0x1A, 0xE303, "mov #3,r3"),
        W(S - 0x18, 0x6093, "mov r9,r0"),
        W(S - 0x16, 0x6A33, "mov r3,r10: the status port starts at 3"),
        W(S - 0x14, 0x81F6, "mov.w r0,@(12,r15): the index starts at r9"),
        W(S - 0x12, 0x1F31, "mov.l r3,@(4,r15): the play port starts at 3"),
        W(S - 0x0A, 0x53F2, "mov.l @(8,r15),r3"),
        W(S - 0x06, 0x4315, "cmp/pl r3"),
        W(S - 0x04, 0x8B2F, "bf: no port when the count is 0 or less"),
        L(S - 0x02, 3, row["status"], "the status routine"),
        W(S, 0x430B, "jsr @r3"),
        W(S + 0x02, 0x64A3, "mov r10,r4: status(port)"),
        W(S + 0x28, 0x2F96, "mov.l r9,@-r15"),
        W(S + 0x38, 0x2F46, "mov.l r4,@-r15: two pushes, the frame is 8 lower"),
        W(S + 0x40, 0x4C0B, "jsr @r12: play"),
        W(S + 0x42, 0x54F3, "mov.l @(12,r15),r4: the play port, at 4 of the frame"),
        W(S + 0x44, 0x7F08, "add #8,r15"),
        W(S + 0x46, 0x85F6, "mov.w @(12,r15),r0"),
        W(S + 0x48, 0x7001, "add #1,r0"),
        W(S + 0x4A, 0x81F6, "mov.w r0,@(12,r15): index + 1"),
        W(S + 0x4C, 0x53F1, "mov.l @(4,r15),r3"),
        W(S + 0x4E, 0x7301, "add #1,r3"),
        W(S + 0x50, 0x1F31, "mov.l r3,@(4,r15): play port + 1"),
        W(S + 0x52, 0x85F6, "mov.w @(12,r15),r0"),
        W(S + 0x54, 0x52F2, "mov.l @(8,r15),r2: the count"),
        W(S + 0x56, 0x600D, "extu.w r0,r0"),
        W(S + 0x58, 0x3023, "cmp/ge r2,r0"),
        W(S + 0x5A, 0x8FD0, "bf.s S-0x02: again while the index is below the count"),
        W(S + 0x5C, 0x7A01, "add #1,r10: status port + 1"),
        W(r9_zero, 0xE900, "mov #0,r9"),
        H(S - 0x18, 9, ["0"], "r9 is 0 where the index starts"),
        H(S - 0x66, 4, ["5"], "r4 is 5 at the compare"),
        H(S + 0x40, 12, ["%x" % row["play"]], "r12 is the play routine"),
        F(S - 0x1A, S + 0x5E, [S - 0x14, S - 0x12, S - 0x0C, S + 0x28, S + 0x38, S + 0x4A, S + 0x50],
          "the index, the play port, one other slot (20) and the two pushes"),
    ]


def clamp(P, row):
    """The clamp the Coaster Works engine and Jet Coaster Dream 2 share,
    from its play call P."""
    return [
        W(P - 0x20, 0x6DE0, "mov.b @r14,r13"),
        W(P - 0x1E, 0xE307, "mov #7,r3"),
        W(P - 0x1C, 0x6DDC, "extu.b r13,r13: 0..255"),
        W(P - 0x1A, 0x62DD, "extu.w r13,r2"),
        W(P - 0x18, 0x3237, "cmp/gt r3,r2"),
        W(P - 0x16, 0x8F01, "bf.s P-0x10: when it is 7 or less"),
        W(P - 0x14, 0x2FB6, "mov.l r11,@-r15"),
        W(P - 0x12, 0x6D33, "mov r3,r13: else 7"),
        W(P - 0x10, 0x2FB6, "mov.l r11,@-r15"),
        W(P - 0x0E, 0x64DD, "extu.w r13,r4: the port, 0..7"),
        L(P - 0x08, 3, row["play"], "the play routine"),
        W(P, 0x430B, "jsr @r3: play"),
        W(P + 0x02, 0x1F42, "mov.l r4,@(8,r15): the port, kept"),
        W(P + 0x06, 0x420B, "jsr @r2"),
        W(P + 0x08, 0x7F08, "add #8,r15: the kept port is now at 0"),
        L(P + 0x10, 3, row["pitch"], "the pitch routine"),
        W(P + 0x1A, 0x430B, "jsr @r3: pitch"),
        W(P + 0x1C, 0x64F2, "mov.l @r15,r4: the kept port"),
        F(P + 0x04, P + 0x1A, [], "nothing stores in the frame between the two calls"),
    ]


def treasure(row):
    """The Bangai-O engine: its own map of the 64 ports."""
    init = row["sound_init"]
    queue, direct, flush, fade = (init + TREASURE[name] for name in ("queue", "direct", "flush", "fade"))
    return [
        ("the sound initializer opens 64 ports and ignores the answers", "64 opens", [], [
            LW(init + 0x7C, 11, 0x100, "256 bytes: 64 handles"),
            L(init + 0x80, 12, row["open"], "the library's one-shot port open"),
            W(init + 0x82, 0x3B4C, "add r4,r11: the table's end"),
            W(init + 0x84, 0x4C0B, "jsr @r12: open"),
            W(init + 0x86, 0x64D3, "mov r13,r4: the handle's cell"),
            W(init + 0x88, 0x7D04, "add #4,r13"),
            W(init + 0x8A, 0x3DB2, "cmp/hs r11,r13"),
            W(init + 0x8C, 0x8BFA, "bf: the answer in r0 is not read"),
        ]),
        ("the queue takes 29 new sounds a frame", "limit 29", [], [
            W(queue + 0x14, 0x61D1, "mov.w @r13,r1: the count this frame"),
            W(queue + 0x90, 0xE31D, "mov #29,r3  <- the row writes mov #28,r3"),
            W(queue + 0x92, 0x3133, "cmp/ge r3,r1"),
            W(queue + 0x94, 0x890B, "bt: refused at 29"),
        ]),
        ("the flush plays each queued sound on the next of 29 port pairs: ports 0..57", "ports 0..57", [], [
            W(flush + 0x58, 0x60E2, "mov.l @r14,r0: the pair index"),
            W(flush + 0x5A, 0xD23E, "mov.l stop,r2"),
            W(flush + 0x5C, 0x6303, "mov r0,r3"),
            W(flush + 0x5E, 0x04DC, "mov.b @(r0,r13),r4: the pair's toggle, 0 or 1"),
            W(flush + 0x60, 0x4300, "shll r3: index * 2"),
            L(flush + 0x62, 0, row["table"], "the handle table"),
            W(flush + 0x64, 0x343C, "add r3,r4: port = index * 2 + toggle"),
            W(flush + 0x66, 0x644F, "exts.w r4,r4"),
            W(flush + 0x68, 0x4408, "shll2 r4"),
            W(flush + 0x6A, 0x420B, "jsr @r2: stop"),
            W(flush + 0x6C, 0x044E, "mov.l @(r0,r4),r4: the handle"),
            W(flush + 0xA8, 0x63E2, "mov.l @r14,r3"),
            W(flush + 0xAC, 0x7301, "add #1,r3"),
            W(flush + 0xAE, 0x6133, "mov r3,r1"),
            W(flush + 0xB0, 0x2E32, "mov.l r3,@r14"),
            W(flush + 0xB2, 0x420B, "jsr @r2: the remainder helper, r1 mod r0"),
            W(flush + 0xB4, 0xE01D, "mov #29,r0  <- the row writes mov #28,r0"),
            W(flush + 0xB6, 0x2E02, "mov.l r0,@r14: index = (index + 1) mod 29"),
        ]),
        ("the direct routine takes channel 0, 1 or 2 and plays on pair 29 + channel: ports 58..63", "ports 58..63", [], [
            W(direct + 0x14, 0x6B53, "mov r5,r11: the channel"),
            W(direct + 0x1A, 0xE203, "mov #3,r2"),
            W(direct + 0x1C, 0x63BF, "exts.w r11,r3"),
            W(direct + 0x1E, 0x3323, "cmp/ge r2,r3"),
            W(direct + 0x20, 0x8B01, "bf: goes on when the channel is below 3"),
            W(direct + 0x22, 0xA046, "bra: else leaves"),
            W(direct + 0x24, 0xE000, "mov #0,r0: with the answer 0"),
            W(direct + 0x58, 0x6DBF, "exts.w r11,r13"),
            W(direct + 0x5A, 0x62B3, "mov r11,r2"),
            W(direct + 0x5C, 0x721D, "add #29,r2  <- the row writes add #28,r2"),
            W(direct + 0x5E, 0x3D3C, "add r3,r13: the channel's toggle"),
            L(direct + 0x60, 0, row["table"], "the handle table"),
            W(direct + 0x62, 0x64D0, "mov.b @r13,r4: the toggle, 0 or 1"),
            W(direct + 0x64, 0x4200, "shll r2: (29 + channel) * 2"),
            W(direct + 0x68, 0x342C, "add r2,r4: the port"),
            W(direct + 0x6A, 0x2F21, "mov.w r2,@r15: kept for the second use"),
            W(direct + 0x6C, 0x644F, "exts.w r4,r4"),
            W(direct + 0x6E, 0x4408, "shll2 r4"),
            W(direct + 0x70, 0x430B, "jsr @r3: stop"),
            W(direct + 0x72, 0x044E, "mov.l @(r0,r4),r4: the handle"),
            W(direct + 0x82, 0x64D0, "mov.b @r13,r4: the toggle, turned"),
            W(direct + 0x84, 0x63F1, "mov.w @r15,r3: the kept (29 + channel) * 2"),
            L(direct + 0x86, 0, row["table"], "the handle table"),
            W(direct + 0x88, 0x343C, "add r3,r4: the port"),
            W(direct + 0x8A, 0x6D4F, "exts.w r4,r13"),
            W(direct + 0x8C, 0x4D08, "shll2 r13"),
            W(direct + 0x8E, 0x0DDE, "mov.l @(r0,r13),r13: the handle"),
            W(direct + 0x90, 0x420B, "jsr @r2: play"),
        ]),
        ("the fade walks all 64 handles", "handles 0..63", [], [
            LW(fade + 0x16, 11, 0x100, "256 bytes: 64 handles"),
            L(fade + 0x1A, 4, row["table"], "the handle table"),
            W(fade + 0x1E, 0x3B4C, "add r4,r11: its end"),
            W(fade + 0x20, 0x6E43, "mov r4,r14"),
            W(fade + 0x26, 0x4C0B, "jsr @r12: the library's volume call"),
            W(fade + 0x28, 0x64E6, "mov.l @r14+,r4: the next handle"),
            W(fade + 0x2A, 0x3EB2, "cmp/hs r11,r14"),
            W(fade + 0x2C, 0x8BF9, "bf"),
        ]),
    ]


def bounds(row):
    """[(title, what it bounds, the calls it covers, checks)], highest port."""
    key = row["id"]
    if row["engine"] == "treasure":
        return treasure(row), 63
    if key in ("160", "161", "606"):
        S, P, zero = {"161": (0x8C01ACE8, 0x8C02532E, 0x8C01AA36),
                      "160": (0x8C01B220, 0x8C025972, 0x8C01AF6E),
                      "606": (0x8C01A51C, 0x8C024842, 0x8C01A26A)}[key]
        return [
            ("the speed-sound loop: status and play on ports 3 to 3 + count - 1, count 5 at most", "ports 3..7",
             [S, S + 0x40], coaster_loop(S, row, zero)),
            ("a clamped byte: play and pitch on min(byte, 7)", "ports 0..7", [P, P + 0x1A], clamp(P, row)),
        ], 7
    if key == "607":
        P = 0x8C02DBB6
        return [
            ("a loop: status and play on ports 10 to 10 + count - 1, count 10 at most", "ports 10..19",
             [0x8C01FCEA, 0x8C01FD34], [
                W(0x8C01FC46, 0xE40A, "mov #10,r4"),
                W(0x8C01FC64, 0x0B5A, "sts fpul,r11: the count"),
                W(0x8C01FC66, 0x3B47, "cmp/gt r4,r11"),
                W(0x8C01FC68, 0x8F01, "bf.s: when the count is 10 or less"),
                W(0x8C01FC6A, 0xE900, "mov #0,r9"),
                W(0x8C01FC6C, 0x6B43, "mov r4,r11: else the count is 10"),
                W(0x8C01FC74, 0x4B15, "cmp/pl r11"),
                W(0x8C01FC78, 0x6D43, "mov r4,r13: the status port starts at 10"),
                W(0x8C01FC82, 0x6E43, "mov r4,r14: the play port starts at 10"),
                W(0x8C01FC84, 0x6A93, "mov r9,r10: the index starts at 0"),
                W(0x8C01FC86, 0xA02D, "bra 8c01fce4"),
                W(0x8C01FCE4, 0x8F2F, "bf.s: no port when the count is 0 or less"),
                L(0x8C01FCE8, 2, row["status"], "the status routine"),
                W(0x8C01FCEA, 0x420B, "jsr @r2"),
                W(0x8C01FCEC, 0x64D3, "mov r13,r4: status(port)"),
                L(0x8C01FD1C, 1, row["play"], "the play routine"),
                W(0x8C01FD34, 0x410B, "jsr @r1"),
                W(0x8C01FD36, 0x64E3, "mov r14,r4: play(port)"),
                W(0x8C01FD3A, 0x7A01, "add #1,r10"),
                W(0x8C01FD3C, 0x63AD, "extu.w r10,r3"),
                W(0x8C01FD3E, 0x33B3, "cmp/ge r11,r3"),
                W(0x8C01FD40, 0x7E01, "add #1,r14"),
                W(0x8C01FD42, 0x8FD1, "bf.s 8c01fce8: again while the index is below the count"),
                W(0x8C01FD44, 0x7D01, "add #1,r13"),
                H(0x8C01FC66, 4, ["a"], "r4 is 10 at the compare"),
                H(0x8C01FD3E, 11, ["a", "x@8c01fc64"], "the count at the loop's end: 10, or the value that was 10 or less"),
            ]),
            ("a loop of 6: play on port 50 + index", "ports 50..55", [0x8C023EEA], [
                W(0x8C023CDA, 0xE900, "mov #0,r9"),
                H(0x8C023E76, 9, ["0"], "r9 is still 0"),
                W(0x8C023E76, 0x2F91, "mov.w r9,@r15: the index starts at 0"),
                W(0x8C023E7E, 0x6BF1, "mov.w @r15,r11"),
                W(0x8C023ECC, 0x2F96, "mov.l r9,@-r15"),
                W(0x8C023ED0, 0x2F96, "mov.l r9,@-r15: two pushes, the frame is 8 lower"),
                W(0x8C023ED6, 0x63F3, "mov r15,r3"),
                W(0x8C023EDC, 0x7308, "add #8,r3"),
                W(0x8C023EE0, 0x6431, "mov.w @r3,r4: the index"),
                L(0x8C023EE6, 3, row["play"], "the play routine"),
                W(0x8C023EEA, 0x430B, "jsr @r3"),
                W(0x8C023EEC, 0x7432, "add #50,r4: play(50 + index)"),
                W(0x8C023EEE, 0x7F08, "add #8,r15"),
                W(0x8C023EF8, 0x63F1, "mov.w @r15,r3"),
                W(0x8C023EFA, 0xE206, "mov #6,r2"),
                W(0x8C023EFC, 0x7301, "add #1,r3"),
                W(0x8C023EFE, 0x2F31, "mov.w r3,@r15: index + 1"),
                W(0x8C023F00, 0x633F, "exts.w r3,r3"),
                W(0x8C023F02, 0x3323, "cmp/ge r2,r3"),
                W(0x8C023F04, 0x8BB9, "bf 8c023e7a: again while the index is below 6"),
                F(0x8C023E7A, 0x8C023F06, [0x8C023E7C, 0x8C023E90, 0x8C023EBA, 0x8C023ECC, 0x8C023ED0,
                                           0x8C023ED2, 0x8C023ED6, 0x8C023EFE],
                  "the index store, the two pushes, and five copies of r15 that are only read through"),
            ]),
            ("a clamped byte: play and pitch on min(byte, 7)", "ports 0..7", [P, P + 0x1A], clamp(P, row)),
        ], 55
    if key == "095":
        return [
            ("the delayed-play queue: play on its slot number, 15 slots", "ports 0..14", [0x8C014080], [
                W(0x8C014038, 0xEB00, "mov #0,r11"),
                W(0x8C01403C, 0x6EB3, "mov r11,r14: the slot starts at 0"),
                W(0x8C014040, 0xEA0F, "mov #15,r10"),
                W(0x8C014080, 0xBF40, "bsr play"),
                W(0x8C014082, 0x64ED, "extu.w r14,r4: play(slot)"),
                W(0x8C014086, 0x7E01, "add #1,r14"),
                W(0x8C014088, 0x62ED, "extu.w r14,r2"),
                W(0x8C01408A, 0x32A3, "cmp/ge r10,r2"),
                W(0x8C01408C, 0x8BDE, "bf 8c01404c: again while the slot is below 15"),
                H(0x8C01408A, 10, ["f"], "r10 is 15 at the compare"),
            ]),
            ("a player's side byte: play on 1 + byte; the byte is stored as 0 or 1", "ports 1..2",
             [0x8C027BFC, 0x8C027C1E], [
                LW(0x8C027BDC, 3, 0x48C, "a player's record is 0x48c bytes"),
                W(0x8C027BDE, 0x69AC, "extu.b r10,r9: the player"),
                W(0x8C027BE4, 0x293E, "mulu.w r3,r9"),
                W(0x8C027BF0, 0x091A, "sts macl,r9"),
                W(0x8C027BF2, 0xE03B, "mov #59,r0"),
                W(0x8C027BF4, 0x6493, "mov r9,r4"),
                W(0x8C027BF6, 0x34BC, "add r11,r4"),
                W(0x8C027BF8, 0x044C, "mov.b @(r0,r4),r4: the byte at 59 of the record"),
                W(0x8C027BFA, 0x644C, "extu.b r4,r4"),
                W(0x8C027BFC, 0x420B, "jsr @r2: play"),
                W(0x8C027BFE, 0x7401, "add #1,r4: play(1 + byte)"),
                W(0x8C027C08, 0x6493, "mov r9,r4"),
                W(0x8C027C0C, 0x34BC, "add r11,r4"),
                W(0x8C027C10, 0xE03B, "mov #59,r0"),
                W(0x8C027C14, 0x044C, "mov.b @(r0,r4),r4"),
                W(0x8C027C1C, 0x644C, "extu.b r4,r4"),
                W(0x8C027C1E, 0x430B, "jsr @r3: play"),
                W(0x8C027C20, 0x7401, "add #1,r4: play(1 + byte)"),
                H(0x8C027BF6, 11, ["8c19c4a4"], "r11 is the table of player records"),
                # the only stores of that byte found (field_stores.py): the match initializer
                L(0x8C02165C, 6, 0x8C19C4A4, "the table of player records"),
                W(0x8C02165E, 0xE03B, "mov #59,r0"),
                LW(0x8C021660, 11, 0x918, "two records on"),
                W(0x8C021662, 0xE400, "mov #0,r4"),
                LW(0x8C021664, 5, 0x48C, "one record on"),
                W(0x8C021666, 0x6163, "mov r6,r1"),
                LW(0x8C021668, 10, 0xDA4, "three records on"),
                W(0x8C02166A, 0x6913, "mov r1,r9"),
                W(0x8C02166E, 0x3B6C, "add r6,r11"),
                W(0x8C021670, 0x3A6C, "add r6,r10"),
                W(0x8C021674, 0x395C, "add r5,r9"),
                W(0x8C021678, 0xEE01, "mov #1,r14"),
                W(0x8C02167C, 0x0144, "mov.b r4,@(r0,r1): player 0 gets 0"),
                W(0x8C021680, 0x09E4, "mov.b r14,@(r0,r9): player 1 gets 1"),
                W(0x8C021684, 0x0B44, "mov.b r4,@(r0,r11): player 2 gets 0"),
                W(0x8C021688, 0x0AE4, "mov.b r14,@(r0,r10): player 3 gets 1"),
            ]),
        ], 14
    raise KeyError(key)


def check(d, paths, item):
    kind = item[0]
    if kind == "word":
        address, value, meaning = item[1:]
        got = half(d, address)
        note = meaning.split(": ", 1)[1] if ": " in meaning else meaning[meaning.find("<-"):] if "<-" in meaning else ""
        return got == value, ("%08x %04x  %-24s %s" % (address, got, dis(d, address)[0].split(" ;")[0], note)).rstrip()
    if kind in ("load", "loadw"):
        address, register, literal, meaning = item[1:]
        op = half(d, address)
        if kind == "load":
            fine = op >> 12 == 0xD and op >> 8 & 15 == register
            got = word(d, (address & ~3) + 4 + (op & 255) * 4)
        else:
            fine = op >> 12 == 0x9 and op >> 8 & 15 == register
            got = half(d, address + 4 + (op & 255) * 2)
        return fine and got == literal, "%08x %04x  %-24s %s" % (
            address, op, "mov.%s =%x,r%d" % ("l" if kind == "load" else "w", got, register), meaning)
    if kind == "holds":
        address, register, values, meaning = item[1:]
        got = paths.values(address, register, after_slot=False)
        return got == values, "%08x       %-24s %s%s" % (
            address, "r%d can hold: %s" % (register, " | ".join(sorted(got))), meaning,
            "" if got == values else " (expected %s)" % " | ".join(sorted(values)))
    low, high, addresses, meaning = item[1:]
    got = [at for at in range(low, high, 2) if frame_touch(half(d, at))]
    return got == addresses, "%08x..%08x  frame touched at: %s%s (%s)" % (
        low, high, " ".join("%08x" % a for a in got) or "nowhere",
        "" if got == addresses else " (expected %s)" % " ".join("%08x" % a for a in addresses), meaning)


def one(path):
    d, sha, row = load(path)
    if row is None:
        print("%s: not one of the eight programs" % sha)
        return False
    paths = Paths(d)
    print("== %s" % row["name"])
    print("program %s, %d bytes" % (sha, len(d)))
    good = True
    entries, highest = bounds(row)
    covered = []
    total = 0
    for title, what, sites, checks in entries:
        print("  %s -> %s" % (title, what))
        if sites:
            print("    calls: %s" % " ".join("%08x" % a for a in sites))
        covered += sites
        for item in checks:
            fine, text = check(d, paths, item)
            good &= fine
            total += 1
            print("    %s%s" % (text, "" if fine else "   <- NOT AS EXPECTED"))
    if row["engine"] != "treasure":
        found = []
        top = -1
        for name in ("play", "status", "stop", "volume", "pitch"):
            for key, sites in survey(d, paths, row[name], 4)[2].items():
                values = key.split(" | ")
                if all(constant(value) for value in values):
                    top = max([top] + [int(value, 16) for value in values])
                else:
                    found += sites
        same = sorted(found) == sorted(covered)
        good &= same
        print("  the calls port_sweep.py finds with a port that is not a constant on every path: %s" % " ".join("%08x" % a for a in sorted(found)))
        print("    they are the calls bounded here: %s" % ("yes" if same else "NO"))
        print("  highest port as a constant %d, highest bounded port %d: the game asks for ports 0..%d" % (top, highest, max(top, highest)))
    else:
        print("  the engine's map as shipped: rotation ports 0..57, direct ports 58..63, the fade all 64")
    print("  %d checks, all as expected: %s" % (total, "yes" if good else "NO"))
    return good


def main():
    results = [one(path) for path in sys.argv[1:]]
    print("%d of %d programs as expected" % (sum(results), len(results)))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
