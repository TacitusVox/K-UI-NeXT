#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Smash Pack's menu module starts on the payload K-UI prepares for it.

a70a9d79a899 (1 January 2027) stopped on the console with SMASH ALLOCATION
EPOCH CONFIG REFUSED: K-UI writes the set's id into the card config, and the
module compared it with its own build id. The modules' own checks on the PC
saw both halves, but never one with the other.

This runs the module's linked start-up (kui_retail_stage_main) in
tests/sh4_mini.py on the prepared payload, up to the first line it shows after
it took the config. Display, storage and the disc are not modelled.

Usage: test_smash_menu_start.py PREPARED-PAYLOAD STAGE.ELF
"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parents[1] / d) for d in ('tests', 'tools')]
from pack_hook_model import SH4  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
BASE, STAGE = 0x8C010000, 0x8CE00000
NM = ROOT / '.deps/sh-elf/bin/sh-elf-nm'


class Start(SH4):
    """The hand-over model with the unsigned division and long product GCC uses here."""
    q = m = 0

    def _execute(self, op, in_slot):
        if op == 0x0019:                                    # div0u
            self.q = self.m = self.t = 0
        elif op & 0xF00F == 0x3004:                         # div1 Rm,Rn
            r, n, d = self.r, op >> 8 & 15, self.r[op >> 4 & 15]
            old, top = self.q, r[n] >> 31
            v = (r[n] << 1 | self.t) & 0xFFFFFFFF
            if old == self.m:
                carry, v = v < d, (v - d) & 0xFFFFFFFF
            else:
                carry, v = v + d > 0xFFFFFFFF, (v + d) & 0xFFFFFFFF
            r[n] = v
            self.q = top ^ self.m ^ carry
            self.t = int(self.q == self.m)
        elif op & 0xF00F == 0x3005:                         # dmulu.l Rm,Rn
            v = self.r[op >> 4 & 15] * self.r[op >> 8 & 15]
            self.mach, self.macl = v >> 32, v & 0xFFFFFFFF
        else:
            super()._execute(op, in_slot)


def stage_image(elf):
    with tempfile.TemporaryDirectory() as folder:
        out = Path(folder) / 'stage.bin'
        subprocess.run([str(NM).replace('-nm', '-objcopy'), '-O', 'binary', str(elf), str(out)], check=True)
        return out.read_bytes()


def takes_config(payload, elf, returned=False):
    """returned: the payload as the way back from a game leaves it, with more records filled."""
    names = {n: int(a, 16) for a, n in re.findall(
        r'^([0-9a-f]+) \w (\S+)$', subprocess.run([str(NM), str(elf)], check=True, capture_output=True,
                                                   text=True).stdout, re.M)}
    wire = int(re.search(r'KUI_RETAIL_MAP_OFFSET (0x[0-9a-f]+)',
                         (ROOT / 'include/kui/retail_loader_layout.h').read_text()).group(1), 16)
    image = stage_image(elf)
    config = names['__smash_card_session_config'] - STAGE
    # The prepared payload carries this stage, with the config filled in.
    at = payload.find(image[:config])
    assert at >= 0 and payload.find(image[:config], at + 1) < 0, 'the payload does not carry this stage.elf'
    config_bytes = 4224
    assert returned or payload[at + config + config_bytes:at + len(image)] == image[config + config_bytes:]
    assert payload[at + config:at + config + config_bytes] != image[config:config + config_bytes], 'the config is blank'

    m = Start()
    ram = BASE & 0xFFFFFF
    m.ram[ram:ram + len(payload)] = payload
    m.ram[STAGE & 0xFFFFFF:(STAGE & 0xFFFFFF) + len(image)] = payload[at:at + len(image)]
    quiet = {names[n] for n in ('_retail_display_capture', '_retail_display_restore', '_retail_display_line',
                                '_smash_outer_return_mark') if n in names}
    line, stop = names['_retail_display_line'], names['_stopped']
    m.r[4], m.r[15], m.pr, m.pc = BASE + wire, 0x8CFF0000, 0x8CFFFFF0, names['_kui_retail_stage_main']

    def said():
        a = m.r[4] & 0xFFFFFF
        return bytes(m.ram[a:m.ram.index(0, a)]).decode('latin1')

    for _ in range(30_000_000):
        if m.pc == stop:
            sys.exit('FAIL: the module stops with "%s", detail %08x' % (said(), m.r[5]))
        if m.pc == line:
            assert said() == 'LAUNCHER HAS SHUT DOWN', said()
            return
        if m.pc in quiet:
            m.pc = m.pr
            continue
        m.step()
    sys.exit('FAIL: step limit')


def main():
    takes_config(Path(sys.argv[1]).read_bytes(), Path(sys.argv[2]))
    print('PASS the menu module takes the config K-UI prepared')


if __name__ == '__main__':
    main()
