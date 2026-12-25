#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the linked GD STOP page of a diag A standalone resident on the SH model.

docs/cdda-deep-fighter-diag-a-spec.md 7 (the linked page; check H5). The
resident must be built from Makefile.native-standalone-general with
STANDALONE_STOP_STEP=1. The real native_reader_report runs with the
"GD STOP" label and set region values, through the real
retail_display_restore, retail_display_values and retail_display_line,
which draw into a modelled 640x480 RGB565 frame at A5000000. It checks:

- the lines drawn, as (row, text) at each retail_display_line entry,
  equal the rows of spec 2.1 for the set values;
- the frame equals a reference drawing of those lines with the resident's
  own glyph table (every other pixel the restore colour 0864);
- the page writes only its stack and the renderer's row, reads only RAM,
  video RAM and the display registers, and returns.

With --control FIX_A_ELF, fix A's resident runs with the same values. The
diag resident runs again with fix A's build label in its BUILD string, and
both frames must be equal in the shared rows (BUILD, label, FN CMD and
LBA COUNT DEST: rows 0 to 217); fix A's frame below them is background.

The layout (region offsets) is compiled with sh-elf-gcc from the recipe's
own flags in --tree (default: this checkout): the general recipe with
STANDALONE_STOP_STEP=1 (or 0 for the control), KUI_NATIVE_STANDALONE_MAP128=1
and STANDALONE_DISC_HEADER=1.

With --runs the resident is Makefile.native-standalone-deep-fighter-test's
(docs/cdda-deep-fighter-run-reader.md): the reader with runs shows its own two
rows in place of the third SD row, the runs' four counts and the reader's
three block counts, and the page ends at y 430. --control is then the same
recipe built with STANDALONE_STOP_STEP=0.

It runs the code as linked. It does not run the Dreamcast.
usage: check_native_stop_step_page.py RESIDENT_ELF [--runs] [--tree TREE] [--control FIX_A_ELF]
"""
import argparse
import hashlib
import json
from pathlib import Path
import random
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from check_native_dual_readers import ScalarOps  # noqa: E402
from check_native_stream_report import FIELDS, ROWS  # noqa: E402
from check_vmu_native_sdk_sci_route import SDKCPU, RETURN  # noqa: E402
from check_vmu_native_worker_gateway import read_elf  # noqa: E402
from sh4_delay_slots import validate_delay_slot  # noqa: E402
from test_native_dual_readers import object_section  # noqa: E402
from test_vmu_native_heap_execution import SH, MASK, signed  # noqa: E402

REGION = 0x8c420400
VRAM, FRAME = 0x05000000, 640 * 480 * 2
PVR = 0x005f8000
BACKGROUND, INK, UNWRITTEN = 0x0864, 0xffff, 0xeeee
PITCH, SHARED_END = 22, 218
DIAG = ('last_function', 'last_command', 'last_lba', 'last_count', 'last_destination', 'rejected')
LIMIT = 8_000_000
# The reader with runs: the counts of retail_async.c's run state (BSS, first
# four words) and the reader's three block counts (the region).
RUN_RECIPE = 'Makefile.native-standalone-deep-fighter-test'
RUN_SYMBOL, RUN_FIELDS = '_run', ('arms', 'shorts', 'run_blocks', 'skipped')
RDR_FIELDS = ('irq_blocks', 'call_blocks', 'waits')
RUN_ROWS = (('RUN ARM SHORT BLK SKIP', RUN_FIELDS), ('RDR IRQ CALL WAIT', RDR_FIELDS))


def require(ok, message):
    if not ok:
        raise ValueError(message)


def layout(tree, switch, runs=False):
    """Region offsets from the recipe's own resident flags."""
    compiler = shutil.which('sh-elf-gcc')
    require(compiler is not None, 'sh-elf-gcc must be on PATH for the layout')
    fields = {'region_bytes': 'sizeof(kui_retail_async_region_type)',
              **{n: 'offsetof(kui_retail_async_region_type,shared.stream.stats.' + n + ')' for n in FIELDS},
              **{n: 'offsetof(kui_retail_async_region_type,shared.service.diag.' + n + ')' for n in DIAG}}
    if runs:
        fields.update({n: 'offsetof(kui_retail_async_region_type,engine.stats.' + n + ')' for n in RDR_FIELDS})
    with tempfile.TemporaryDirectory(prefix='kui-stop-step-layout-') as temporary:
        directory = Path(temporary)
        flags_file = directory / 'flags'
        (directory / 'flags.mk').write_text(
            'include ' + str(Path(tree) / (RUN_RECIPE if runs else 'Makefile.native-standalone-general')) + '\n'
            'dump-flags:\n\t$(file >' + str(flags_file) + ', $(RESIDENT_FLAGS))\n\t@true\n')
        subprocess.run(['make', '--no-print-directory', '-s', '-f', str(directory / 'flags.mk'),
                        'STANDALONE_STOP_STEP=' + str(int(switch)), 'KUI_NATIVE_STANDALONE_MAP128=1',
                        'STANDALONE_DISC_HEADER=1', 'dump-flags'], cwd=tree, check=True)
        flags = [x for x in shlex.split(flags_file.read_text()) if x.startswith(('-D', '-I'))]
        require(('-DKUI_NATIVE_STOP_STEP=1' in flags) == switch, 'The recipe did not set the switch as asked')
        require(('-DKUI_BG_RUN=1' in flags) == runs and '-DKUI_BG_TIME=1' not in flags,
                'The recipe does not build the reader asked for')
        source = directory / 'layout.c'
        binary = directory / 'layout.o'
        source.write_text('#include <stddef.h>\n#include "retail_async.h"\n'
                          'const uint32_t page_layout[] __attribute__((section(".rodata.page_layout"),used))={' +
                          ','.join(fields.values()) + '};\n')
        subprocess.run([compiler, '-std=c11', '-Os', '-m4-single', '-ml', '-ffreestanding', *flags,
                        '-c', str(source), '-o', str(binary)], cwd=tree, check=True)
        data = object_section(binary, '.rodata.page_layout')
    require(len(data) == 4 * len(fields), 'Layout scalar count differs')
    result = dict(zip(fields, struct.unpack('<' + str(len(fields)) + 'I', data)))
    require([result[n] - result['blocks'] for n in FIELDS] == list(range(0, 44, 4)),
            'The eleven stream totals are not contiguous words')
    require([result[n] - result['last_function'] for n in DIAG[:5]] == list(range(0, 20, 4)),
            'FN CMD and LBA COUNT DEST are not five adjacent words')
    if runs:
        require([result[n] - result[RDR_FIELDS[0]] for n in RDR_FIELDS] == [0, 4, 8],
                'The reader row is not three adjacent words')
    return result


def hexwords(words):
    return ''.join('%08X ' % w for w in words)


class PageCPU(ScalarOps, SDKCPU):
    def __init__(self, resident, layout, values, patch=None, seed=0):
        backing = SH(b'')
        for kind, offset, address, _, count, _, _, _ in resident[2]:
            if kind == 1 and count:
                backing.store_block(address, resident[0][offset:offset + count])
        memory = bytearray(backing.memory)
        if patch:
            old, new = patch
            require(len(old) == len(new) and memory.count(old) == 1, 'BUILD string not found once')
            at = memory.find(old)
            memory[at:at + len(new)] = new
        self.memory = bytes(memory)
        self.overlay = {}
        self.writes = []
        rng = random.Random(seed)
        self.symbols = resident[4]
        self.stack_top = self.symbols['__retail_hook_stack'][0]
        self.stack_bottom = self.symbols['__retail_hook_stack_bottom'][0]
        self.r = [rng.getrandbits(32) for _ in range(16)]
        self.r[15] = self.stack_top
        self.other = [rng.getrandbits(32) for _ in range(8)]
        self.sr = 0x400000f0
        self.pr = RETURN
        self.mach = self.macl = self.gbr = self.fpscr = self.fpul = seed
        self.fr = [rng.getrandbits(32) for _ in range(32)]
        self.control = dict(vbr=0x8c00f400, ssr=seed, spc=seed, sgr=seed, dbr=seed)
        self.pc = self.executing = self.instructions = 0
        self.watched_slots = set()
        self.table_reads = []
        self.targets = set()
        self.iprb = 0
        self.iprb_writes = []
        self.vbr_writes = []
        self.vram = bytearray(UNWRITTEN.to_bytes(2, 'little') * (FRAME // 2))
        self.pvr_writes = []
        self.lines = []
        self.line_entry = self.symbols['_retail_display_line'][0]
        self.row_at = self.symbols['_row'][0]
        self.write(self.symbols['_kui_retail_async_region_storage'][0], REGION)
        for at in range(0, layout['region_bytes'], 4):
            self.write(REGION + at, (at * 391 + seed) & MASK)
        for name, value in values.items():
            if name in RUN_FIELDS:
                self.write(self.symbols[RUN_SYMBOL][0] + 4 * RUN_FIELDS.index(name), value)
            else:
                self.write(REGION + layout[name], value)
        self.region_before = self.bytes_at(REGION, layout['region_bytes'])
        self.layout = layout
        self.writes = []
        self.code = {}

    def bytes_at(self, address, count):
        return bytes(self.read(address + i, 1) for i in range(count))

    def cstring(self, address):
        out = bytearray()
        for at in range(80):
            byte = self.read(address + at, 1)
            if not byte:
                return out.decode('ascii')
            out.append(byte)
        raise ValueError('Unbounded line text')

    def read(self, address, count=4):
        physical = address & 0x1fffffff
        if VRAM <= physical < VRAM + FRAME:
            require(physical + count <= VRAM + FRAME, 'Frame read past its end')
            return int.from_bytes(self.vram[physical - VRAM:physical - VRAM + count], 'little')
        require(not PVR <= physical < PVR + 0x100, 'The page read a display register')
        require(0x0c000000 <= physical <= 0x0d000000 - count, 'The page read MMIO or non-RAM: ' + hex(address))
        return super().read(address, count)

    def write(self, address, value, count=4):
        physical = address & 0x1fffffff
        value &= (1 << (8 * count)) - 1
        if VRAM <= physical < VRAM + FRAME:
            require(address & 0xe0000000 == 0xa0000000 and physical + count <= VRAM + FRAME,
                    'Frame write outside P2 video RAM')
            self.vram[physical - VRAM:physical - VRAM + count] = value.to_bytes(count, 'little')
            return
        if PVR <= physical < PVR + 0x100:
            require(count == 4, 'Display register write is not a word')
            self.pvr_writes.append((physical - PVR, value))
            return
        require(0x0c000000 <= physical <= 0x0d000000 - count, 'The page wrote MMIO or non-RAM: ' + hex(address))
        return super().write(address, value, count)

    def plain(self, op, pc):
        try:
            return super().plain(op, pc)
        except AssertionError as error:
            if 'Unsupported' not in str(error):
                raise
        self.extra(op, pc)

    def extra(self, op, pc):
        """Forms the shared SH models leave out, met in the renderer. Each is
        checked end to end by the reference frame comparison."""
        n, m = op >> 8 & 15, op >> 4 & 15
        r = self.r
        low = op & 0xf00f
        if low in (0x6004, 0x6005, 0x6006):  # MOV.B/W/L @Rm+,Rn
            size = 1 << (op & 3)
            value = self.read(r[m], size)
            if n != m:
                r[m] = (r[m] + size) & MASK
            r[n] = signed(value, 8 * size) & MASK
        elif low == 0x400d or low == 0x400c:  # SHLD / SHAD Rm,Rn
            shift = r[m]
            value = r[n] if low == 0x400d else signed(r[n], 32)
            if not shift & 0x80000000:
                r[n] = (r[n] << (shift & 31)) & MASK
            elif shift & 31:
                r[n] = (value >> (32 - (shift & 31))) & MASK
            else:
                r[n] = 0 if low == 0x400d or value >= 0 else MASK
        elif low == 0x0007:  # MUL.L
            self.macl = (r[n] * r[m]) & MASK
        elif low == 0x200e:  # MULU.W
            self.macl = (r[n] & 0xffff) * (r[m] & 0xffff)
        elif op & 0xf0ff == 0x001a:  # STS MACL,Rn
            r[n] = self.macl & MASK
        elif op & 0xf0ff == 0x4024:  # ROTCL
            t = r[n] >> 31
            r[n] = ((r[n] << 1) | (self.sr & 1)) & MASK
            self.sr = (self.sr & ~1) | t
        elif low == 0x600a:  # NEGC
            temp = (-r[m]) & MASK
            out = (temp - (self.sr & 1)) & MASK
            borrow = int(r[m] != 0 or (temp == 0 and self.sr & 1))
            r[n] = out
            self.sr = (self.sr & ~1) | borrow
        elif op & 0xf0ff == 0x4010:  # DT
            r[n] = (r[n] - 1) & MASK
            self.sr = (self.sr & ~1) | int(r[n] == 0)
        elif op & 0xf0ff in (0x4000, 0x4001, 0x4008, 0x4009, 0x4018, 0x4019, 0x4028, 0x4029):
            kind = op & 0xff  # SHLL, SHLR (T), SHLL2/8/16, SHLR2/8/16
            if kind == 0x00:
                self.sr = (self.sr & ~1) | r[n] >> 31
                r[n] = (r[n] << 1) & MASK
            elif kind == 0x01:
                self.sr = (self.sr & ~1) | (r[n] & 1)
                r[n] >>= 1
            else:
                bits = {0x08: 2, 0x09: 2, 0x18: 8, 0x19: 8, 0x28: 16, 0x29: 16}[kind]
                r[n] = (r[n] << bits) & MASK if kind & 0xf == 8 else r[n] >> bits
        elif low in (0x3000, 0x3002, 0x3003, 0x3006, 0x3007):  # CMP/EQ, HS, GE, HI, GT
            a, b = r[n], r[m]
            sa, sb = signed(a, 32), signed(b, 32)
            t = {0: a == b, 2: a >= b, 3: sa >= sb, 6: a > b, 7: sa > sb}[op & 15]
            self.sr = (self.sr & ~1) | int(t)
        elif op & 0xf0ff in (0x4011, 0x4015):  # CMP/PZ, CMP/PL
            v = signed(r[n], 32)
            self.sr = (self.sr & ~1) | int(v >= 0 if op & 0xff == 0x11 else v > 0)
        elif low == 0x2008:  # TST
            self.sr = (self.sr & ~1) | int(r[n] & r[m] == 0)
        elif op >> 8 == 0xc8:  # TST #imm,R0
            self.sr = (self.sr & ~1) | int(r[0] & op & 255 == 0)
        elif op >> 8 == 0x88:  # CMP/EQ #imm,R0
            self.sr = (self.sr & ~1) | int(r[0] == signed(op & 255, 8) & MASK)
        elif low in (0x2009, 0x200a, 0x200b):  # AND, XOR, OR
            r[n] = {9: r[n] & r[m], 10: r[n] ^ r[m], 11: r[n] | r[m]}[op & 15]
        elif op >> 8 in (0xc9, 0xca, 0xcb):  # AND/XOR/OR #imm,R0
            r[0] = {0xc9: r[0] & op & 255, 0xca: r[0] ^ op & 255, 0xcb: r[0] | op & 255}[op >> 8]
        elif low in (0x300c, 0x3008):  # ADD, SUB
            r[n] = (r[n] + r[m] if low == 0x300c else r[n] - r[m]) & MASK
        elif low in (0x600b, 0x600c, 0x600d, 0x600e, 0x600f, 0x6007, 0x6003):
            # NEG, EXTU.B, EXTU.W, EXTS.B, EXTS.W, NOT, MOV
            v = r[m]
            r[n] = {0xb: -v, 0xc: v & 255, 0xd: v & 0xffff, 0xe: signed(v & 255, 8),
                    0xf: signed(v & 0xffff, 16), 0x7: ~v, 0x3: v}[op & 15] & MASK
        elif low == 0x6008:  # SWAP.B
            r[n] = (r[m] & 0xffff0000) | (r[m] & 255) << 8 | (r[m] >> 8 & 255)
        elif low in (0x000c, 0x000d, 0x000e):  # MOV.B/W/L @(R0,Rm),Rn
            size = 1 << ((op & 15) - 12)
            r[n] = signed(self.read((r[0] + r[m]) & MASK, size), 8 * size) & MASK
        elif low in (0x0004, 0x0005, 0x0006):  # MOV.B/W/L Rm,@(R0,Rn)
            size = 1 << ((op & 15) - 4)
            self.write((r[0] + r[n]) & MASK, r[m], size)
        elif op >> 8 == 0x81:  # MOV.W R0,@(disp,Rn)
            self.write((r[m] + 2 * (op & 15)) & MASK, r[0], 2)
        elif op >> 8 == 0x85:  # MOV.W @(disp,Rm),R0
            r[0] = signed(self.read((r[m] + 2 * (op & 15)) & MASK, 2), 16) & MASK
        elif low in (0x2000, 0x2001, 0x2002):  # MOV.B/W/L Rm,@Rn
            self.write(r[n], r[m], 1 << (op & 3))
        elif low in (0x2004, 0x2005, 0x2006):  # MOV.B/W/L Rm,@-Rn
            size = 1 << ((op & 15) - 4)
            value = r[m]
            r[n] = (r[n] - size) & MASK
            self.write(r[n], value, size)
        elif low in (0x6000, 0x6001, 0x6002):  # MOV.B/W/L @Rm,Rn
            size = 1 << (op & 3)
            r[n] = signed(self.read(r[m], size), 8 * size) & MASK
        elif low == 0x6009:  # SWAP.W
            r[n] = (r[m] << 16 | r[m] >> 16) & MASK
        else:
            raise AssertionError(f'Unsupported page-model instruction {op:04x} at {pc:08x}')

    def fetch(self, pc):
        op = self.code.get(pc)
        if op is None:
            op = self.code[pc] = super().read(pc, 2)
        return op

    def run(self, entry, label):
        self.r[4] = label
        self.pc = entry
        for _ in range(LIMIT):
            if self.pc == RETURN:
                return self
            if self.pc == self.line_entry:
                self.lines.append((self.read(self.row_at), self.cstring(self.r[4])))
            pc = self.pc
            op = self.fetch(pc)
            n = op >> 8 & 15
            target = None
            delay = False
            if op >> 12 in (0xa, 0xb):
                target = pc + 4 + 2 * signed(op & 4095, 12)
                delay = True
                if op >> 12 == 0xb:
                    self.pr = pc + 4
            elif op & 0xf0ff in (0x400b, 0x402b):
                target = self.r[n]
                delay = True
                if op & 0xf0ff == 0x400b:
                    self.pr = pc + 4
            elif op == 0xb:
                target = self.pr
                delay = True
            elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                taken = bool(self.sr & 1) == (op >> 8 in (0x89, 0x8d))
                delay = op >> 8 in (0x8d, 0x8f)
                target = pc + 4 + 2 * signed(op & 255, 8) if taken else pc + (4 if delay else 2)
            if target is None:
                self.plain(op, pc)
                self.pc = pc + 2
                continue
            if delay:
                slot = self.fetch(pc + 2)
                validate_delay_slot(slot, pc + 2)
                self.plain(slot, pc + 2)
            self.pc = target & MASK
        raise ValueError('The page did not return within its instruction bound')

    def pixel(self, x, y):
        return int.from_bytes(self.vram[(y * 640 + x) * 2:(y * 640 + x) * 2 + 2], 'little')


def glyph_table(resident):
    """The resident's own packed 5x7 glyph rows (retail_display.c timeline_glyphs)."""
    value, size, _, owner = resident[4]['_timeline_glyphs']
    section = resident[3][owner]
    data = resident[0][section[4] + value - section[3]:section[4] + value - section[3] + size]
    require(size == 158, 'Unexpected glyph table size')

    def row(glyph, y):
        bit = (glyph * 7 + y) * 5
        at = bit >> 3
        return ((data[at] | data[at + 1] << 8) >> (bit & 7)) & 31
    return row


def reference(lines, row):
    """The frame the page should leave: letters, digits and spaces at 12-pixel steps."""
    frame = [[BACKGROUND] * 640 for _ in range(480)]
    for top, text in lines:
        x = 20
        for c in text:
            require(c == ' ' or c.isdigit() or 'A' <= c.upper() <= 'Z', 'Line has a character beyond letters, '
                    'digits and spaces: ' + repr(text))
            if x >= 612:
                break
            c = c.upper()
            glyph = ord(c) - 65 if c.isalpha() else ord(c) - 48 + 26 if c.isdigit() else -1
            for y in range(7):
                bits = row(glyph, y) if glyph >= 0 else 0
                for a in range(5):
                    if bits & (16 >> a):
                        for dy in range(2):
                            for dx in range(2):
                                frame[top + y * 2 + dy][x + a * 2 + dx] = INK
            x += 12
    return frame


def frame_rows(cpu, first, last):
    return [[cpu.pixel(x, y) for x in range(640)] for y in range(first, last)]


def build_label(resident):
    image = bytearray()
    for kind, offset, address, _, count, _, _, _ in resident[2]:
        if kind == 1 and count:
            image += resident[0][offset:offset + count]
    at = image.find(b'BUILD ')
    require(at >= 0 and image.count(b'BUILD ') == 1, 'BUILD string not found once')
    label = image[at + 6:at + 18].decode('ascii')
    require(len(label) == 12 and all(c in '0123456789abcdef' for c in label) and image[at + 18] == 0,
            'BUILD label is not 12 lower-case hex digits')
    return label


def page(path, tree, switch, values, patch=None, seed=0, runs=False):
    resident = read_elf(path)
    lay = layout(tree, switch, runs)
    shown = dict(values)
    cpu = PageCPU(resident, lay, shown, patch, seed)
    image = cpu.memory
    gd_stop = image.find(b'GD STOP\0')
    require(gd_stop >= 0, 'No GD STOP label')
    # SH(b'') maps RAM from RAM_BEGIN; translate the image offset back to an address.
    from test_vmu_native_heap_execution import RAM_BEGIN
    cpu.run(resident[4]['_native_reader_report'][0], 0x80000000 | (RAM_BEGIN + gd_stop))
    require(cpu.bytes_at(REGION, lay['region_bytes']) == cpu.region_before, 'The page changed the region')
    row = cpu.row_at
    for _, address, _, count in cpu.writes:
        require(cpu.stack_bottom <= address and address + count <= cpu.stack_top or
                (address & 0x1fffffff) == (row & 0x1fffffff),
                'The page wrote outside its stack and the renderer row: ' + hex(address))
    depth = cpu.stack_top - min([a for _, a, _, _ in cpu.writes if a != row] or [cpu.stack_top])
    return cpu, lay, depth


def expected(label, values, switch, runs=False):
    w = values
    lines = [(20, 'BUILD ' + label), (108, 'GD STOP'),
             (130, 'FN CMD'), (152, hexwords([w['last_function'], w['last_command']])),
             (174, 'LBA COUNT DEST'),
             (196, hexwords([w['last_lba'], w['last_count'], w['last_destination']]))]
    rows = [('STEP', ('rejected',))] if switch else []
    if switch or runs:
        rows += [(legend, FIELDS[start:start + count]) for legend, start, count in ROWS[:2 if runs else 3]]
    if runs:
        rows += RUN_ROWS
    y = SHARED_END
    for legend, names in rows:
        lines += [(y, legend), (y + PITCH, hexwords([w[n] for n in names]))]
        y += 2 * PITCH
    return lines


def value_sets(runs=False):
    sets = []
    for seed in (0, 1):
        rng = random.Random(0x5a17 + seed)
        values = {n: rng.getrandbits(32) for n in (*DIAG, *FIELDS, *((RUN_FIELDS + RDR_FIELDS) if runs else ()))}
        sets.append(values)
    # The decode table's shapes: a RESET with the fault latched, in the interrupt.
    sets[1]['rejected'] = 0x00841137
    return sets


def check(path, tree, control=None, runs=False):
    resident = read_elf(path)
    label = build_label(resident)
    row = glyph_table(resident)
    result = dict(schema='kui.native.stop-step-page.audit.v1', elf_sha256=hashlib.sha256(resident[0]).hexdigest(),
                  label=label, runs=runs, cases=[], dreamcast_executed=False)
    for index, values in enumerate(value_sets(runs)):
        cpu, lay, depth = page(path, tree, True, values, seed=index, runs=runs)
        want = expected(label, values, True, runs)
        require(cpu.lines == want, 'Linked page lines differ:\n%r\n%r' % (cpu.lines, want))
        end = 430 if runs else 386
        require(max(y for y, _ in want) + 14 == end, 'The page does not end at y %d' % end)
        frame = reference(want, row)
        require(frame_rows(cpu, 0, 480) == frame, 'Linked page frame differs from the reference drawing')
        case = dict(values={k: '%08X' % v for k, v in values.items()}, lines=len(cpu.lines),
                    frame_sha256=hashlib.sha256(bytes(cpu.vram)).hexdigest(), stack_bytes_written=depth,
                    instructions=cpu.instructions, display_register_writes=len(cpu.pvr_writes))
        if control:
            fix = read_elf(control)
            fix_label = build_label(fix)
            base, _, _ = page(control, tree, False, values, seed=index, runs=runs)
            require(base.lines == expected(fix_label, values, False, runs), 'Control page lines differ')
            same, _, _ = page(path, tree, True, values,
                              patch=(('BUILD ' + label).encode(), ('BUILD ' + fix_label).encode()), seed=index,
                              runs=runs)
            require(frame_rows(same, 0, SHARED_END) == frame_rows(base, 0, SHARED_END),
                    'Shared rows (0-217) differ from fix A for the same values and label')
            require(frame_rows(base, 0, 480) == reference(base.lines, glyph_table(fix)),
                    'The control frame differs from the reference drawing')
            require(base.pvr_writes == same.pvr_writes, 'Display register writes differ from fix A')
            case['control'] = dict(label=fix_label, elf_sha256=hashlib.sha256(fix[0]).hexdigest(),
                                   shared_rows_equal=True, rows_compared='0-217',
                                   control_frame_sha256=hashlib.sha256(bytes(base.vram)).hexdigest())
        result['cases'].append(case)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('elf', type=Path)
    parser.add_argument('--tree', type=Path, default=ROOT)
    parser.add_argument('--control', type=Path)
    parser.add_argument('--runs', action='store_true')
    args = parser.parse_args()
    try:
        print(json.dumps(check(args.elf, args.tree.resolve(), args.control, args.runs), indent=2))
    except (OSError, KeyError, ValueError, AssertionError, struct.error) as error:
        parser.exit(2, 'Stop step page check refused: ' + str(error) + '\n')


if __name__ == '__main__':
    main()
