# Critic check: AUDIO64.DRV started over the sd library's fill (0x44504d44), then every host command
# code (0x01-0x3F, 0x80-0xAF) with three parameter sets, FIQs between commands. Reports stores into
# 0xD000..0xFFFF by driver pc, splitting the command history writer (pc 0x3a5c..0x3ab0) from all others.
# Prints addresses, counts and pcs only; no driver bytes.
import importlib.util, struct, sys
spec = importlib.util.spec_from_file_location("manatee_read", "/home/user/K-UI-NeXT/tools/manatee_read.py")
mr = importlib.util.module_from_spec(spec); spec.loader.exec_module(mr)
from unicorn import UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ_UNMAPPED, UC_HOOK_MEM_WRITE_UNMAPPED
from unicorn.arm_const import UC_ARM_REG_PC
image = open(sys.argv[1], 'rb').read()
fill = int(sys.argv[2], 16)
run = mr.Run(image)
run.mu.mem_write(len(image), struct.pack('<I', fill) * ((mr.MEMORY - len(image)) // 4))
run.mu.mem_write(len(image), bytes(0x5160 - len(image)))
run.mu.mem_write(0x30040, bytes(4))
mapped = []
def on_unmapped(mu, access, address, size, value, data):
    page = address & ~0xfff
    mu.mem_map(page, 0x1000); mu.mem_write(page, struct.pack('<I', fill) * 0x400)
    mapped.append((cur[0], address, mu.reg_read(UC_ARM_REG_PC)))
    return True
run.mu.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, on_unmapped)
cur = ['start']; hits = []; heap = []
def on_w(mu, access, address, size, value, data):
    pc = mu.reg_read(UC_ARM_REG_PC)
    if 0xd000 <= address < 0x10000: hits.append((cur[0], address, size, value & 0xffffffff, pc))
    if 0x10000 <= address < 0x30040 and not (0x3a5c <= pc <= 0x3ab0): heap.append((cur[0], address, pc))
run.mu.hook_add(UC_HOOK_MEM_WRITE, on_w)
ok = run.go(0, 3000000); run.fault = None
print("fill %08x start-up ok %s; [B40C]=%08x" % (fill, ok, run.word(0xb40c)))
snap_mem = bytes(run.mu.mem_read(0, mr.MEMORY)); snap_regs = run.mu.context_save()
def restore():
    run.mu.mem_write(0, snap_mem); run.mu.context_restore(snap_regs)
sets = [bytes(14), b'\xff' * 14, bytes(range(1, 15))]
sent = faults = 0; flist = []
for code in list(range(0x01, 0x40)) + list(range(0x80, 0xb0)):
    for si, p in enumerate(sets):
        cur[0] = "%02x/%d" % (code, si)
        slot = run.word(0x39dc)
        if not (0xb200 <= slot < 0xb400): slot = 0xb200
        run.mu.mem_write(slot, bytes([code, 0xff]) + p)
        run.mu.mem_write(0xb400, b'\x01')
        if not run.go(run.mu.reg_read(UC_ARM_REG_PC), 40000) or run.fault:
            faults += 1; flist.append(cur[0]); run.fault = None; restore()
        sent += 1
        for _ in range(4):
            if run.interrupt(2): run.go(run.mu.reg_read(UC_ARM_REG_PC), 400)
print("commands sent %d, model faults %d; [B40C] now %08x" % (sent, faults, run.word(0xb40c)))
hist = [h for h in hits if 0x3a5c <= h[4] <= 0x3ab0]
other = [h for h in hits if not (0x3a5c <= h[4] <= 0x3ab0)]
print("stores into 0xD000..0xFFFF: history writer %d (addresses %s), other %d" % (
    len(hist), " ".join(sorted(set("%05x" % h[1] for h in hist))), len(other)))
by = {}
for c, a, s, v, pc in other: by.setdefault((pc), []).append((c, a))
for pc in sorted(by):
    lst = by[pc]
    print("  pc %05x: %d stores, %05x..%05x, first by command %s" % (pc, len(lst), min(a for c, a in lst), max(a for c, a in lst), lst[0][0]))
print("stores into 0xD010..0xFFFF by any pc: %d" % sum(1 for h in hits if h[1] >= 0xd010))
print("stores into 0x10000..0x3003F (not history): %d; pcs %s" % (len(heap), " ".join(sorted(set("%x" % p for c, a, p in heap))[:12])))
print("accesses outside sound memory: %d (first: %s)" % (len(mapped), " ".join("%s@%08x/pc%x" % m for m in mapped[:4])))
print("stopped early:", " ".join(flist))
