#!/usr/bin/env python3
"""docs/freestyle-low-keep-spec.md, check 4: Freestyle Scooter PAL's routine
8C0A4760 on the SH model of tests/test_vmu_native_heap_execution.py, from the
original program and from the edited one.

Usage: python3 -I sh_model.py FREESTYLE_PAL_1ST_READ.BIN
The program is the owner's file and is never committed."""
import hashlib, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tests"))
import test_vmu_native_heap_execution as heap_model  # noqa: E402
from test_vmu_native_heap_execution import SH, MASK, signed  # noqa: E402

# SH.run stops at 20,000 instructions, sized for one allocator call. The
# game's fill of 16,128 bytes takes more, so this run alone gets ten times
# the bound; the model is otherwise unchanged.
heap_model.range = lambda n: range(n * 10)

SHA = "b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c"
ENTRY, EDIT, LOW, HIGH = 0x8C0A4760, 0x9476C, 0x8C004000, 0x8C008000
CLEAR, CLEAR_END = 0x8C004100, 0x8C008000
STACK, CALLER = 0x8C00F000, 0xDEADBEEE


class FillSH(SH):
    """The heap model plus the few opcodes the game's byte fill uses.
    Anything else still fails loudly."""

    def plain(self, op, pc):
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xF00F == 0x2000:            # mov.b Rm,@Rn
            self.executing = pc; self.instructions += 1
            self.write(self.r[n], self.r[m], 1)
        elif op & 0xF00F == 0x2004:          # mov.b Rm,@-Rn
            self.executing = pc; self.instructions += 1
            self.r[n] = (self.r[n] - 1) & MASK
            self.write(self.r[n], self.r[m], 1)
        elif op & 0xF00F == 0x2005:          # mov.w Rm,@-Rn
            self.executing = pc; self.instructions += 1
            self.r[n] = (self.r[n] - 2) & MASK
            self.write(self.r[n], self.r[m], 2)
        elif op & 0xF0FF == 0x4010:          # dt Rn
            self.executing = pc; self.instructions += 1
            self.r[n] = (self.r[n] - 1) & MASK
            self.flag(self.r[n] == 0)
        elif op & 0xF00F == 0x600C:          # extu.b Rm,Rn
            self.executing = pc; self.instructions += 1
            self.r[n] = self.r[m] & 0xFF
        elif op & 0xF00F == 0x600E:          # exts.b
            self.executing = pc; self.instructions += 1
            self.r[n] = signed(self.r[m] & 0xFF, 8) & MASK
        elif op & 0xF0FF == 0x4018:          # shll8
            self.executing = pc; self.instructions += 1
            self.r[n] = (self.r[n] << 8) & MASK
        elif op & 0xF0FF == 0x4028:          # shll16
            self.executing = pc; self.instructions += 1
            self.r[n] = (self.r[n] << 16) & MASK
        elif op & 0xF0FF == 0x4015:          # cmp/pl
            self.executing = pc; self.instructions += 1
            self.flag(0 < self.r[n] < 0x80000000)
        elif op & 0xF0FF == 0x4011:          # cmp/pz
            self.executing = pc; self.instructions += 1
            self.flag(self.r[n] < 0x80000000)
        elif op & 0xFF00 == 0x8800:          # cmp/eq #imm,r0
            self.executing = pc; self.instructions += 1
            self.flag(self.r[0] == signed(op & 255, 8) & MASK)
        elif op & 0xF00F == 0x3003:          # cmp/ge (signed)
            self.executing = pc; self.instructions += 1
            self.flag(signed(self.r[n], 32) >= signed(self.r[m], 32))
        elif op & 0xF00F == 0x3007:          # cmp/gt (signed)
            self.executing = pc; self.instructions += 1
            self.flag(signed(self.r[n], 32) > signed(self.r[m], 32))
        elif op & 0xF00F == 0x200A:          # xor
            self.executing = pc; self.instructions += 1
            self.r[n] ^= self.r[m]
        else:
            super().plain(op, pc)


def run(image, label):
    sh = FillSH(image)
    # SH.run starts with pr = CALLER and returns only when the routine
    # jumps back there, with r8-r14, r15 and IMASK checked as they were.
    _, writes, count = sh.run(ENTRY, (), STACK)
    assert sh.pc == CALLER and sh.pr == CALLER, label
    low = [(a, v, c) for _, a, v, c in writes if LOW <= (a | 0x80000000) & 0x9FFFFFFF < HIGH]
    other = [(a, v, c) for _, a, v, c in writes if not LOW <= (a | 0x80000000) & 0x9FFFFFFF < HIGH]
    return sh, low, other, count


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    data = Path(sys.argv[1]).read_bytes()
    assert hashlib.sha256(data).hexdigest() == SHA
    assert data[EDIT:EDIT + 2] == b"\x0b\x41"
    edited = bytearray(data)
    edited[EDIT:EDIT + 2] = b"\x09\x00"
    assert [i for i, (a, b) in enumerate(zip(data, edited)) if a != b] == [EDIT, EDIT + 1]

    sh, low, other, count = run(data, "original")
    covered = set()
    for a, v, c in low:
        assert v == 0
        covered.update(range(a & 0x1FFFFFFF, (a & 0x1FFFFFFF) + c))
    want = set(range(CLEAR & 0x1FFFFFFF, CLEAR_END & 0x1FFFFFFF))
    assert covered == want, (len(covered), len(want))
    print(f"original: {len(low)} stores, {len(covered)} bytes zeroed at 8C004100-8C007FFF, "
          f"{len(other)} other stores, {count} instructions")

    sh, low, other, count = run(bytes(edited), "edited")
    assert not low, low[:4]
    assert len(other) == 2 and all(STACK - 8 <= (a | 0x80000000) < STACK for a, _, _ in other), other
    print(f"edited: no store in 8C004000-8C007FFF; its only stores are {len(other)} stack pushes "
          f"({', '.join(f'{a:08X}' for a, _, _ in other)}); returned to the caller with r8-r14, "
          f"r15 and pr kept; {count} instructions")
    print("check 4: ok")


if __name__ == "__main__":
    main()
