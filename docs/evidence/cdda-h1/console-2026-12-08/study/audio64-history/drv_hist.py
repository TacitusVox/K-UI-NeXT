# Model: AUDIO64.DRV started over a filled sound memory (as the sd library's finish leaves it), then
# fed no-op commands through its ring; reports every store into 0xC000..0x10000 above the history and
# any store outside sound memory. Prints addresses, counts and values of the fill only.
import importlib.util, struct, sys
spec = importlib.util.spec_from_file_location("manatee_read", "/home/user/K-UI-NeXT/tools/manatee_read.py")
mr = importlib.util.module_from_spec(spec); spec.loader.exec_module(mr)
from unicorn import UC_HOOK_MEM_WRITE
from unicorn.arm_const import UC_ARM_REG_PC
image = open(sys.argv[1], 'rb').read()
fill = int(sys.argv[2], 16); ncmd = int(sys.argv[3]); fiqs = len(sys.argv) > 4; taken = [0]
run = mr.Run(image)
# acSystemInstallDriver: the image to 0..0x5160, a zero word at 0x30040; nothing else is cleared.
run.mu.mem_write(len(image), struct.pack('<I', fill) * ((mr.MEMORY - len(image)) // 4))
run.mu.mem_write(len(image), bytes(0x5160 - len(image)))
run.mu.mem_write(0x30040, bytes(4))
# Hardware has no fault: an access outside sound memory reaches a mirror. The model maps a page of the
# fill there on first touch and counts it.
from unicorn import UC_HOOK_MEM_READ_UNMAPPED, UC_HOOK_MEM_WRITE_UNMAPPED
mapped = []
def on_unmapped(mu, access, address, size, value, data):
    page = address & ~0xfff
    mu.mem_map(page, 0x1000); mu.mem_write(page, struct.pack('<I', fill) * 0x400)
    mapped.append((cmdno[0], address, 'w' if access == 20 or access == 21 else 'r', mu.reg_read(UC_ARM_REG_PC)))
    return True
hits = []; cmdno = [0]; outside = []
run.mu.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, on_unmapped)
def on_w(mu, access, address, size, value, data):
    if 0xd000 <= address < 0x10000:
        hits.append((cmdno[0], address, size, value & 0xffffffff, mu.reg_read(UC_ARM_REG_PC)))
    if address >= mr.MEMORY and not (0x800000 <= address < 0x810000):
        outside.append((cmdno[0], address, size, mu.reg_read(UC_ARM_REG_PC)))
run.mu.hook_add(UC_HOOK_MEM_WRITE, on_w)
ok = run.go(0, 3000000); run.fault = None
print("fill %08x: start-up ran %s fault %s; [B40C]=%08x" % (fill, ok, run.fault, run.word(0xb40c)))
run.phase = "idle"; run.touched["idle"] = set()
processed = 0
for n in range(1, ncmd + 1):
    cmdno[0] = n
    slot = run.word(0x39dc)
    if not (0xb200 <= slot < 0xb400): slot = 0xb200
    run.mu.mem_write(slot, bytes([0x40, 0xff, 0, 0]) + bytes(12))
    run.mu.mem_write(0xb400, b'\x01')
    run.go(run.mu.reg_read(UC_ARM_REG_PC), 20000)
    if run.fault: print("fault at command", n, run.fault); break
    if run.mu.mem_read(slot, 1)[0] == 0: processed += 1
    if fiqs and run.interrupt(2): run.go(run.mu.reg_read(UC_ARM_REG_PC), 400); taken[0] += 1
if fiqs:
    for _ in range(mr.INTERRUPTS):
        if not run.interrupt(2) or not run.go(run.mu.reg_read(UC_ARM_REG_PC), 400): break
        taken[0] += 1
    print("fiqs taken", taken[0])
print("commands processed %d of %d; [B40C] now %08x" % (processed, ncmd, run.word(0xb40c)))
print("accesses outside sound memory (model maps a page of the fill):", len(mapped), " ".join("cmd%d:%s@%08x(pc %x)" % (c, k, a, p) for c, a, k, p in mapped[:6]))
print("stores outside sound memory and registers:", len(outside), " ".join("cmd%d@%08x" % (c, a) for c, a, s, p in outside[:4]))
by = {}
for c, a, s, v, p in hits: by.setdefault(a, []).append(c)
print("stores into 0xD000..0xFFFF: %d" % len(hits))
for a in sorted(by):
    cs = by[a]
    print("  %05x: %d stores, at commands %s%s" % (a, len(cs), " ".join(map(str, cs[:8])), " ..." if len(cs) > 8 else ""))
pcs = sorted(set(p for c, a, s, v, p in hits))
print("  by driver pc:", " ".join("%x" % p for p in pcs))
vals = sorted(set(v for c, a, s, v, p in hits))
print("  values stored:", " ".join("%x" % v for v in vals[:8]))

regs = {}
for phase, reg, v in run.chip_writes:
    if reg in (0x2800, 0x2804, 0x2040, 0x2044): regs.setdefault(reg, []).append(v)
print("chip regs written:", " ".join("%04x=%s" % (r, "/".join("%x" % x for x in sorted(set(vs)))) for r, vs in sorted(regs.items())))
print("driver words after run: C200=%08x C280=%08x C288=%08x C28C=%08x" % (run.word(0xc200), run.word(0xc280), run.word(0xc288), run.word(0xc28c)))
