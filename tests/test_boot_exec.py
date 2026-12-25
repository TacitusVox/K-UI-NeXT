#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the new hand-over of boot disc version 5 as linked (kui_boot_exec in
src/bootdisc/exec.c with the trampoline of exec_asm.S) on a model of the
SH-4's caches. docs/boot-disc-plan.md 2.6 and 2.12.

The model: 16 MiB of memory, an operand cache of 512 lines of 32 bytes, direct
mapped, with copy-back and write-through as the cache control register says,
that register and the cache's address array (SH7750 manual 4.3 to 4.5). Beside
the memory it keeps the truth: what every store wrote, as a machine without
caches would hold it. A load or an instruction fetch that returns anything
else stops the run, and so does any instruction but NOP in the eight after a
write to the control register. Emptying the cache through that register
drops changed lines without writing them, as the processor does.

It checks the code as linked. It does not check the Dreamcast.
"""
import argparse
import random
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sh4_mini import Fault, M32, Machine

ROOT = Path(__file__).resolve().parents[1]
RAM, SIZE = 0x0C000000, 16 << 20
DESTINATION = 0xAC010000
CCR, ARRAY = 0xFF00001C, 0xF4000000
STACK = 0x8CFFE000
OLD_STACK, RETURN_TO = 0x8C00F3FC, 0x8C000A40
OLD = {"__arch_old_sr": 0x700000F0, "__arch_old_vbr": 0x8C00F400, "__arch_old_fpscr": 0x00040001}
KUI_BYTES = 4011260


class Console(Machine):
    def __init__(self):
        super().__init__()
        self.ram = bytearray(SIZE)
        self.truth = bytearray(SIZE)
        self.regions.append((RAM, self.ram))
        self.ccr = 0x0105  # as KallistiOS runs: both caches on, copy-back
        self.lines = [None] * 512  # [tag, changed, bytes]
        self.code_cache_old = True  # the instruction cache may hold the stack's old bytes
        self.quiet = 0
        self.control = {"sr": 0x500000F0, "vbr": 0, "fpscr": 0}
        self.dropped = 0

    def place(self, address, data):
        at = self.physical(address) - RAM
        self.ram[at:at + len(data)] = data
        self.truth[at:at + len(data)] = data

    # ---- the cache ----
    def _cached(self, address):
        return bool(self.ccr & 1) and address >> 29 != 5

    def _copy_back(self, address):
        return bool(self.ccr & 4) if address >> 29 == 4 else not self.ccr & 2

    def _write_back(self, index):
        tag, changed, data = self.lines[index]
        if changed:
            at = ((tag << 10) | (index << 5 & 0x3E0)) - RAM
            self.ram[at:at + 32] = data
            self.lines[index][1] = False

    def _line(self, address):
        p = self.physical(address)
        if not RAM <= p < RAM + SIZE:
            raise Fault(f"access to {address:#x}: not memory (pc {self.pc:#x})")
        index, tag = p >> 5 & 511, p >> 10
        line = self.lines[index]
        if line is None or line[0] != tag:
            if line is not None:
                self._write_back(index)
            at = (p & ~31) - RAM
            line = self.lines[index] = [tag, False, bytearray(self.ram[at:at + 32])]
        return line

    def changed_lines(self, start, count):
        """How many changed lines the cache holds of this range."""
        first, last = self.physical(start) & ~31, self.physical(start + count - 1) & ~31
        return sum(1 for i, line in enumerate(self.lines) if line and line[1]
                   and first <= ((line[0] << 10) | (i << 5 & 0x3E0)) <= last)

    def _special(self, address, value):
        if address == CCR:
            if value & 8:
                self.dropped += sum(1 for line in self.lines if line and line[1])
                self.lines = [None] * 512
            if value & 0x800:
                self.code_cache_old = False
            self.ccr = value & ~0x808
            self.quiet = 8
        elif ARRAY <= address < ARRAY + 0x01000000:
            index = address >> 5 & 511
            line = self.lines[index]
            if address & 8 and (line is None or line[0] != (value & 0x1FFFFC00) >> 10):
                return
            if value & 3:
                raise Fault("this model only takes 0 written to the address array")
            if line is not None:
                self._write_back(index)
            self.lines[index] = None
        else:
            raise Fault(f"store to {address:#x}: not modelled (pc {self.pc:#x})")

    # ---- memory as the program sees it ----
    def read(self, address, width):
        address &= M32
        if address & (width - 1):
            raise Fault(f"unaligned {width}-byte read at {address:#x} (pc {self.pc:#x})")
        if address >= 0xE0000000:
            raise Fault(f"load from {address:#x}: not modelled (pc {self.pc:#x})")
        at = self.physical(address) - RAM
        if self._cached(address):
            got = self._line(address)[2][at & 31:(at & 31) + width]
        else:
            if not 0 <= at <= SIZE - width:
                raise Fault(f"access to {address:#x}: not memory (pc {self.pc:#x})")
            got = self.ram[at:at + width]
        if got != self.truth[at:at + width]:
            raise Fault(f"stale load at {address:#x}: {bytes(got).hex()}, "
                        f"the last store was {bytes(self.truth[at:at + width]).hex()} (pc {self.pc:#x})")
        return int.from_bytes(got, "little")

    def write(self, address, value, width):
        address &= M32
        if address & (width - 1):
            raise Fault(f"unaligned {width}-byte write at {address:#x} (pc {self.pc:#x})")
        if address >= 0xE0000000:
            self._special(address, value)
            return
        data = (value & ((1 << 8 * width) - 1)).to_bytes(width, "little")
        at = self.physical(address) - RAM
        if not 0 <= at <= SIZE - width:
            raise Fault(f"access to {address:#x}: not memory (pc {self.pc:#x})")
        self.truth[at:at + width] = data
        if not self._cached(address):
            self.ram[at:at + width] = data
            return
        line = self._line(address)
        line[2][at & 31:(at & 31) + width] = data
        if self._copy_back(address):
            line[1] = True
        else:
            self.ram[at:at + width] = data

    def read_code(self, address):
        at = self.physical(address) - RAM
        if not 0 <= at <= SIZE - 2:
            raise Fault(f"fetch from {address:#x}: not memory")
        if address >> 29 != 5 and self.ccr & 0x100 and self.code_cache_old and at >= SIZE - (1 << 20):
            raise Fault(f"fetch from the stack at {address:#x} through an instruction cache not emptied since")
        if self.ram[at:at + 2] != self.truth[at:at + 2]:
            raise Fault(f"stale instruction at {address:#x}: memory does not hold what was stored")
        return int.from_bytes(self.ram[at:at + 2], "little")

    def _execute(self, op, in_slot):
        if self.quiet:
            if op != 0x0009:
                raise Fault(f"{op:04x} at {self.pc:#x}: not NOP within eight instructions of a control register write")
            self.quiet -= 1
        n, low = op >> 8 & 15, op & 0xF0FF
        if low == 0x0002:
            self._count("stc sr"); self.r[n] = self.control["sr"]
        elif low in (0x400E, 0x402E, 0x406A):
            name = {0x400E: "sr", 0x402E: "vbr", 0x406A: "fpscr"}[low]
            self._count("ldc/lds " + name); self.control[name] = self.r[n]
        elif low == 0x00B3:
            self._count("ocbwb")
            p = self.physical(self.r[n])
            line = self.lines[p >> 5 & 511]
            if self._cached(self.r[n]) and line is not None and line[0] == p >> 10:
                self._write_back(p >> 5 & 511)
        else:
            super()._execute(op, in_slot)


class NotThisPlace(Exception):
    pass


def hand_over(elf, count, source=None, *, without_purge=False, expect_changed=(), shift=0):
    """Run kui_boot_exec(source, count) and check what the next program finds."""
    names = Machine.symbols(elf)
    m = Console()
    image = elf.read_bytes()
    phoff, = struct.unpack_from("<I", image, 28)
    phentsize, phnum = struct.unpack_from("<HH", image, 42)
    end = 0
    for i in range(phnum):
        kind, offset, vaddr, _, filesz, memsz = struct.unpack_from("<IIIIII", image, phoff + i * phentsize)
        if kind == 1 and memsz:
            m.place(vaddr, image[offset:offset + filesz] + bytes(memsz - filesz))
            end = max(end, vaddr + memsz)
    if source is None:
        source = ((end + 0x8000) & ~31) + shift  # where the first large allocation would lie
    m.place(names["_arch_shutdown"], bytes.fromhex("0b000900"))  # rts; nop
    if without_purge:
        at = names["_kui_boot_exec_template"] + 6
        assert m.bytes_at(at, 2) == bytes.fromhex("2220"), "the purging store is not where this test expects it"
        m.place(at, bytes.fromhex("0900"))
    random.seed(count * 31 + (source & 0xFFFF))
    words = (count + 3) // 4
    data = random.randbytes(words * 4)
    # Memory holds the image except for what is still in the cache: its last
    # 16 KiB, the first line of the place the image goes to, and the line
    # with the return address this program was started with.
    stale = min(len(data), 16384)
    at = m.physical(source) - RAM
    m.ram[at:at + len(data)] = data[:len(data) - stale] + b"\xEE" * stale
    m.truth[at:at + len(data)] = data
    for i in range(len(data) - stale, len(data), 4):
        m.write(source + i, int.from_bytes(data[i:i + 4], "little"), 4)
    m.ram[0x10000:0x10020] = b"\xDD" * 32
    for i in range(0, 32, 4):
        m.write(0x8C010000 + i, int.from_bytes(m.truth[0x10000 + i:0x10004 + i], "little"), 4)
    m.ram[OLD_STACK - 0x8C000000:OLD_STACK - 0x8C000000 + 4] = b"\xCC" * 4
    m.write(OLD_STACK, RETURN_TO, 4)
    for name, value in OLD.items():
        m.write(names[name], value, 4)
    m.write(names["__arch_old_stack"], OLD_STACK, 4)

    m.r[4], m.r[5], m.r[15] = source, count, STACK
    m.pr = m.RETURN
    m.pc = names["_kui_boot_exec"]
    entered = None
    limit = 20 * words + 100000
    while m.pc != DESTINATION:
        if entered is None and m.pc >> 29 == 5:
            # The first uncached instruction: the copy on the stack begins.
            entered = {"source": m.changed_lines(source, len(data)),
                       "destination": m.changed_lines(0x8C010000, 32),
                       "return address": m.changed_lines(OLD_STACK, 4)}
            expected = bytes(m.truth[m.physical(source) - RAM:m.physical(source) - RAM + count])
        m.step()
        limit -= 1
        if not limit or m.pc == m.RETURN:
            raise Fault("the hand-over did not reach the new program")
    if any(not entered[name] for name in expect_changed):
        # The program's own stores before the copy took this image's cache
        # line: the case does not show what it is meant to show.
        raise NotThisPlace(f"this case meant to have changed lines over {expect_changed}: {entered}")
    assert m.ram[0x10000:0x10000 + count] == expected, "the program in place is not the image"
    assert m.ram == m.truth, "memory does not hold everything that was stored"
    assert m.ccr & 0x105 == 0 and not any(m.lines) and not m.dropped, (hex(m.ccr), m.dropped)
    assert m.pr == RETURN_TO and m.r[15] == OLD_STACK + 4, (hex(m.pr), hex(m.r[15]))
    assert m.control == {"sr": OLD["__arch_old_sr"], "vbr": OLD["__arch_old_vbr"],
                         "fpscr": OLD["__arch_old_fpscr"]}, m.control
    assert m.counts.get("mov.l@+,", 0) >= words
    return entered, m.executed


def check(variant, full):
    elf = ROOT / "build/boot5" / variant / "bootstrap.elf"
    everything = ("source", "destination", "return address")
    cases = [(4, None, everything), (36, None, everything), (65536, None, everything),
             # The image begins 36 bytes, then 4 KiB, above the place it goes to.
             (8192, 0x8C010024, ("source", "return address")),
             (8192, 0x8C011000, ("source", "return address"))]
    if full:
        cases.append((KUI_BYTES, None, everything))
    for count, source, changed in cases:
        # A small image has one cache line, which the program's own stack
        # may claim before the copy; the image is then put a little further on.
        for shift in range(0, 0x4000, 0x400):
            try:
                entered, steps = hand_over(elf, count, source, expect_changed=changed, shift=shift)
                break
            except NotThisPlace as reason:
                last = reason
                if source is not None:
                    raise
        else:
            raise AssertionError(str(last))
        print(f"  {count:8} bytes{'' if source is None else f' from {source:#x}'}: in place, memory whole, "
              f"caches off and empty, return address and registers as at the start; changed lines before: {entered}")
    # The same trampoline without its 512 stores must be caught.
    for count in (36, 65536):
        try:
            hand_over(elf, count, without_purge=True)
        except Fault as fault:
            print(f"  {count:8} bytes without the 512 stores: caught ({fault})")
        else:
            raise AssertionError("a trampoline that drops changed lines passed")
    print("PASS boot disc 5", variant, "hand-over on the cache model" + ("" if full else ", without the K-UI-sized case"))


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("These checks require Python assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("variant", choices=("disc5", "tools5"))
    parser.add_argument("--full", action="store_true", help="also hand over an image of K-UI's size")
    arguments = parser.parse_args()
    check(arguments.variant, arguments.full)
