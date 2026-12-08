# Run Spec Ops' AUDIO64.DRV on tools/manatee_read.py's ARM7 model (read in place).
# Prints only register addresses and values the driver writes, no driver bytes.
import importlib.util, struct, sys
spec = importlib.util.spec_from_file_location("manatee_read", "/home/user/K-UI-NeXT/tools/manatee_read.py")
reader = importlib.util.module_from_spec(spec); spec.loader.exec_module(reader)
from unicorn.arm_const import UC_ARM_REG_PC
path = sys.argv[1]
image = open(path, 'rb').read()
print("version word %08x date hash %04x bytes %d" % (reader.le32(image, 0x20), reader.date_hash(image), len(image)))
def started():
    run = reader.Run(image)
    run.mu.mem_write(len(image), bytes(0x200000 - len(image)))
    if not run.go(0, 3000000) or run.fault:
        return None
    return run
run = started()
print("start-up ran:", run is not None)
mix = [(p, r, v) for p, r, v in run.chip_writes if r in (0x2040, 0x2044)]
print("start-up writes to 0x2040/0x2044 (in order):", ["%04x=%08x" % (r, v) for p, r, v in mix])
others = sorted(set(r for p, r, v in run.chip_writes if 0x2000 <= r < 0x2048))
print("start-up writes to 0x2000..0x2047 (registers):", ["%04x" % r for r in others])
print("final values 0x2040/0x2044:", "%08x %08x" % (run.registers.get(0x2040, -1) & 0xffffffff, run.registers.get(0x2044, -1) & 0xffffffff))
# common registers written by start-up, for orientation (addresses only, few)
common = sorted(set(r for p, r, v in run.chip_writes if r >= 0x2800))
print("start-up common regs written (0x2800..0x2fff):", ["%04x" % r for r in common if r < 0x3000])
def send(words, steps=400000):
    r = started()
    r.phase = "cmd"
    r.touched["cmd"] = set()
    r.chip_writes.clear()
    r.mu.mem_write(0xb200, struct.pack("<4I", *words))
    r.mu.mem_write(0xb400, b"\x01")
    r.go(r.mu.reg_read(UC_ARM_REG_PC), steps)
    return r
for left, right in [(0,0),(1,1),(8,8),(16,16),(50,50),(64,64),(100,100),(112,112),(120,120),(127,127),(50,0),(0,50)]:
    r = send((0x35 | 0xff << 8 | left << 16 | right << 24, 0, 0, 0))
    w = [(reg, v) for p, reg, v in r.chip_writes if p == "cmd" and 0x2000 <= reg < 0x2048]
    other = sorted(set(reg for p, reg, v in r.chip_writes if p == "cmd" and not (0x2000 <= reg < 0x2048)))
    print("0x35 vol L=%3d R=%3d -> %s ; other regs: %s" % (left, right, ["%04x=%04x" % (reg, v & 0xffff) for reg, v in w], ["%04x" % x for x in other][:8]))
for lp, rp in [(0,0),(0,127),(127,0),(64,64),(16,16),(31,31)]:
    r = send((0x36 | 0xff << 8 | lp << 16 | rp << 24, 0, 0, 0))
    w = [(reg, v) for p, reg, v in r.chip_writes if p == "cmd" and 0x2000 <= reg < 0x2048]
    print("0x36 pan L=%3d R=%3d -> %s" % (lp, rp, ["%04x=%04x" % (reg, v & 0xffff) for reg, v in w]))
