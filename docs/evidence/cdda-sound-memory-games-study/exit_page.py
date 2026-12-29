# SPDX-License-Identifier: GPL-3.0-only
"""What a built CD music reader does when the game leaves through the console's menu call.

usage: python3 -I exit_page.py BUILD

BUILD is a reader's build folder (resident-sci.elf, native-worker.elf). The
linked low part runs on tests/sh4_mini.py from its menu hook, function 1,
with marked registers, until it either jumps to the console's reset address
or reaches the worker's report. For the report the words behind the page's
rows "GAME PR R14 R13 R12 R11" and "R10 R9 R8 SP" are printed: they must be
the game's own. Function 2, the disc check, must answer 0.
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path[:0] = [os.path.join(ROOT, "tests")]
sys.dont_write_bytecode = True
import sh4_mini  # noqa: E402

NM = os.path.join(os.environ.get("KUI_SH", "/home/user/K-UI-NeXT/.deps/sh-elf/bin"), "sh-elf-nm")
PR = 0x8C02CC20
MARKS = {8: 0x88888888, 9: 0x99999999, 10: 0xAAAAAAAA, 11: 0xBBBBBBBB, 12: 0xCCCCCCCC, 13: 0xDDDDDDDD, 14: 0xEEEEEEEE}


class Machine(sh4_mini.Machine):
    sr = 0x40000000

    def _execute(self, op, in_slot):
        if op & 0xF0FF == 0x0002:  # stc sr,Rn
            self.r[op >> 8 & 15] = self.sr
        elif op & 0xF0FF == 0x400E:  # ldc Rn,sr
            self.sr = self.r[op >> 8 & 15]
        else:
            super()._execute(op, in_slot)


def start(build, function):
    m = Machine()
    names = {}
    for part in ("resident-sci.elf", "native-worker.elf"):
        path = os.path.join(build, part)
        m.load_elf(path)
        names[part] = sh4_mini.Machine.symbols(path, NM)
    low, worker = names["resident-sci.elf"], names["native-worker.elf"]
    m.map(0x8C007E80, bytes(0x180))  # the low part's hook stack
    m.map(0x8C00F000, bytes(0x400))
    lease = 0x0C100000  # the worker is linked there
    control = low["_kui_vmu_observe_boot_control"]
    for offset, value in ((8, 4), (12, lease), (32, worker["__vmu_native_worker_end"]),  # status INSTALLED, lease, worker's end
                          (40, worker["_kui_vmu_native_passive_terminal"])):
        m.write(control + offset, value, 4)
    for n, v in MARKS.items():
        m.r[n] = v
    m.r[4], m.r[15], m.pr, m.pc = function, 0x8C00F300, PR, low["_kui_retail_menu_hook"]
    return m, low, worker


def main():
    build = sys.argv[1]
    m, low, worker = start(build, 2)
    while m.pc != PR:
        m.step()
    print(f"function 2: answers {m.r[0]}, stack {'kept' if m.r[15] == 0x8C00F300 else 'LOST'}")
    m, low, worker = start(build, 1)
    for _ in range(5000):
        if m.pc in (0xA0000000, worker["_kui_vmu_native_passive_report"]):
            break
        m.step()
    if m.pc == 0xA0000000:
        print("function 1: jumps to A0000000, the console's reset address: a restart, no page")
        return
    if m.pc != worker["_kui_vmu_native_passive_report"]:
        sys.exit("function 1: ended nowhere")
    caller, sp = struct.unpack("<2I", m.bytes_at(worker["_kui_toy_exit_witness"], 8))
    saved = struct.unpack("<10I", m.bytes_at(sp, 40))
    right = saved[2] == PR and list(saved[3:10]) == [MARKS[n] for n in range(14, 7, -1)]
    print(f"function 1: the worker's report, SP {sp:08X}, interrupts {'masked' if m.sr & 0x100000F0 == 0x100000F0 else 'OPEN'}")
    print("  GAME PR R14 R13 R12 R11  " + " ".join(f"{v:08X}" for v in saved[2:7]))
    print("  R10 R9 R8 SP             " + " ".join(f"{v:08X}" for v in saved[7:10]) + f" {sp:08X}")
    print("  the game's own registers and caller: " + ("yes" if right else "NO"))
    sys.exit(0 if right else "FAIL")


if __name__ == "__main__":
    main()
