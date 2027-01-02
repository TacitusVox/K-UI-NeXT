#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Virtua Cop 2's music, from K-UI's launch to the first notes, as linked.

The built child module goes through K-UI's own preparation
(tests/test_vc2_music_start.c). The save helper from that module then starts
on the game's own kernel image in tests/sh4_mini.py: it installs its hook,
binds the card's loan, reads the launch record, and loads the player. The game
then asks for a track through the words the player changed, and the controller
visits run through its wrapper. What the ring holds at the speaker must be
what the track's file holds at that time.

Modelled from outside: the card (its blocks, the loan and the receiver), the
sound chip's memory and registers, timer 2. The drive's entry and the save
helper's hook answer at once.

Usage: test_vc2_music_start.py MODULE.kui BUILD-FOLDER 0WINCEOS.BIN
"""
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
from test_smash_menu_start import Start  # noqa: E402

NM = ROOT / '.deps/sh-elf/bin/sh-elf-nm'
BACK, BODY = 0x8C0F0000, 0x8C010000
DRIVE, RAW = 0x8C0010F0, 0xAC008100
RAMEND, HEAP, CALLBACK = 0x8C1D0658, 0x8C0FFA58, 0x8C0B7C34 + 0x54
IMAGE, IMAGE_END = 0x8CFB8000, 0x8CFC0000
RING, FRAMES, VISIT = 0x1F0000, 16256, 207813        # 735 frames of timer 2
HEADER, CONFIG_LBA = 96, 600000


def names(elf):
    text = subprocess.run([str(NM), str(elf)], check=True, capture_output=True, text=True).stdout
    return {n.lstrip('_'): int(a, 16) for a, n in re.findall(r'^([0-9a-f]+) \w (\S+)$', text, re.M)}


def disc(lba):
    """A block of the disc on the card: no two alike."""
    return b''.join(struct.pack('<I', (lba * 2654435761 + i * 40503 ^ i << 20) & 0xFFFFFFFF) for i in range(128))


def crc16(data):
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = (crc << 1 ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xFFFF
    return crc


class Console(Start):
    """The machine with a sound chip and timer 2."""

    def __init__(self):
        super().__init__()
        self.timer, self.sound, self.chip = 0xF0000000, self.map(0xA0800000, bytes(1 << 21)), {}
        self.strange = []

    def read(self, a, w):
        a &= 0xFFFFFFFF
        if 0xFFD80000 <= a < 0xFFD90000:
            return {0xFFD80004: 4, 0xFFD80020: 0xFFFFFFFF, 0xFFD80024: self.timer, 0xFFD80028: 0}[a]
        if 0xA0700000 <= a < 0xA0703000:
            return self.chip.get(a, 0) & 0x7FFF
        if a == 0xA05F7814:  # the game's sound driver leaves its channel enabled
            return 1
        return super().read(a, w)

    def write(self, a, v, w):
        a &= 0xFFFFFFFF
        if 0xA0700000 <= a < 0xA0703000:
            self.chip[a] = v & 0xFFFF
            return
        p = a & 0x1FFFFFFF
        if self.guard and not any(lo <= p < hi for lo, hi in self.guard):
            self.strange.append((a, self.pc))
        super().write(a, v, w)
    guard = None


def launch(files, build, kernel, config):
    """The save helper's start on the kernel; the card holds the prepared files."""
    h = names(build / 'helper/helper.elf')
    view = __import__('json').loads((build / 'ce-return-view.json').read_text())['view']
    payload, music = (files / 'payload.bin').read_bytes(), (files / 'music.bin').read_bytes()
    record = (files / config).read_bytes()
    helper = (build / 'helper/helper.bin').read_bytes()
    assert payload.count(helper) == 1, 'the module does not carry this helper'
    seeds = [m.start() for m in re.finditer(re.escape(struct.pack('<III', 0x53565643, 32, len(music))), payload)]
    assert len(seeds) == 1
    code = payload[seeds[0] + 32:seeds[0] + 32 + len(music)]
    table = struct.unpack_from('<I', code, 8)[0]
    assert code[:table] == (build / 'vc2-music.bin').read_bytes()[:table] == music[:table]
    card = {CONFIG_LBA + i: record[512 * i:512 * i + 512] for i in range(3)}
    for i in range(len(music) // 512):
        card[700000 + i if i < 7 else 800000 + i - 7] = music[512 * i:512 * i + 512]

    m = Console()
    place(m, 0x8CED4000, kernel[:0x800])
    place(m, BODY, kernel[0x800:])
    place(m, 0x8CFC4000, helper)
    region, manifest = view['region'], view['manifest']
    for a, v in ((region + 1100, manifest & 0xDFFFFFFF), (region + 1212, (manifest & 0xDFFFFFFF) + 252),
                 (region + 1284, 1), (manifest + 64, HEADER), (manifest + 36, 0),
                 (manifest + 40, CONFIG_LBA), (manifest + 56, zlib.crc32(record))):
        poke(m, a, v)
    place(m, IMAGE, b'\xA5' * (IMAGE_END - IMAGE))
    m.sr, m.r[15], m.pr, m.pc = 0x400000F0, 0x8C00F400, BACK, h['kui_vc2_ce_vmu_prepare_run']
    m.r[4], m.r[5], m.r[6] = region & 0xDFFFFFFF, 1, (manifest & 0xDFFFFFFF) + 92
    reads = 0
    for _ in range(40_000_000):
        if m.pc == BACK:
            break
        if m.pc == h['kui_vc2_ce_vmu_service_validate']:
            poke(m, h['vc2_saved_region'], region)
            m.r[0], m.pc = 0, m.pr
        elif m.pc == h['kui_vc2_ce_maple_crc32']:
            at = m.r[4] & 0xFFFFFF
            m.r[0], m.pc = zlib.crc32(m.ram[at:at + m.r[5]]), m.pr
        elif m.pc == RAW:
            place(m, m.r[5], card[m.r[4]])
            m.r[0], m.pc, reads = 0, m.pr, reads + 1
        elif m.pc in (h['kui_vc2_ce_vmu_diagnostic_stop'], h['kui_vc2_ce_vmu_service_refuse']):
            sys.exit('FAIL: the helper refuses, %x' % m.r[6 if m.pc != h['kui_vc2_ce_vmu_diagnostic_stop'] else 4])
        else:
            m.step()
    else:
        sys.exit('FAIL: step limit in the start')
    assert m.r[0] == 0 and m.r[15] == 0x8C00F400
    return m, h, reads, code


class Game:
    """The started machine, with the game's two ways into the player."""

    def __init__(self, m, h, build):
        self.m, self.h, self.p = m, h, names(build / 'vc2-music.elf')
        self.tap, self.visitor = word(m, 0x8C0AC5A0), word(m, CALLBACK)
        self.lent = self.busy = self.runs = self.stored = self.hooks = 0
        ram = lambda lo, hi: (lo & 0x1FFFFFFF, hi & 0x1FFFFFFF)  # noqa: E731
        self.stack = 0x8C200000
        m.guard = [ram(IMAGE, IMAGE_END), (0x00800000 + RING, 0x00A00000), ram(self.stack - 256, self.stack),
                   ram(h['kui_vmu_worker_stack_bottom'], h['kui_vmu_worker_stack_bottom'] + 256)]
        self.area = self.worker()

    def worker(self):
        at = self.h['kui_vmu_worker_stack_bottom'] & 0xFFFFFF
        return bytes(self.m.ram[at:at + 256])

    def outside(self):
        """A function the model answers, or None."""
        m, h, p = self.m, self.h, self.p
        if m.pc == h['kui_vc2_ce_vmu_loan_begin']:
            assert not self.lent
            self.lent, result = 1, 0
            for i in range(0, 44, 4):                       # struct kui_loader_sd
                m.write(m.r[4] + i, 0x11111111, 4)
        elif m.pc == h['kui_vc2_ce_vmu_loan_end']:
            assert self.lent and not self.busy
            self.lent = result = 0
        elif m.pc == h['kui_armada_ce_maple_hook']:
            assert not self.lent
            self.hooks, result = self.hooks + 1, 0
        elif m.pc in (p['kui_sci_sd_acquire'], p['kui_sci_stream_open'], p['kui_sci_sd_release']):
            assert self.lent
            result = 0
        elif m.pc == p['kui_sci_stream_run']:
            lba, to, size = m.r[4:7]
            assert self.lent and not self.busy and p['bank'] == to and size <= 9280
            wire = b''.join(b'\xFF' * (3 + i % 5) + b'\xFE' + disc(lba + i) + struct.pack('>H', crc16(disc(lba + i)))
                            for i in range(size // 516))
            place(m, to, (wire + b'\xFF' * size)[:size])
            self.busy, self.stored, self.runs, result = 1, size, self.runs + 1, 0
        elif m.pc == p['kui_sci_stream_busy']:
            result = self.busy
        elif m.pc == p['kui_sci_stream_wait']:
            self.busy = result = 0
        elif m.pc == p['kui_sci_stream_stop']:
            self.busy = result = 0
        elif m.pc == p['kui_sci_stream_stored']:
            result = self.stored
        elif m.pc == p['kui_sci_sd_healthy']:
            result = 1
        else:
            return False
        m.r[0], m.pc = result, m.pr
        for i in range(1, 8):
            m.r[i] = 0xDEAD0000 + i
        return True

    def enter(self, at, arguments, until, kept):
        m = self.m
        m.sr, m.r[15], m.pr, m.pc = 0x40000000, self.stack, BACK, at
        m.r[:15] = [0x1000 + i for i in range(15)]
        m.r[4:4 + len(arguments)] = arguments
        before = list(m.r)
        for _ in range(3_000_000):
            if m.pc == until:
                break
            if not self.outside():
                m.step()
        else:
            sys.exit('FAIL: step limit at %08x' % m.pc)
        assert [m.r[i] for i in kept] == [before[i] for i in kept] and m.pr == BACK and m.sr == 0x40000000
        assert not m.strange, 'writes outside: %s' % [tuple(map(hex, s)) for s in m.strange[:4]]
        assert self.worker() == self.area, "the save worker's stack is changed"

    def request(self, command, *parameters):
        """A request of the game's: the drive must see it as it was made."""
        poke(self.m, self.stack + 64, parameters[0] if parameters else 0)
        poke(self.m, self.stack + 68, parameters[1] if parameters else 0)
        self.enter(self.tap, [command, self.stack + 64, 0, 0], DRIVE, [*range(4, 16)])
        assert not self.lent, 'the card is not back when the drive is called'

    def visit(self):
        self.m.timer -= VISIT
        for phase in (0, 1):
            self.enter(self.visitor, [self.stack + 128, phase, 0x40000000], BACK, [*range(8, 16)])

    def state(self, side=0):
        return self.m.chip.get(0xA0700000 + 0x80 * (46 + side), 0)


def main():
    module, build, kernel = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]).read_bytes()
    with tempfile.TemporaryDirectory(prefix='vc2-music-') as folder:
        files = Path(folder)
        subprocess.run(['python3', 'tools/vmu_persist_profile.py', '--template', str(files / 'template.bin')],
                       cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        core = ['src/core/%s.c' % n for n in ('runtime_image', 'retail_image', 'hash', 'data', 'vmu_persist_profile',
                                              'vmu_durable')]
        subprocess.run(['cc', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-Wno-unused-function',
                        '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-ffunction-sections', '-Iinclude',
                        '-I.deps/fatfs/source', 'tests/test_vc2_music_start.c', *core, '-Wl,--gc-sections', '-o',
                        str(files / 'prepare')], cwd=ROOT, check=True)
        subprocess.run([str(files / 'prepare'), str(module.resolve()), str(files / 'template.bin'), str(files)], check=True,
                       env={'ASAN_OPTIONS': 'detect_leaks=0'})
        silent, h, _, _ = launch(files, build, kernel, 'config-silent.bin')
        m, h, reads, code = launch(files, build, kernel, 'config.bin')
        music = (files / 'music.bin').read_bytes()
    p = names(build / 'vc2-music.elf')
    assert m.ram[IMAGE & 0xFFFFFF:(IMAGE & 0xFFFFFF) + 16] == music[:16], 'the player is not in memory'
    installed = word(m, IMAGE + 16)
    assert installed == h['kui_armada_ce_maple_hook'], 'the player did not install itself'
    changed = {BODY + i * 4: (a, b) for i, (a, b) in enumerate(zip(
        *(struct.unpack_from('<%dI' % (len(kernel) // 4 - 512), x.ram, BODY & 0xFFFFFF) for x in (silent, m)))) if a != b}
    assert changed.pop(RAMEND) == (IMAGE_END, IMAGE)
    assert changed.pop(HEAP) == (0x200000, RING)
    assert changed.pop(CALLBACK) == (installed, p['kui_vc2_music_wrapper'])
    assert len(changed) == 23 and set(changed.values()) == {(DRIVE, p['kui_vc2_music_tap'])}
    assert struct.unpack_from('<I', kernel, 0x800 + RAMEND - BODY)[0] != IMAGE
    print('PASS start: %d card reads, 26 words of the kernel changed, no more' % reads)

    game = Game(m, h, build)
    for _ in range(3):
        game.visit()
    assert not game.runs and not m.chip
    # Track 4 of the list, from its tenth sector to its end.
    lba = 325501 + 4 * 400
    runs = [1000000 + lba * 8 + (3 - i) * 4000 for i in range(4)]
    data = b''.join(disc(runs[min(b // 97, 3)] + b - 97 * min(b // 97, 3)) for b in range((80 * 2352 + 511) // 512))
    data = data[10 * 2352:80 * 2352]
    total = len(data) // 4

    def ring(side, at):
        return struct.unpack_from('<h', m.sound, RING + side * 0x8000 + 2 * (at % FRAMES))[0]

    def speaker(frame, base, lead):
        for at in range(frame, frame + lead):
            want = struct.unpack_from('<hh', data, 4 * at) if at < total else (0, 0)
            assert (ring(0, at - base), ring(1, at - base)) == want, 'frame %d' % at

    game.request(21, lba + 150 + 10, lba + 150 + 80)
    wait = 0
    while not game.state() & 0x4000:
        game.visit()
        wait += 1
        assert wait < 12, 'the channels are not keyed on'
    played = 0
    for n in range(20):
        speaker(played, 0, 2048)
        game.visit()
        played += 735
        if n == 9:
            game.enter(game.tap, [0, 0, 0, 1], DRIVE, [*range(4, 16)])   # a look at the last request
    game.request(22)
    game.visit()
    played += 735
    assert not game.state() & 0x4000 and not game.lent, 'the pause does not stop the sound'
    for _ in range(3):
        game.visit()
    game.request(23)
    for _ in range(12):
        game.visit()
        if game.state() & 0x4000:
            break
    base = played & ~3
    played = base
    while played < total:
        speaker(played, base, 1024)
        game.visit()
        played += 735
    for _ in range(3):
        game.visit()
    assert not game.state() & 0x4000 and not game.lent, 'the end of the request does not stop the sound'
    game.request(21, lba + 150, lba + 150 + 80)
    for _ in range(9):
        game.visit()
    assert game.state() & 0x4000 and game.state(1) & 0x4000
    for _ in range(64):                                     # the way back to the menu
        game.enter(word(m, IMAGE + 12), [], BACK, [*range(8, 16)])
        if m.r[0]:
            break
        game.visit()
    assert m.r[0] and not game.lent and not game.state() & 0x4000, 'the player does not end for the menu'
    low = p['vc2_music_bss_end'] & 0xFFFFFF
    top = p['vc2_music_stack_top'] & 0xFFFFFF
    used = top - next(a for a in range(low, top) if m.ram[a] != 0xA5)
    assert used < top - low - 256, 'the private stack is nearly full'
    print('PASS play, a look, pause, release, the end, and the menu: %d receptions, %d bytes of its stack' % (game.runs, used))


if __name__ == '__main__':
    main()
