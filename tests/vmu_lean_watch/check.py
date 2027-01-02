# SPDX-License-Identifier: GPL-3.0-only
"""PC checks of the linked watch: runs the exact bytes that go into the test
reader in sh4.py's processor model, against a model of the Maple chip and ten
ways a game's driver can use it. Also runs the launch stage's installer from
the linked stage. A model is not a console: caches, timing and the real chip
are what the console test is for.

Usage: check.py OUT_DIR    (after build.py OUT_DIR)"""
import json, struct, subprocess, sys
from pathlib import Path
from sh4 import SH4, Stop, MD, BL, RB, M
OUT = Path(sys.argv[1]); HOME = 0x8C002000; GAME = 0x8C010000
LIST, REPLY, BUILD, WORK, USE, DONE = 0x0C200000, 0x0C201000, 0x8C0F0000, 0x8C0F0010, 0x8C0F0020, 0x8C0F0030
NEXT_GD, NEXT_MENU = 0x8C006918, 0x8C0069F8
DECOY_AT, ANNOUNCE_AT = 3600, 1800
COUNTS = ("stops starts handed lost no_address late unsure masked most odd changed moved empty announced nobody "
          "asked readdressed back real writes flood in_use again").split()

def symbols(elf):
    out = subprocess.check_output(["sh-elf-nm", str(elf)], text=True)
    return {n: int(a, 16) for a, _, n in (x.split() for x in out.splitlines() if len(x.split()) == 3)}
SYM = symbols(OUT / "home/watch.elf"); IMAGE = (OUT / "home/watch.bin").read_bytes()

def assemble(name, text):
    d = OUT / "drivers"; d.mkdir(exist_ok=True)
    (d / f"{name}.S").write_text(text)
    subprocess.run(["sh-elf-as", "-little", "-isa=sh4", "-o", str(d / f"{name}.o"), str(d / f"{name}.S")], check=True)
    subprocess.run(["sh-elf-objcopy", "-O", "binary", str(d / f"{name}.o"), str(d / f"{name}.bin")], check=True)
    return (d / f"{name}.bin").read_bytes()

class Console(SH4):
    """Main memory, the debug unit, and the Maple chip with one controller."""
    def __init__(self):
        super().__init__()
        self.star = self.status = self.enable = 0; self.finish = None
        self.units = 0; self.wire = []; self.line = 0; self.pvr = {}; self.frame = None
        self.length = 400; self.bad = []; self.reply_writes = []; self.header_writes = []
        self.watching = self.audit; self.page_open = False; self.seconds = 100; self.sniff = None
    def inside(self): return HOME <= (self.pc & ~0x20000000) < SYM["__watch_end"] - 0x20000000
    def audit(self, a, n, v):
        """Every store made by the watch's own code."""
        if not self.inside(): return
        p = a & 0x1FFFFFFF
        if SYM["__watch_code_end"] + 0x20000000 <= a < SYM["__watch_end"]: return
        if a in self.UBC or a == 0xFFC00010: return
        if a == 0xA05F6C04: self.bad.append(a)
        if p in self.headers and n == 4: self.header_writes.append(v); return
        if p == REPLY and n == 4: self.reply_writes.append(v); return
        if self.page_open and (a & 0xFF000000 == 0xA5000000 or 0xA05F8000 <= a < 0xA05F8100): return
        if self.handler is False and self.r[15] - 64 <= a < self.r[15] + 64: return   # the caller's stack
        self.bad.append(a)
    headers = {}
    def rom_load(self, p, n): return 0
    def device_load(self, a, n):
        if a == 0xA05F6C04: return self.star
        if a == 0xA05F6C18: return self.status
        if 0xA05F6C00 <= a < 0xA05F7000: return 0
        if a == 0xA05F810C: self.line = (self.line + 37) % 525; return self.line
        if a == 0xA05F688C: return 0
        if a == 0xA0710000: return self.seconds >> 16
        if a == 0xA0710004: return self.seconds & 65535
        if 0xA05F8000 <= a < 0xA05F8100: return self.pvr.get(a, 0)
        raise Stop(f"load {a:08X} at {self.pc:08X}")
    def device_store(self, a, n, v):
        if a == 0xA05F6C04: self.star = v & 0x1FFFFFE0
        elif a == 0xA05F6C18:
            if v & 1 and self.enable: self.start()
        elif a == 0xA05F6C14: self.enable = v & 1
        elif 0xA05F6C00 <= a < 0xA05F7000: pass
        elif a & 0xFF000000 == 0xA5000000:
            if self.frame is not None: self.frame[(a - 0xA5000000) // 2] = v; 
            if n == 4: raise Stop("wide pixel")
        elif 0xA05F8000 <= a < 0xA05F8100: self.pvr[a] = v
        else: raise Stop(f"store {a:08X} at {self.pc:08X}")
    def start(self):
        if self.status: raise Stop("the chip was started twice")
        self.status = 1; self.finish = self.now + self.length; self.sent = self.requests(self.star)
        self.wire.append([(port, head >> 8 & 255, head & 255) for port, _, head, _ in self.sent])
    def requests(self, at):
        out = []
        while True:
            c = self.w32(at)
            if c & 0x700 == 0x700:
                if c >> 31: return out
                at += 4; continue
            out.append((c >> 16 & 3, self.w32(at + 4), self.w32(at + 8), at + 8)); at += 12 + 4 * (c & 255)
            if c >> 31: return out
    def tick(self):
        if self.status and self.now >= self.finish:
            for port, rx, head, _ in self.sent:
                if port == 0 and head >> 8 & 255 == 0x20:
                    self.p32(rx, 0x08000000 | (0x20 | self.units) << 16 | 8); self.p32(rx + 4, 0x01000000)
                else: self.p32(rx, 0xFFFFFFFF)
            self.status = 0

class Game:
    """The part of a driver that builds and reads lists; the register
    accesses are real instructions."""
    def __init__(self, cpu, polls, **k):
        self.cpu, self.polls, self.k = cpu, polls, k; self.n = 0; self.slot = False; self.seen = []; self.kept = True
        cpu.headers = {}
        cpu.native.update({BUILD: self.build, WORK: self.work, USE: self.use, DONE: self.done, NEXT_GD: self.back, NEXT_MENU: self.back})
        self.gd = 0
    def back(self, c): self.gd += c.pc == NEXT_GD; c.pc = c.pr
    def build(self, c):
        k = self.k; items = [(0, 0x20, 9, 1)]
        if self.slot: items.append((0, 0x01, 0x0C if k.get("write") else 1, 0))
        if k.get("foreign"): items.append((0, 0x10, 1, 0))
        items += [(p, p << 6 | 0x20, 1, 0) for p in (1, 2, 3)]
        at = LIST; c.headers = {}; self.list = []
        if k.get("nop_first"): c.p32(at, 0x700); at += 4
        for i, (port, to, cmd, words) in enumerate(items):
            last = i == len(items) - 1 and not k.get("nop_last")
            c.p32(at, (1 << 31 if last else 0) | port << 16 | words)
            c.p32(at + 4, REPLY + i * 1024); head = words << 24 | port << 6 << 16 | to << 8 | cmd
            if k.get("odd"): head ^= 1 << 24
            c.p32(at + 8, head); c.headers[at + 8] = head; self.list.append((at + 8, head))
            at += 12 + words * 4
        if k.get("nop_last"): c.p32(at, 0x80000700)
        for i in range(8): c.p32(REPLY + i * 1024, 0)
        self.n += 1; c.pc = c.pr
        # the chip's own copy of a list that is flushed only after the address
    def work(self, c):
        if self.k.get("late_flush") and self.cpu.status == 0:
            at, head = self.list[1]; c.p32(at, head ^ 0x40)     # changed behind the watch
            c.headers[at] = head ^ 0x40
        c.now += 120; c.tick(); c.pc = c.pr
    def use(self, c):
        if c.status: raise Stop("the game read its answers too early")
        if not self.k.get("late_flush"):
            self.kept &= all(c.w32(a) == h for a, h in self.list)
        reply = c.w32(REPLY); self.seen.append(reply)
        self.slot = bool(reply & 0x10000) and reply != M
        c.r[0] = 0 if self.n >= self.polls else 1; c.pc = c.pr
    def done(self, c): raise StopIteration

# Register use -------------------------------------------------------------
CALL = lambda a: f"    mov.l ={a:#x},r0\n    jsr @r0\n    nop\n"
def literal(text):
    """'mov.l =value,rN' gets a pool at the end."""
    pool = {}; out = []
    for l in text.splitlines():
        if "mov.l =" in l:
            v, reg = l.split("=")[1].split(","); pool.setdefault(v, f".Lp{len(pool)}"); l = l.split("mov.l")[0] + f"mov.l {pool[v]},{reg}"
        out.append(l)
    return "\n".join(out) + "\n    .align 2\n" + "".join(f"{n}: .long {v}\n" for v, n in pool.items())
ADDRESS, START = "    mov.l r9,@(4,r8)\n", "    mov #1,r1\n    mov.l r1,@(24,r8)\n"
ENABLE = "    mov #1,r1\n    mov.l r1,@(20,r8)\n"
WAIT = "1: mov.l @(24,r8),r0\n    tst #1,r0\n    bf 1b\n"
ONCE = "1: " + CALL(WORK) + "    dt r10\n    bf 1b\n    mov #30,r10\n" + "2: mov.l @(24,r8),r0\n    tst #1,r0\n    bf 2b\n"
def program(body, first="", sr=MD):
    return literal(f"""    .text
start:
    mov.l ={sr:#x},r0
    ldc r0,sr
    mov.l =0x8c0000bc,r1
    mov.l @r1,r1
    jsr @r1
    nop
    mov.l =0xa05f6c00,r8
    mov.l ={LIST:#x},r9
    mov #30,r10
{first}loop:
{body}{CALL(USE)}    tst r0,r0
    bt done
    bra loop
    nop
done:
    mov.l =0x8c0000bc,r1
    mov.l @r1,r1
    jsr @r1
    nop
{CALL(DONE)}""")
B = CALL(BUILD); MASKED = f"    mov.l ={MD | BL:#x},r0\n    ldc r0,sr\n"; OPEN = f"    mov.l ={MD:#x},r0\n    ldc r0,sr\n"
DRIVERS = {
    "plain": program(B + ADDRESS + ENABLE + START + ONCE),
    "polling": program(B + ADDRESS + ENABLE + START + WAIT),
    "address_once": program(B + ENABLE + START + WAIT, first=ADDRESS),
    "others_first": program(B + "    mov #0,r1\n    mov.l r1,@(20,r8)\n    mov.l r1,@(16,r8)\n    mov.l @(24,r8),r2\n" + ADDRESS + ENABLE + START + WAIT),
    "slot_store": program(B + "    bra 5f\n" + ADDRESS + "    nop\n5:\n" + ENABLE + START + WAIT),
    "two_lists": program(B + ADDRESS + ENABLE + START + WAIT + CALL(USE) + B + ADDRESS + START + WAIT),
    "no_look": program(B + ADDRESS + ENABLE + START + "1: " + CALL(WORK) + "    dt r10\n    bf 1b\n    mov #30,r10\n"),
    "bank1": program(B + "    mov.l =0xa05f6c04,r2\n    mov.l r9,@r2\n    mov #1,r1\n    add #20,r2\n    mov.l r1,@-r2\n" + "    mov #24,r0\n    mov.l r1,@(r0,r8)\n" + WAIT, sr=MD | RB),
    "gbr": program("    ldc r8,gbr\n" + B + "    mov r9,r0\n    mov.l r0,@(4,gbr)\n    mov #1,r0\n    mov.l r0,@(20,gbr)\n    mov.l r0,@(24,gbr)\n1: mov.l @(24,gbr),r0\n    tst #1,r0\n    bf 1b\n"),
    "blocked": program(B + MASKED + ADDRESS + ENABLE + START + OPEN + CALL(0x8C0E0000) + WAIT),
    "late_flush": program(B + ADDRESS + CALL(WORK) + ENABLE + START + WAIT),
    "never_ends": program(B + ADDRESS + ENABLE + START + "3: mov.l @(16,r8),r0\n    bra 3b\n    nop\n"),
}

def boot(driver):
    c = Console()
    for a in list(range(0x8C00100C, 0x8C0010F0, 4)) + list(range(0x8C0010FC, 0x8C003B80, 4)): c.p32(a, a ^ 0xA5C35A3C)
    o = HOME - 0x8C000000; size = SYM["__watch_end"] - 0xAC002000; c.ram[o:o + size] = IMAGE + bytes(size - len(IMAGE))
    bottom = SYM["__watch_stack_bottom"] - 0xAC000000; c.ram[bottom:bottom + 0x300] = struct.pack("<I", 0xA5C35A3C) * 0xC0
    head = struct.unpack_from("<6I", IMAGE); code = struct.unpack_from(f"<{(head[4] - HOME) // 4}I", IMAGE); s = 0
    for w in code: s = ((s << 1 | s >> 31) + w) & M
    launch = SYM["_watch_launch"]
    for i, v in enumerate((NEXT_GD, NEXT_MENU, 0x12345678, 6, 0x8C003B80, 0, 0, s)): c.p32(launch + 4 * i, v)
    c.p32(0x8C0000BC, head[1]); c.p32(0x8C0000E0, head[2])
    c.ram[0x10000:0x10000 + len(driver)] = driver
    c.pc = GAME; c.r[15] = 0x8C00F400; c.set_sr(MD)
    c.r[8:15] = [0x08080808 * 1 + i for i in range(7)]
    return c
def counts(c):
    v = struct.unpack_from("<23I6H3I16H4B", c.ram, SYM["_watch"] - 0xAC000000)
    out = dict(zip(COUNTS, v)); out["time"] = v[23:29]; out["at"] = v[29:32]; out["order"] = v[32:48]; out["menu"] = v[48:52]
    return out
def play(name, polls=12, handed=0, **k):
    c = boot(assemble(name, DRIVERS[name])); g = Game(c, polls, **k); c.units = k.get("units", 0)
    c.length = k.get("length", 2500)
    def gd_again(cpu): cpu.pr, cpu.pc, cpu.hold = cpu.pr, cpu.w32(0x8C0000BC), cpu.pr
    c.native[0x8C0E0000] = gd_again
    set_to = handed
    try:
        while c.now < 20_000_000:
            c.step()
            if set_to and counts(c)["starts"]: c.p32(SYM["_watch"] + 8, set_to); set_to = 0
            if k.get("plug") and g.n == k["plug"]: c.units = 1
    except StopIteration: pass
    else: raise Stop(name + " did not end")
    r = counts(c)
    if c.bad: raise Stop(f"{name}: stores outside: {sorted(set(map(hex, c.bad)))[:6]}")
    if not g.kept: raise Stop(name + ": the game's list was left changed")
    free = 0
    while c.w32(SYM["__watch_stack_bottom"] + 4 * free) == 0xA5C35A3C: free += 1
    return c, g, r, 0x300 - 4 * free

results = []; deepest = 0
def case(title, name, want, polls=12, **k):
    global deepest
    c, g, r, used = play(name, polls, **k); deepest = max(deepest, used)
    for key, v in want.items():
        got = r[key]
        if (got != v if not callable(v) else not v(got)): raise SystemExit(f"FAILED {title}: {key} is {got}; {r}")
    quiet = [x for x in ("lost", "no_address", "late", "unsure", "masked", "odd", "changed", "moved", "flood", "in_use", "again", "writes", "real") if x not in want]
    if any(r[x] for x in quiet): raise SystemExit(f"FAILED {title}: {[(x, r[x]) for x in quiet if r[x]]}")
    results.append({"case": title, "driver": name, "counts": {x: r[x] for x in COUNTS if r[x]}})
    print("ok  ", title); return c, g, r
def need(ok, text):
    if not ok: raise SystemExit("FAILED " + text)

full = lambda n: {"starts": n, "handed": n}
c, g, r = case("one look for each frame", "plain", {**full(12), "empty": M})
need(r["order"][:3] == (0x0420, 0x1420, 0x1821), "first stops: " + str([hex(x) for x in r["order"][:4]])); need(g.gd == 2, "the disc calls go on")
case("a loop that waits for the chip", "polling", full(12))
case("the address written only once", "address_once", {"starts": 1, "handed": 12, "no_address": 11, "odd": 1})
case("other registers touched first", "others_first", full(12))
case("the address written in the slot after a jump", "slot_store", {"starts": 0, "handed": 12, "no_address": 12, "unsure": 12})
case("two lists back to back", "two_lists", {"starts": 12, "handed": 12})
case("a driver that never looks at the chip", "no_look", {"starts": 12, "handed": 0, "lost": 11})
case("the other register bank, all address forms", "bank1", full(12))
case("addresses through GBR", "gbr", full(12))
case("accesses while exceptions are blocked", "blocked", {"starts": 0, "handed": 12, "no_address": 12, "masked": 12})
case("a list ending in a NOP", "polling", full(12), nop_first=True, nop_last=True)
case("a list that is not understood", "polling", {**full(12), "odd": 12, "empty": 0}, odd=True)
case("a game that uses our number itself", "polling", {**full(12), "odd": 12}, foreign=True)
case("a list changed after its address was written", "late_flush", {**full(12), "changed": 12}, late_flush=True)

def phase(title, at, **k):
    global deepest
    c, g, r, used = play("polling", 140, handed=at - 4, **k); deepest = max(deepest, used)
    results.append({"case": title, "driver": "polling", "counts": {x: r[x] for x in COUNTS if r[x]}, "time": r["time"]})
    print("ok  ", title); return c, g, r
c, g, r = phase("the slot announced for 120 hand-overs", ANNOUNCE_AT)
need(sum(1 for x in g.seen if x & 0x10000) == 120 and r["asked"] == 120 and r["announced"] == M and not r["readdressed"] and not c.header_writes, "announcing")
need(all((0, 0x10, 1) not in w for w in c.wire) and r["time"][2] and r["time"][3], "announcing: on the wire as written")
c, g, r = phase("the slot sent to a number no device has", DECOY_AT)
need(r["readdressed"] == r["back"] == 120 == r["asked"] and r["nobody"] == M and r["announced"] == 0 and len(c.header_writes) == 240, "re-addressing")
need(sum((0, 0x10, 1) in w for w in c.wire) == 120 and all((0, 1, 1) not in w for w in c.wire) and r["time"][4], "re-addressing: nothing for the slot on the wire")
c, g, r = phase("a real card already there", ANNOUNCE_AT, units=1)
need(r["real"] == 1 and not c.reply_writes and not c.header_writes, "real card: nothing changed")
c, g, r = phase("a real card put in while the slot is announced", ANNOUNCE_AT, plug=50)
need(r["real"] == 1 and len(c.reply_writes) < 60, "real card during the test: stops")
c, g, r = phase("a write sent to the announced slot", ANNOUNCE_AT, write=True)
need(r["writes"] == 1 and len(c.reply_writes) == 1, "write seen: announcement ends")
c, g, r = phase("a write sent to the re-addressed slot", DECOY_AT, write=True)
need(r["writes"] == 1 and all((0, 1, 0x0C) not in w for w in c.wire), "a write never carries the slot's number")
c, g, r = phase("times without a card request", 604)
need(r["time"][0] and r["time"][1], "times")

# A chip that never ends: the watch lets go.
c = boot(assemble("never_ends", DRIVERS["never_ends"])); g = Game(c, 1); c.length = 10 ** 9
c.device_load_kept = c.device_load
c.device_load = lambda a, n: 5 if a == 0xA05F810C else c.device_load_kept(a, n)
while not c.ubc["bbra"]: c.step()
while c.ubc["bbra"] and c.now < 20_000_000: c.step()
r = counts(c); need(r["flood"] == 1 and c.ubc["bbra"] == 0, "flood guard"); results.append({"case": "a loop that never ends", "stops": r["stops"]}); print("ok   a loop that never ends: the watch lets go after", r["stops"], "stops")

# The debug unit in use.
c = boot(assemble("polling", DRIVERS["polling"])); g = Game(c, 3); c.ubc["bbra"] = 0x14
try:
    while True: c.step()
except StopIteration: pass
r = counts(c); need(r["in_use"] == 1 and r["stops"] == 0 and c.ubc["bbra"] == 0x14, "unit in use"); results.append({"case": "the debug unit already in use"}); print("ok   the debug unit already in use: left alone")

# The page, both ways in, and the way out.
def screen(c, path):
    rows = [b"P6 640 480 255\n"]
    for p in c.frame: rows.append(bytes(((p >> 11) * 8, (p >> 5 & 63) * 4, (p & 31) * 8)))
    Path(path).write_bytes(b"".join(rows))
def leave(title, rom):
    global deepest
    c = boot(assemble("polling", DRIVERS["polling"])); g = Game(c, 12)
    def done(cpu):
        cpu.page_open = True; cpu.frame = [0] * (640 * 480); cpu.seconds += 125
        # the largest values the rows can hold
        keep = SYM["_watch"] - 0xAC000000
        if not rom: cpu.r[4] = 1; cpu.pc = cpu.w32(0x8C0000E0)
        else: cpu.pc = 0xA0000000
    c.native[DONE] = done; reached = []
    c.native[0xA0000000] = lambda cpu: reached.append(1)
    lines = []; first = SYM["_retail_display_line"]
    while not reached and c.now < 60_000_000:
        if c.pc == 0xA0000000 and c.ubc["bbrb"] == 0 : break
        if c.pc == first:
            a = (c.r[4] & 0x1FFFFFFF) - 0x0C000000; lines.append((c.w32(SYM["_row"]), c.ram[a:c.ram.index(0, a)].decode()))
        if c.pc == SYM["_retail_display_pause"] and "PHOTO" in lines[-1][1]: screen(c, OUT / ("page-rom.ppm" if rom else "page.ppm"))
        c.step()
    need(not c.bad, f"page stores {sorted(set(map(hex, c.bad)))[:5]}")
    need(c.pc == 0xA0000000 and c.ubc["bbra"] == c.ubc["bbrb"] == 0, title + ": not at the ROM")
    need(lines[-1][1] == "LEFT BY WATCH" and max(y for y, _ in lines) <= 444 and max(len(t) for _, t in lines) <= 49, title + ": rows")
    need(len({y for y, _ in lines}) == len(lines), title + ": two lines in one row")
    free = 0
    while c.w32(SYM["__watch_stack_bottom"] + 4 * free) == 0xA5C35A3C: free += 1
    deepest = max(deepest, 0x300 - 4 * free)
    results.append({"case": title, "rows": [t for _, t in lines]}); print("ok  ", title); return lines
leave("the page after A+B+X+Y+Start", False)
rows = leave("the page when the game goes to the ROM by itself", True)
print("\n".join(f"{y:4} {t}" for y, t in rows))

# The launch stage's installer, from the linked stage.
STAGE = symbols(OUT / "stage.elf")
def segments(elf):
    d = Path(elf).read_bytes(); off = struct.unpack_from("<I", d, 28)[0]; size, n = struct.unpack_from("<2H", d, 42)
    for i in range(n):
        kind, o, va, _, fs, ms = struct.unpack_from("<6I", d, off + i * size)
        if kind == 1: yield va, d[o:o + fs], ms
def install(title, routine, marks, lowest=0x8C003B80, scia=False):
    c = Console(); c.page_open = True; c.frame = None; c.watching = None
    for va, data, ms in segments(OUT / "stage.elf"):
        o = (va & 0x1FFFFFFF) - 0x0C000000; c.ram[o:o + ms] = data + bytes(ms - len(data))
    rom = bytearray((i * 37 ^ i >> 8) & 255 for i in range(0x4000))
    if marks: rom[0x7C0:0x7C4] = struct.pack("<I", 0x42414B99); rom[0x7CE] = 0x30
    c.ram[0x1000:0x4000] = rom[0x1000:0x4000]
    for a, v in ((0x1000, 1), (0x1004, 2), (0x1008, 3), (0x10F0, 1), (0x10F4, 2), (0x10F8, 3)): c.p32(0x8C000000 + a, v)
    for a, v in ((0xB0, 0x8C003C00), (0xB4, lowest), (0xB8, 0x8C003D00), (0xBC, NEXT_GD), (0xC0, 0x8C006924), (0xE0, NEXT_MENU)): c.p32(0x8C000000 + a, v)
    before = bytes(c.ram)
    c.rom_load = lambda p, n: int.from_bytes(rom[p:p + n], "little")
    game = bytearray(4096)
    if routine: game[0xA4:0xB0] = struct.pack("<3I", 0xA0001000, 0x8C001000, 0xC00)
    c.ram[0x10000:0x11000] = game; before = before[:0x10000] + bytes(game) + before[0x11000:]
    c.p32(STAGE["_exec_bytes"], 4096); c.p32(STAGE["_boot_crc"], 0xCAFEF00D)
    c.p32(STAGE["_resident_blob"], STAGE["__retail_resident_scia_blob_start" if scia else "__retail_resident_sci_blob_start"])
    for i in range(14): c.p32(STAGE["_display"] + 4 * i, 0x100 + i)
    c.pc = STAGE["_lean_watch_install"] | 0x20000000; c.r[15] = 0x8CFFF000; c.pr = 0x8CFFFFF0; lines = []
    while c.pc != 0x8CFFFFF0:
        if c.pc & 0xDFFFFFFF == STAGE["_retail_display_line"]:
            a = (c.r[4] & 0x1FFFFFFF) - 0x0C000000; lines.append(c.ram[a:c.ram.index(0, a)].decode())
        c.step()
    low = {i for i in range(0, 0x10000, 4) if c.ram[i:i + 4] != before[i:i + 4]}
    used = lowest >= SYM["__watch_end"] - 0x20000000 and not (routine and marks) and not scia
    need((lines[-1] == "WATCH INSTALLED") == used, title + str(lines))
    if not used: need(not low, title + ": nothing is written")
    else:
        need(all(i in (0xBC, 0xE0) or 0x100C <= i < 0x10F0 or 0x10FC <= i < lowest - 0x8C000000 for i in low), title + ": written outside the dead area")
        need(c.ram[0x2000:0x2000 + len(IMAGE)] == IMAGE and c.w32(0x8C0000BC) == SYM["_watch_gd_entry"] and c.w32(0x8C0000E0) == SYM["_watch_menu_entry"], title)
        L = SYM["_watch_launch"]; want = boot(b"")
        need([c.w32(L + 4 * i) for i in range(7)] == [NEXT_GD, NEXT_MENU, 0xCAFEF00D, 6, lowest, c.w32(L + 20), routine << 4 | marks], title + ": launch facts")
        need(c.w32(L + 28) == want.w32(L + 28) and c.w32(L + 32) == 0x100, title + ": code sum")
    results.append({"case": title, "lines": lines}); print("ok  ", title)
install("launch stage: installs the watch", 0, 0)
install("launch stage: marks without the routine", 0, 1)
install("launch stage: the routine without the marks", 1, 0)
install("launch stage: the copy would fire, nothing installed", 1, 1)
install("launch stage: no room, nothing installed", 0, 0, 0x8C003000)
install("launch stage: the resident that uses DBR itself, nothing installed", 0, 0, scia=True)

ROOT = Path(__file__).resolve().parents[2]
subprocess.run(["cc", "-std=gnu11", "-Wall", "-Werror", "-I" + str(ROOT / "include"), "-I" + str(ROOT / ".deps/fatfs/source"),
                str(Path(__file__).with_name("check_launcher.c")), "-o", str(OUT / "check_launcher")], check=True)
print(subprocess.run([str(OUT / "check_launcher"), str(ROOT / "resources/distribution/apps/games/retail-physical.kui"),
                      str(OUT / "retail-physical.kui")], check=True, capture_output=True, text=True).stdout.strip())

(OUT / "check.json").write_text(json.dumps({"stack_bytes_used": deepest, "stack_bytes": 0x300, "cases": results}, indent=1) + "\n")
print("handler stack used", deepest, "of", 0x300)
