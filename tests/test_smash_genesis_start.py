#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A Genesis game of Smash Pack, from the menu's launcher to the way back.

The owner's own programs run in tests/sh4_mini.py with the two built modules:
the menu's launcher reads through K-UI's word and enters GINXFER, GINXFER ends
in the hand-over, which reads the start module from the card; that checks the
save card, reads the emulator, puts the small virtual VMU beside it and enters
it. What the emulator finds must be what GINXFER alone would have left it, but
for the words of docs/smash-genesis-start-spec.md. Then the emulator's calls
into the companion: the card in the request list, saves with a power cut at
every write, the read of the game's file, and the reset.

Modelled from outside: the card (at the block functions; the SD commands and
the streams below them have tests/test_smash_genesis_card.c), the menu's raw
reader, the Maple chip's answers. Checksums and copies are done by Python. No
cache, interrupt or time is modelled.

Usage: test_smash_genesis_start.py GENESIS-BUILD MENU-BUILD DISC-FILES [PART...]
"""
import hashlib
import multiprocessing
import os
import random
import re
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / d) for d in ('tests', 'tools')]
from pack_hook_model import word, poke, place  # noqa: E402
from test_smash_menu_start import Start, takes_config  # noqa: E402

NM = ROOT / '.deps/sh-elf/bin/sh-elf-nm'
RAW, HAND, RUNTIME_END = 0xAC008100, 0xAC008300, 0xAC00B800
MODULE, COMPANION, COMPANION_END = 0x8CC00000, 0x8CBF8000, 0x8CC00000
LOAD, CONTEXT, GIN, FILE = 0x8C010000, 0x8C19EE60, 0x8CFD0000, 0x8CC00000
BASE, JOURNAL, IDENTITY = 8200, 9190, 10190                     # the template's save card
SECTORS, PROBE = 1048576, 0x20000000
ENGINE_LBA, ROM_LBA, ROM_SECTORS = 45200, 46500, 700
BACK = 0x8C0F0000
ROWS = {'SONIC1': 'SONIC1.SGA   MODE0 SKIP1 SOUND0', 'SHFORCE': 'SHFORCE.SGA  MODE0 SKIP0 SOUND1',
        'ALTBEAST': 'ALTBEAST.SGA MODE2 SKIP0 SOUND0'}
NEXT = {'SONIC1': 'STRAGE2 ', 'SHFORCE': 'SONIC1  ', 'ALTBEAST': 'COLUMNS '}


class PowerCut(Exception):
    pass


def names(elf):
    text = subprocess.run([str(NM), str(elf)], check=True, capture_output=True, text=True).stdout
    return {n.lstrip('_'): int(a, 16) for a, n in re.findall(r'^([0-9a-f]+) \w (\S+)$', text, re.M)}


class Card:
    """Blocks by number. Everything but the save card is read only."""

    def __init__(self, files, disc):
        self.blocks, self.cut, self.writes, self.reads, self.fail = {}, None, 0, 0, None
        self.cid = (files / 'cid.bin').read_bytes()
        base = (files / 'base.bin').read_bytes()
        for i in range(256):
            self.blocks[BASE + i] = base[512 * i:512 * i + 512]
        for i in range(2):
            self.blocks[JOURNAL + i] = bytes(512)
        self.blocks[IDENTITY] = (files / 'identity.bin').read_bytes()
        for name, lba in (('genesis.cap', 30000), ('menu.cap', 38000)):
            data = (files / name).read_bytes()
            for i in range(len(data) // 512):
                self.blocks[lba + i if i < 40 else lba + 900 + i - 40] = data[512 * i:512 * i + 512]
        self.disc = disc

    def track(self, sector):
        """A raw sector of the disc, MODE1."""
        fad = sector + 45000 + 150
        m, s, f = fad // 4500, fad // 75 % 60, fad % 75
        head = b'\0' + b'\xFF' * 10 + b'\0' + bytes(v // 10 << 4 | v % 10 for v in (m, s, f)) + b'\x01'
        for lba, data in self.disc:
            at = (sector + 45000 - lba) * 2048
            if 0 <= at < len(data):
                return head + data[at:at + 2048].ljust(2048, b'\xE5') + bytes(288)
        return head + bytes(2336)

    def read(self, lba):
        self.reads += 1
        if lba in self.blocks:
            return self.blocks[lba]
        for first, card, count in ((0, 100000, 1001), (1001, 300000, 5003), (6004, 200000, 7778)):
            if card <= lba < card + count:
                at = (first + lba - card) * 512
                raw = self.track(at // 2352) + self.track(at // 2352 + 1)
                return raw[at % 2352:at % 2352 + 512]
        sys.exit('FAIL: nothing lies at block %d' % lba)

    def write(self, lba, data):
        assert BASE <= lba < BASE + 256 or JOURNAL <= lba < JOURNAL + 2, 'a write to block %d' % lba
        self.writes += 1
        if self.cut is not None and self.writes == self.cut[0]:
            kept = self.cut[1]
            self.blocks[lba] = data[:kept] + self.blocks[lba][kept:]
            raise PowerCut
        self.blocks[lba] = data


class Full(Start):
    """The machine with what GINXFER and the entries around it use besides."""
    push = {0x4013: 'gbr', 0x4023: 'vbr', 0x4033: 'ssr', 0x4043: 'spc'}
    pop = {0x4017: 'gbr', 0x4027: 'vbr', 0x4037: 'ssr', 0x4047: 'spc'}

    def _execute(self, op, in_slot):
        r, n, k = self.r, op >> 8 & 15, op & 0xF0FF
        if op & 0xF00F == 0x2007:                           # div0s Rm,Rn
            self.q, self.m = r[n] >> 31, r[op >> 4 & 15] >> 31
            self.t = self.q ^ self.m
        elif k in self.push:
            r[n] = (r[n] - 4) & 0xFFFFFFFF
            self.write(r[n], getattr(self, self.push[k]), 4)
        elif k in self.pop:
            setattr(self, self.pop[k], self.read(r[n], 4))
            r[n] = (r[n] + 4) & 0xFFFFFFFF
        elif k == 0x00A3 and not in_slot:       # cache lines are not modelled: a loop that empties them is cut short
            tail = [self.read_code(self.pc + i) for i in (2, 4, 6)]
            count, end = tail[0] >> 8 & 15, tail[1] >> 4 & 15
            if tail == [0x4010 | count << 8, 0x8FFC, 0x7020 | n << 8] and r[count] > 1:
                r[n], r[count] = r[n] + 32 * (r[count] - 1) & 0xFFFFFFFF, 1
            elif tail == [0x7020 | n << 8, 0x3002 | n << 8 | end << 4, 0x8BFB] and r[n] + 32 < r[end]:
                r[n] += (r[end] - 1 - r[n]) // 32 * 32
        else:
            super()._execute(op, in_slot)

    def step(self):
        """GINXFER's copy, and its search for a place to put its words, at once."""
        r = self.r
        if self.pc == GIN + 0x2016 and r[0] == 0:
            size = 4 * r[3]
            at = r[1] & 0xFFFFFF
            place(self, r[2], bytes(self.ram[at:at + size]))
            r[0], self.pc = size, GIN + 0x2020
        elif self.pc == GIN + 0x2040 and r[1] > 1:
            at = r[2] & 0xFFFFFF
            words = struct.unpack_from('<%dI' % r[1], self.ram, at)
            skip = words.index(r[5]) if r[5] in words else r[1]
            r[2], r[1] = r[2] + 4 * skip & 0xFFFFFFFF, r[1] - skip
            if not r[1]:
                self.pc = GIN + 0x207A
            elif not skip:
                super().step()
        else:
            super().step()


class Console(Full):
    """The machine with the card behind the block functions of one program."""

    def __init__(self, card):
        super().__init__()
        self.card, self.calls, self.raw, self.lent = card, {}, 0, False
        self.regs = {}
        self.use({})

    def read(self, a, w):
        if 0x005F0000 <= (a & 0x1FFFFFFF) < 0x00600000:
            return self.regs.get(a & 0x1FFFFFFF, 0)
        return super().read(a, w)

    def bytes(self, a, n):
        return bytes(self.ram[a & 0xFFFFFF:(a & 0xFFFFFF) + n])

    def use(self, symbols):
        """Which functions are answered here."""
        self.symbols = symbols
        self.calls = {symbols[n]: getattr(self, 'do_' + n.split('.')[0]) for n in (
            'memcpy', 'memset', 'memcmp', 'kui_retail_crc32', 'crc32_fast.constprop.0', 'kui_cold_load_crc32',
            'lean_sd_in', 'lean_sd_out', 'genesis_io_open', 'genesis_io_close', 'genesis_io_blocks',
            'genesis_io_sectors', 'kui_sci_sd_healthy', 'kui_sha256_init', 'kui_sha256_update', 'kui_sha256_digest',
            'kui_smash_return_fault_display', 'kui_smash_return_progress', 'kui_native_return_quiesce',
            'kui_smash_native_return_ram_clear') if n in symbols}
        self.calls[RAW] = self.do_raw

    def do_memcpy(self, to, source, n, *_):
        place(self, to, self.bytes(source, n))
        return to

    def do_memset(self, to, value, n, *_):
        place(self, to, bytes([value & 255]) * n)
        return to

    def do_memcmp(self, a, b, n, *_):
        return int(self.bytes(a, n) != self.bytes(b, n))

    def do_kui_retail_crc32(self, crc, at, n, *_):
        return zlib.crc32(self.bytes(at, n), crc)
    do_kui_cold_load_crc32 = do_kui_retail_crc32

    def do_crc32_fast(self, at, n, *_):
        return zlib.crc32(self.bytes(at, n))

    def do_kui_sha256_init(self, at, *_):
        self.sha = {**getattr(self, 'sha', {}), at: hashlib.sha256()}

    def do_kui_sha256_update(self, at, data, n, *_):
        self.sha[at].update(self.bytes(data, n))

    def do_kui_sha256_digest(self, at, out, *_):
        place(self, out, self.sha[at].digest())

    def do_kui_smash_return_fault_display(self, reason, value, *_):
        sys.exit('FAIL: the screen shows RET %x %x (from %08x)' % (reason, value, self.pr))

    def do_kui_smash_return_progress(self, *_):
        return 0

    def do_kui_native_return_quiesce(self, *_):
        return 1

    def do_kui_smash_native_return_ram_clear(self, *_):
        place(self, LOAD, bytes(0xFF0000))

    def do_raw(self, lba, to, count, *_):
        if count == (1 | PROBE):
            assert 2048 <= lba < SECTORS
            return 0
        assert not self.lent and 0 < count < 4096
        for i in range(count):
            place(self, to + 512 * i, self.card.read(lba + i))
        self.raw += count
        return 0

    def do_genesis_io_open(self, sd, *_):
        assert not self.lent
        self.lent = True
        return 1

    def do_genesis_io_close(self, *_):
        assert self.lent
        self.lent = False
        return 1

    def do_kui_sci_sd_healthy(self, *_):
        return 1

    def do_genesis_io_blocks(self, sd, lba, count, to):
        assert self.lent and 0 < count <= 64
        for i in range(count):
            place(self, to + 512 * i, self.card.read(lba + i))
        return 0

    def do_genesis_io_sectors(self, sd, manifest, lba, count):
        to = word(self, self.r[15])
        assert self.lent and word(self, manifest + 24) == 1
        if self.card.fail == lba:
            return 0xFFFFFFFF
        for i in range(count):
            place(self, to + 2048 * i, self.card.track(lba + i - 45000)[16:2064])
        return 0

    def do_lean_sd_in(self, sd, command, lba, out):
        want, count = word(self, self.r[15]), word(self, self.r[15] + 4)
        assert self.lent
        data = self.card.cid if command == 10 else self.card.read(lba)
        assert command in (10, 17) and len(data) == count
        if out:
            place(self, out, data)
            return 0
        return 0 if data == (self.bytes(want, count) if want else bytes(count)) else 0xFFFFFFFF

    def do_lean_sd_out(self, sd, lba, data, count):
        tail = word(self, self.r[15])
        assert self.lent and count in (0, 64, 512)
        body = self.bytes(data, count) if count else b''
        self.card.write(lba, body.ljust(512, b'\0') if count == 512 else
                        body.ljust(508, b'\0') + struct.pack('<I', tail))
        return 0

    def run(self, until, limit=4_000_000):
        until = until if isinstance(until, set) else {until}
        for _ in range(limit):
            if self.pc in until:
                return
            call = self.calls.get(self.pc)
            if call is None:
                self.step()
                continue
            result = call(*self.r[4:8])
            self.pc = self.pr
            for i in range(1, 8):
                self.r[i] = 0xDEAD0000 + i
            self.r[0] = (result or 0) & 0xFFFFFFFF
        sys.exit('FAIL: step limit at %08x' % self.pc)

    def call(self, at, *arguments, until=BACK, stack=0x8C00F000):
        self.pr, self.pc, self.r[15] = BACK, at, stack
        self.r[:15] = [0x1000 + i for i in range(15)]
        self.r[4:4 + len(arguments)] = arguments
        kept = self.r[8:16]
        self.run(until)
        assert self.pr == BACK and self.r[8:16] == kept, 'registers are not kept'
        return self.r[0]


    def call_through(self, at, arguments, until):
        """A call that must end at the function it replaces, as if it had been called itself."""
        self.pr, self.pc, self.r[15] = BACK, at, 0x8C00F000
        self.r[:15] = [0x1000 + i for i in range(15)]
        self.r[4:4 + len(arguments)] = arguments
        kept = self.r[8:16]
        self.run(until)
        assert tuple(self.r[4:4 + len(arguments)]) == arguments
        if self.pr != BACK:                     # a real call: its registers are kept by the caller
            return
        assert self.r[8:16] == kept


def argv(game):
    return b''.join(t.encode() + b'\0' for t in ('\\MDE_US.BIN ' + ROWS[game]).split()).ljust(256, b'\0')


def original(disc, game):
    """What GINXFER leaves the emulator without K-UI: its memory and registers."""
    m = Full()
    place(m, 0x8CE00000, disc['MDE_US.BIN'].ljust(903 * 2048, b'\xE5'))
    place(m, GIN, disc['GINXFER.BIN'])
    head(m, disc, game)
    enter(m)
    m.go({0xAC010000})
    return m


def head(m, disc, game):
    """The launcher's copies into GINXFER's first 8 KB (8c015e60 to 8c015edc)."""
    context = disc['MDE_US.BIN'][CONTEXT - LOAD:][:8192]
    place(m, GIN + 0x10, struct.pack('<4I', 0x8CE00000, 903, 4, 1))
    place(m, GIN + 0x20, context[0x20:0xC0])
    place(m, GIN + 0xC0, row(game))
    place(m, GIN + 0x100, argv(game))
    place(m, GIN + 0x200, context[0x200:])


def row(game):
    return ('%-8s\0\\MDE_US.BIN %s\0%s\0\\M' % (game, ROWS[game], NEXT[game])).encode()[:64]


def enter(m):
    m.sr, m.r[15], m.pr, m.pc = 0x400000F0, 0x8C00F300, 0x8C015F16, GIN + 0x2000
    m.r[:15] = [0x7000 + i for i in range(15)]


def start(files, disc, build, outer, card, game):
    """The menu's launcher to the start module's first instruction."""
    hand, stage = names(outer / 'handoff.elf'), names(build / 'module.elf')
    m = Console(card)
    for i in range(0x8CC00000, 0x8D000000, 4096):       # the menu's leavings
        place(m, i, b'\xA7\x31' * 2048)
    place(m, LOAD, disc['1ST_READ.BIN'])
    place(m, RAW, (files / 'raw.bin').read_bytes())
    place(m, HAND, (outer / 'handoff.bin').read_bytes())
    place(m, hand['kui_smash_menu_loader_runtime'], (files / 'runtime.bin').read_bytes())
    place(m, hand['kui_smash_menu_loader_phase_video'], (files / 'video.bin').read_bytes())
    place(m, 0x8C0080F0, game.encode().ljust(12) + b'\x01\x04\x71\xA9')
    read = hand['kui_smash_menu_loader_read']
    assert word(m, 0x8C015E4C) == 0x8C03A73E
    poke(m, 0x8C015E4C, read)
    m.use(hand)
    # From the launcher's two file sizes on: r11 GINXFER, r14 the emulator,
    # r12 the launch data, r10 the game's row, r13 the menu's idle function.
    m.r[:16] = [0] * 16
    m.r[10], m.r[11], m.r[12], m.r[13], m.r[14], m.r[15] = 0x8C030000, 0x8C0FA000, 0x8C0F8000, 0x8C0FC000, 0x8C0FA100, \
        0x8C00F100
    place(m, 0x8C0F8000, disc['MDE_US.BIN'][CONTEXT - LOAD:][:8192])
    place(m, 0x8C0F8100, argv(game))
    place(m, 0x8C030000, row(game))
    poke(m, m.r[15] + 8, 0x8CFE0000)
    poke(m, m.r[15] + 12, 4)
    m.sr, m.pc = 0x40000000, 0x8C015D58
    sizes = {0x8C0FA000: len(disc['GINXFER.BIN']), 0x8C0FA100: len(disc['MDE_US.BIN'])}
    log = []

    def size(file, out, *_):
        poke(m, out, sizes[file])

    def file_read(file, sectors, to, *_):
        log.append((file, sectors, to))
        assert file == 0x8C0FA000 and to == GIN and sectors == 5
        place(m, to, disc['GINXFER.BIN'].ljust(10240, b'\0'))
        kept = m.r[8:], m.pr
        m.pr, m.pc = BACK, hand['kui_smash_menu_loader_redirect']
        m.r[4], m.r[5] = to, 10240
        m.run(BACK)
        assert m.r[0] == 1, 'GINXFER is not redirected'
        m.r[8:], m.pr = kept
        return 0
    others = {0x8C03A64C: size, 0x8C03A73E: file_read, 0x8C03A614: lambda *_: 0, 0x8C03AE6A: lambda *_: 0,
              0x8C0FC000: lambda *_: 0, 0x8C01FB34: lambda *_: 0, 0x8C03C9C0: lambda *_: 0, 0x8C03CA12: lambda *_: 0}
    m.calls.update(others)
    m.run(GIN + 0x2000)
    assert len(log) == 1, 'the launcher read the emulator'
    m.calls = {a: c for a, c in m.calls.items() if a not in others}
    m.run(MODULE | 0x20000000)
    m.use(stage)
    return m


def finish(m):
    """The start module, to the emulator's first instruction."""
    m.raw = 0
    m.run(0xAC010000)
    assert not m.lent and not m.raw
    return m


def again(m, card):
    """A machine at the same instruction, with another card."""
    n = Console(card)
    n.ram[:] = m.ram
    n.r = list(m.r)
    n.use(m.symbols)
    n.pc, n.pr, n.sr, n.t, n.ccr, n.vbr = m.pc, m.pr, m.sr, m.t, m.ccr, m.vbr
    return n


def compare(m, plain, disc):
    """The emulator's memory and registers against GINXFER's own."""
    want = {0x8C01019C: (0x0D000000, 0x0CFF8000)}
    companion = struct.unpack_from('<6I', m.ram, COMPANION & 0xFFFFFF)
    want.update({0x8C1CC1BC: (0x8C1CD80A, companion[1]), 0x8C1BACF0: (0x8C1CC256, companion[2]),
                 0x8C0176E0: (0x8C1A87F6, companion[3]), 0x8C0117F0: (None, 0x402BD001),
                 0x8C0117F4: (None, 0x00090009), 0x8C0117F8: (None, companion[4])})
    size = len(disc['MDE_US.BIN']) // 4
    a, b = (struct.unpack_from('<%dI' % size, x.ram, LOAD & 0xFFFFFF) for x in (plain, m))
    for at in [LOAD + 4 * i for i in range(size) if a[i] != b[i]]:
        old, new = want.pop(at)
        assert (old is None or word(plain, at) == old) and word(m, at) == new, hex(at)
    assert not want
    for name in ('r', 'sr', 'pr', 'gbr', 'vbr', 'mach', 'macl'):
        if name == 'r':                         # r0 to r7 are the other bank's on the console
            assert m.r[8:] == plain.r[8:], name
        else:
            assert getattr(m, name) == getattr(plain, name), name
    assert m.ccr & ~0x808 == 0x105 or m.ccr == 0x90D, hex(m.ccr)    # its cache settings; both caches emptied
    return companion


LIST, ANSWERS = 0x0C200000, 0x0C210000


class Game:
    """The started machine, seen from the emulator's own functions."""

    def __init__(self, m, build):
        self.m, self.build, self.companion = m, build, struct.unpack_from('<6I', m.ram, COMPANION & 0xFFFFFF)
        self.names = names(build / 'companion.elf')
        m.use(self.names)

    def exchange(self, command, data=b'', slot=2):
        """One Maple round: a controller and the card in its slot."""
        m, at, frames = self.m, LIST, []
        place(m, LIST, b'\xEE' * 4096)
        place(m, ANSWERS, b'\xFF' * 2048)
        for i, (to, c, d) in enumerate(((0x20, 9, b'\0\0\0\1'), (slot, command, data))):
            words = len(d) // 4
            place(m, at, struct.pack('<3I', words | (1 << 31 if i else 0), ANSWERS + 1024 * i,
                                     c | to << 8 | words << 24) + d)
            frames.append(at)
            at += 12 + len(d)
        before = m.bytes(LIST, 4096)
        assert m.call(self.companion[1], LIST | 0x80000000) == LIST
        sent = m.bytes(frames[1] + 8, 4)
        assert sent[1] == 0x10, 'the chip would ask slot %x' % sent[1]
        poke(m, ANSWERS, 8 | 0x20 << 16 | 3 << 24)              # the chip: a controller, no card
        place(m, ANSWERS + 4, b'\0\0\0\1' + bytes(8))
        m.call(self.companion[2], until=0x8C1CC256)
        assert m.bytes(LIST, 4096) == before, 'the request list is not as it was'
        assert word(m, ANSWERS) >> 16 & 255 == 0x20 | slot, 'the controller does not name its card'
        return m.bytes(ANSWERS + 1024, 1024)

    def load(self, block):
        reply = self.exchange(11, bytes([0, 0, 0, 2, 0, 0, 0, block]))
        assert reply[0] == 8, 'reading block %d: %x' % (block, reply[0])
        return reply[12:524]

    def save(self, block, data):
        for phase in range(4):
            reply = self.exchange(12, bytes([0, 0, 0, 2, 0, phase, 0, block]) + data[128 * phase:128 * phase + 128])
            if reply[0] != 7:
                return reply[0]
        return self.exchange(13, bytes([0, 0, 0, 2, 0, 4, 0, block]))[0]


PARTS = ('SONIC1', 'SHFORCE', 'ALTBEAST', 'saves', 'cut 1', 'cut 2', 'cut 3', 'cut 4', 'file', 'back')


def prepare(files, build, outer, engine):
    core = ['src/core/%s.c' % n for n in (
        'runtime_image', 'retail_image', 'hash', 'data', 'vmu_persist_profile', 'vmu_image', 'vmu_store', 'vmu_durable',
        'vmu_fs_witness', 'vmu_fs_admission', 'smash_card_session', 'smash_menu_capsule', 'smash_menu_collection',
        'smash_menu_loader', 'smash_menu_return', 'smash_phase_video')]
    subprocess.run(['cc', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-ffunction-sections', '-DKUI_SMASH_CARD_SESSION=1',
                    '-DKUI_SMASH_PHASE_DIAGNOSTIC=1', '-Iinclude', '-I.deps/fatfs/source',
                    'tests/test_smash_genesis_start.c', *core, '-Wl,--gc-sections', '-o', str(files / 'prepare')],
                   cwd=ROOT, check=True)
    return subprocess.run([str(files / 'prepare'), str(build.resolve() / 'retail-smash-native-menu.kui'),
                           str(outer.resolve() / 'retail-smash-menu.kui'), str(build.resolve() / 'card-profile.bin'),
                           str(outer.resolve() / 'handoff.bin'), str(engine.resolve()), str(files)],
                          check=True, env={'ASAN_OPTIONS': 'detect_leaks=0'}, capture_output=True, text=True).stdout


def part(job):
    what, files, build, outer, folder, seed_at = job
    disc = {n: (folder / n).read_bytes() for n in ('1ST_READ.BIN', 'MDE_US.BIN', 'GINXFER.BIN')}
    rom = random.Random(5).randbytes(ROM_SECTORS * 2048 - 700)
    card = Card(files, [(ENGINE_LBA, disc['MDE_US.BIN']), (ROM_LBA, rom)])
    m = start(files, disc, build, outer, card, what if what in ROWS else 'SONIC1')
    if what in ROWS:
        capsule, before = m.raw, card.reads
        companion = compare(finish(m), original(disc, what), disc)
        assert companion[0] == 0x504D4F43
        return '%s: the emulator as GINXFER leaves it but for 7 words; %d blocks by the menu\'s reader, ' \
            '%d of the save card read and %d written' % (what, capsule, card.reads - before, card.writes)
    if what.startswith('cut'):
        return cuts(m, build, files, int(what[4:]))
    play = Game(finish(m), build)
    return {'saves': saves, 'file': file_read, 'back': back}[what](play, card, files, rom, outer, seed_at)


def pattern(block, turn):
    return bytes((block * 37 + i * 19 + turn * 71 + (i >> 7)) & 255 for i in range(512))


def saves(play, card, files, *_):
    """The card says who it is, every block reads, and blocks are written."""
    base = (files / 'base.bin').read_bytes()
    info = play.exchange(1)
    assert info[0] == 5 and info[2] == 2 and info[4:8] == b'\0\0\0\2', info[:16]
    for block in range(256):
        assert play.load(block) == base[512 * block:512 * block + 512], block
    for block in (0, 7, 200, 255):
        assert play.save(block, pattern(block, 1)) == 7
        assert card.blocks[BASE + block] == pattern(block, 1) == play.load(block)
    fresh = {BASE + b for b in (0, 7, 200, 255)}
    assert all(card.blocks[BASE + b] == base[512 * b:512 * b + 512] for b in range(256) if BASE + b not in fresh)
    return 'the card: 256 blocks read, 4 written'


def cuts(m, build, files, write):
    """The power goes at one of a save's four writes; then the next start."""
    base, done = (files / 'base.bin').read_bytes(), []
    first = Card(files, m.card.disc)
    saved = Game(finish(again(m, first)), build)
    assert saved.save(37, pattern(37, 1)) == 7
    for kept in (0, 47, 64, 509, 512):
        card = Card(files, m.card.disc)
        card.blocks, card.cut = dict(first.blocks), (write, kept)
        try:
            Game(again(saved.m, card), build).save(200, pattern(200, 1))
            sys.exit('FAIL: a save has no write %d' % write)
        except PowerCut:
            card.cut = None
        play = Game(finish(again(m, card)), build)
        after = [play.load(b) for b in (37, 200, 0, 199, 201, 255)]
        assert after[0] == pattern(37, 1), 'an earlier save is lost'
        assert after[1] in (pattern(200, 1), base[512 * 200:512 * 201]), 'a block is neither old nor new'
        assert after[2:] == [base[512 * b:512 * b + 512] for b in (0, 199, 201, 255)]
        done.append('new' if after[1] == pattern(200, 1) else 'old')
    return 'power cut at write %d of a save, 5 ways: the block is %s' % (write, ', '.join(done))


def file_read(play, card, files, rom, *_):
    """The emulator's read of a game's file, and its own read when that fails."""
    m, file = play.m, 0x8C0F8000
    low = m.bytes(LOAD, COMPANION - LOAD)
    def ask():
        place(m, FILE, b'\xA7' * 0x400000)
        place(m, file, struct.pack('<8I', 1, 2, ROM_LBA + 150, 4, ROM_SECTORS, 0, 7, 8))
        return m.bytes(file, 32)
    before = ask()
    m.sr = 0x40000000
    for sectors in (ROM_SECTORS, 1, 17):
        before = ask()
        assert m.call(play.companion[3], file, sectors, FILE) == 0 and m.sr == 0x40000000
        want = rom.ljust(ROM_SECTORS * 2048, b'\xE5')[:sectors * 2048]
        assert m.bytes(FILE, len(want)) == want and m.bytes(FILE + len(want), 4096) == b'\xA7' * 4096
        assert m.bytes(file, 32) == before[:20] + struct.pack('<I', sectors) + before[24:]
    for fail, sectors, to in ((ROM_LBA + 32, ROM_SECTORS, FILE), (None, ROM_SECTORS + 1, FILE), (None, 4, FILE + 2048),
                              (None, 0, FILE)):
        before, card.fail = ask(), fail
        m.call_through(play.companion[3], (file, sectors, to), 0x8C1A87F6)
        assert m.bytes(file, 32) == before and m.sr == 0x40000000 and not m.lent
    changed = [a for a in range(0, len(low), 4096) if m.bytes(LOAD + a, 4096) != low[a:a + 4096] and a != file - LOAD]
    assert all(0x8C00E000 <= LOAD + a for a in changed) and len(changed) <= 1, [hex(LOAD + a) for a in changed]
    return 'the game\'s file: 3 reads whole, 4 left to the emulator\'s own read'


def back(play, card, files, rom, outer, seed_at):
    """The emulator's reset, to the menu's module as the card holds it."""
    m = play.m
    assert play.save(9, pattern(9, 1)) == 7
    record = (files / 'runtime.bin').read_bytes()
    receipt = m.bytes(0x8CC002A0, 96)
    ret = names(play.build / 'return-loader.elf')
    m.calls.update({a: c for a, c in calls_of(m, ret).items()})
    m.sr, m.pr, m.pc, m.r[15] = 0x40000000, BACK, 0x8C0117F0, 0x8CBF7000
    m.run(ret['kui_native_return_enter'])
    want, got = (files / 'menu.cap').read_bytes(), m.bytes(LOAD, (files / 'menu.cap').stat().st_size)
    spans = [(0x2A0, 96), (seed_at, 368 + 80)]
    for at, size in spans:
        want = want[:at] + got[at:at + size] + want[at + size:]
    assert got == want, 'the menu is not as the card holds it'
    assert got[seed_at + 368:seed_at + 448] == (files / 'video.bin').read_bytes()
    seed = got[seed_at:seed_at + 368]
    assert seed[96:160] == b'\\manifest.bin'.ljust(64, b'\0') and seed[32:96] == record[264 + 32:264 + 96]
    after = got[0x2A0:0x300]
    assert after[:16] == receipt[:16] and after != record[-96:] and after[20:88] == record[-96:][20:88]
    for i, at in enumerate((0xBC, 0xC0, 0xE0, 0x1000, 0x1004, 0x1008, 0x10F0, 0x10F4, 0x10F8)):
        assert word(m, 0x8C000000 + at) == struct.unpack_from('<I', record, 224 + 4 * i)[0]
    takes_config(got, outer / 'stage.elf', True)
    return 'the way back: the menu\'s module as on the card, with its receipt, and it takes that up'


def calls_of(m, symbols):
    kept = m.calls
    m.use(symbols)
    new, m.calls = m.calls, kept
    return new


def main():
    build, outer, folder = (Path(a) for a in sys.argv[1:4])
    wanted = sys.argv[4:] or PARTS
    with tempfile.TemporaryDirectory(prefix='smash-genesis-') as name:
        files = Path(name)
        sizes = prepare(files, build, outer, folder / 'MDE_US.BIN').split()
        jobs = [(w, files, build, outer, folder, int(sizes[3])) for w in wanted]
        with multiprocessing.Pool(min(len(jobs), os.cpu_count() or 1)) as pool:
            for line in pool.imap(part, jobs):
                print('PASS', line, flush=True)


if __name__ == '__main__':
    main()
