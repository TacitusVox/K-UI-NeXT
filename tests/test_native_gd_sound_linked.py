#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-sound-memory-read-spec.md section 6, the linked pins: the CD
music reader's sound-memory read in the linked resident, worker and stage,
against the same recipe built without it.

usage: test_native_gd_sound_linked.py BASE_BUILD NEW_BUILD [--json OUT]

BASE_BUILD is the recipe without TOY_GD_SOUND_READ (9d30e9155a1e's), NEW_BUILD
with it. Both hold resident-sci.elf, native-worker.elf, native-worker.reloc,
stage.elf and the compiler's call-graph reports. Needs sh-elf-objdump and
sh-elf-nm on PATH. Linked bytes only; none of this is a console result.

Pins:
- resident: every function both builds name once is the same code, linked
  addresses carried, except guest(), the GD dispatch (the two counters, 4.6),
  the async dispatch (the rebase's two literals, 4.1 (b)) and write_out
  (4.1 (c));
- guest(): the new branch passes 0x40 + align to ops.map with ops.context
  and returns its result, or 0 for any other caller; its RAM path is the
  base's code under a one-to-one register renaming, with the same literals;
- the rebase literals are 1FFFFFFF and 80000000 where the base has 00FFFFFF
  and 8C000000;
- write_out passes its source argument as the map's first argument and
  copies the source onto what the map returned (the resident memcpy, which
  only loads and stores: no cache-line allocation);
- the sound map: frame-free; RAM and other calls jump to the resident's
  native_background_map with R4 to R7 as they came; sound writes and
  validation go to the worker's own functions; the stop stub is MOV R4,R8 /
  MOV R5,R9 / JMP the resident's low failure, and the write never changes
  R5 before it;
- KSM1 sits at the trace table +84 with the map's entry relocated, and the
  two fixed low addresses are not relocated;
- the stage's bind checks KSM1, reads region + 0x324 through P2 against the
  resident map, writes the entry, purges the line and reads it back through
  P2, once, after the worker's relocation and before its arm;
- the indirect calls of the resident (the only ops.map callers are guest()
  and write_out);
- the private GD stack: the existing 352-byte bound with the sound map as
  the node that guest() and write_out call.
"""
import argparse
import bisect
import collections
import json
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

REGION_MAP = 0x324
TABLE_OFFSET = 84
MAGIC = 0x314D534B


def operands(text):
    """An instruction's operands, split at commas outside parentheses."""
    out, depth, current = [], 0, ""
    for c in text:
        if c == "," and not depth:
            out.append(current.strip())
            current = ""
            continue
        depth += c == "("
        depth -= c == ")"
        current += c
    if current.strip():
        out.append(current.strip())
    return out


def require(condition, message):
    if not condition:
        raise SystemExit("FAIL: " + message)


def nm(elf):
    out = collections.defaultdict(list)
    for line in subprocess.run(["sh-elf-nm", "-S", str(elf)], capture_output=True, text=True, check=True).stdout.splitlines():
        p = line.split()
        if len(p) in (3, 4):
            out[p[-1]].append((int(p[0], 16), int(p[1], 16) if len(p) == 4 else 0, p[-2]))
    return out


def symbol(table, name):
    require(len(table.get(name, [])) == 1, "symbol not named once: " + name)
    return table[name][0][0]


class Image:
    def __init__(self, elf):
        self.elf = Path(elf)
        self.data = self.elf.read_bytes()
        out = subprocess.run(["sh-elf-objdump", "-h", str(elf)], capture_output=True, text=True, check=True).stdout
        self.sections = []
        for m in re.finditer(r"^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\n\s+([^\n]*)", out, re.M):
            if "ALLOC" in m.group(5) and "CONTENTS" in m.group(5):
                self.sections.append((int(m.group(3), 16), int(m.group(2), 16), int(m.group(4), 16)))
        self.symbols = nm(elf)

    def read(self, address, count):
        for vma, size, offset in self.sections:
            if vma <= address < vma + size:
                count = min(count, vma + size - address)
                return self.data[offset + address - vma:offset + address - vma + count]
        raise KeyError(hex(address))

    def word(self, address):
        return struct.unpack("<I", self.read(address, 4))[0]

    def function(self, name):
        entries = self.symbols.get(name, [])
        require(len(entries) == 1, "function not named once: " + name)
        return entries[0][0], entries[0][1]

    def disassemble(self, name):
        start, size = self.function(name)
        out = subprocess.run(["sh-elf-objdump", "-d", "--no-show-raw-insn", "--start-address=0x%x" % start,
                              "--stop-address=0x%x" % (start + size), str(self.elf)],
                             capture_output=True, text=True, check=True).stdout
        rows = []
        for line in out.splitlines():
            m = re.match(r"^\s*([0-9a-f]+):\t(\S+)\s*(.*)$", line)
            if m:
                rows.append((int(m.group(1), 16), m.group(2), m.group(3).split("!")[0].strip(), line))
        # Leave out the literal pool, which objdump also decodes.
        pool = set()
        for r in rows:
            m = re.match(r"([0-9a-f]+) <", r[2])
            if r[1] in ("mov.l", "mov.w") and m:
                pool.update((int(m.group(1), 16), int(m.group(1), 16) + 2) if r[1] == "mov.l" else (int(m.group(1), 16),))
        return [r for r in rows if r[0] not in pool and not r[1].startswith(".")]


def literal(image, row):
    """The value a PC-relative MOV.L/MOV.W loads."""
    m = re.match(r"([0-9a-f]+) <", row[2])
    require(m and row[1] in ("mov.l", "mov.w"), "not a literal load: " + row[3])
    address = int(m.group(1), 16)
    return image.word(address) if row[1] == "mov.l" else struct.unpack("<h", image.read(address, 2))[0] & 0xFFFFFFFF


def same_code(old, new, lo, hi):
    """Every function both name once: by halfword, accepting a differing word
    that is a linked address carried by the nearest common symbol, or a
    BRA/BSR whose target is carried. Returns {name: None | list of offsets}."""
    pairs = sorted((old.symbols[k][0][0], new.symbols[k][0][0]) for k in old.symbols
                   if len(old.symbols[k]) == 1 and len(new.symbols.get(k, [])) == 1 and lo <= old.symbols[k][0][0] < hi)
    keys = [p[0] for p in pairs]

    def carried(w):
        i = bisect.bisect_right(keys, w) - 1
        return None if i < 0 else pairs[i][1] + (w - pairs[i][0])

    def target(h, pc):
        d = h & 0xFFF
        return pc + 4 + 2 * (d - 0x1000 if d & 0x800 else d)

    result = {}
    names = sorted(k for k in old.symbols if len(old.symbols[k]) == 1 and len(new.symbols.get(k, [])) == 1
                   and old.symbols[k][0][1] and old.symbols[k][0][2] in "tT" and lo <= old.symbols[k][0][0] < hi)
    for name in names:
        (oa, on, _), (na, nn, _) = old.symbols[name][0], new.symbols[name][0]
        if on != nn:
            result[name] = "size %d -> %d" % (on, nn)
            continue
        a, b = old.read(oa, on), new.read(na, nn)
        n = min(len(a), len(b))
        other, j = [], 0
        while j < n:
            if a[j:j + 2] == b[j:j + 2]:
                j += 2
                continue
            if (oa + j) % 4 == 0 and j + 4 <= n:
                wa, wb = struct.unpack_from("<I", a, j)[0], struct.unpack_from("<I", b, j)[0]
                if lo <= wa < hi and carried(wa) == wb:
                    j += 4
                    continue
            ha, hb = struct.unpack_from("<H", a, j)[0], struct.unpack_from("<H", b, j)[0]
            if ha >> 12 == hb >> 12 and ha >> 12 in (0xA, 0xB) and carried(target(ha, oa + j)) == target(hb, na + j):
                j += 2
                continue
            other.append(j)
            j += 2
        result[name] = None if not other else other
    return result


def resident_pins(base, new, report):
    lo, hi = 0x8C004000, 0x8C008000
    compared = same_code(base, new, lo, hi)
    changed = sorted(k for k, v in compared.items() if v is not None)
    report["resident_functions_compared"] = len(compared)
    report["resident_functions_changed"] = changed
    require(changed == ["_guest", "_kui_retail_gd_dispatch", "_kui_retail_resident_dispatch", "_write_out"],
            "resident functions changed beyond the four: %r" % changed)

    # The rebase: two literal words of the async dispatch, nothing else.
    offsets = compared["_kui_retail_resident_dispatch"]
    oa, na = base.function("_kui_retail_resident_dispatch")[0], new.function("_kui_retail_resident_dispatch")[0]
    words = sorted({o & ~3 for o in offsets})
    require(len(words) == 2, "rebase: expected two differing literal words, got %r" % offsets)
    values = [(base.word(oa + w), new.word(na + w)) for w in words]
    report["rebase_literals"] = ["%08X -> %08X" % v for v in values]
    require(sorted(values) == sorted([(0x00FFFFFF, 0x1FFFFFFF), (0x8C000000, 0x80000000)]),
            "rebase literals: %r" % values)
    # Each is loaded by the start's MOV.L and used by AND then OR on one register.
    rows = new.disassemble("_kui_retail_resident_dispatch")
    loads = [i for i, r in enumerate(rows) if r[1] == "mov.l" and "<" in r[2] and
             int(r[2].split()[0], 16) in (na + w for w in words)]
    require(len(loads) == 2, "rebase literals loaded %d times" % len(loads))
    first, second = rows[loads[0]], rows[loads[1]]
    r1, r2 = first[2].split(",")[-1], second[2].split(",")[-1]
    tail = rows[loads[0]:loads[1] + 4]
    ands = [r for r in tail if r[1] == "and" and r[2].startswith(r1 + ",")]
    ors = [r for r in tail if r[1] == "or" and r[2].startswith(r2 + ",")]
    require(literal(new, first) == 0x1FFFFFFF and literal(new, second) == 0x80000000 and ands and ors and
            ands[0][2].split(",")[1] == ors[0][2].split(",")[1], "rebase: AND 1FFFFFFF then OR 80000000 on one value")

    # guest(): the new branch, and the RAM path.
    g = new.disassemble("_guest")
    text = [(r[1], r[2]) for r in g]
    branch = [("cmp/eq", "#2,r0"), ("bf.s", None), ("add", "#64,r7"), ("mov.l", "@(4,r4),r0"),
              ("jmp", "@r0"), ("mov.l", "@r4,r4")]
    at = next((i for i in range(len(text)) if text[i] == branch[0]), None)
    require(at is not None and all(text[at + k][0] == m and (o is None or text[at + k][1] == o)
                                   for k, (m, o) in enumerate(branch)), "guest: the sound branch's six instructions")
    refused = int(text[at + 1][1].split()[0], 16)
    ret = next(i for i, r in enumerate(g) if r[0] == refused)
    require(text[ret] == ("rts", "") and text[ret + 1] == ("mov", "#0,r0"), "guest: the branch's other way returns 0")
    # The writing argument reaches R0 from the caller's stack slot (5th argument).
    require(("mov.l", "@r15,r0") in text[:at], "guest: R0 is the 5th argument (writing)")
    # The three RAM areas branch past it.
    ram = [i for i, r in enumerate(text[:at]) if r[0] == "bt.s"]
    require(len(ram) == 2, "guest: two RAM-area branches")
    ram_target = {int(text[i][1].split()[0], 16) for i in ram}
    require(len(ram_target) == 1, "guest: the RAM branches meet")
    ram_new = next(i for i, r in enumerate(g) if r[0] in ram_target)
    b = base.disassemble("_guest")
    btext = [(r[1], r[2]) for r in b]
    bram = next(i for i, r in enumerate(btext) if r == ("tst", "r6,r6"))
    require(text[ram_new] == ("tst", "r6,r6"), "guest: RAM path starts at TST R6,R6")
    old_path, new_path = b[bram:], g[ram_new:]
    # Compare instruction by instruction up to the function's RTS pair.
    def body(rows):
        out = []
        for r in rows:
            out.append(r)
            if r[1] == "rts":
                out.append(rows[rows.index(r) + 1])
                break
        return out
    ob, nbody = body(old_path), body(new_path)
    require(len(ob) == len(nbody), "guest: RAM path length %d vs %d" % (len(ob), len(nbody)))
    rename = {}
    # The final RTS / MOV #0,R0 (the refusal's return value) is compared as is.
    require([(r[1], r[2]) for r in ob[-2:]] == [(r[1], r[2]) for r in nbody[-2:]] == [("rts", ""), ("mov", "#0,r0")],
            "guest RAM path: the refusal returns 0")
    for o, n in zip(ob[:-2], nbody[:-2]):
        require(o[1] == n[1], "guest RAM path: %s vs %s" % (o[3], n[3]))
        if "<" in o[2]:
            require(o[1] in ("mov.l", "mov.w", "bt", "bf", "bt.s", "bf.s", "bra"), "guest RAM path operand: " + o[3])
            if o[1].startswith("mov"):
                require(literal(base, o) == literal(new, n), "guest RAM path literal: %s vs %s" % (o[3], n[3]))
                ro, rn = o[2].split(",")[-1], n[2].split(",")[-1]
                require(rename.setdefault(ro, rn) == rn, "guest RAM path renaming: " + n[3])
            else:
                require(int(o[2].split()[0], 16) - b[bram][0] == int(n[2].split()[0], 16) - g[ram_new][0],
                        "guest RAM path branch: %s vs %s" % (o[3], n[3]))
            continue
        tokens_o, tokens_n = re.split(r"(r\d+)", o[2]), re.split(r"(r\d+)", n[2])
        require(len(tokens_o) == len(tokens_n), "guest RAM path: %s vs %s" % (o[3], n[3]))
        for x, y in zip(tokens_o, tokens_n):
            if re.fullmatch(r"r\d+", x):
                require(re.fullmatch(r"r\d+", y) and rename.setdefault(x, y) == y, "guest RAM path renaming: " + n[3])
            else:
                require(x == y, "guest RAM path: %s vs %s" % (o[3], n[3]))
    fixed = {k: v for k, v in rename.items() if k in ("r4", "r5", "r6", "r7", "r15")}
    require(all(k == v for k, v in fixed.items()), "guest RAM path renames an argument register: %r" % rename)
    # Register allocation differs, so the values each computes are compared:
    # every refusal's condition and the map call's target and arguments.
    def writing_register(rows, end):
        loads = [r for r in rows[:end] if r[1] == "mov.l" and r[2].startswith("@r15,")]
        require(len(loads) == 1, "guest: one load of the 5th argument")
        return loads[0][2].split(",")[1]
    old_meaning = ram_semantics(base, ob, writing_register(b, bram))
    new_meaning = ram_semantics(new, nbody, writing_register(g, ram_new))
    require(old_meaning == new_meaning, "guest RAM path computes differently:\n%r\n%r" % (old_meaning, new_meaning))
    report["guest_ram_path"] = {"instructions": len(nbody), "renaming": {k: v for k, v in rename.items() if k != v},
                                "meaning": new_meaning}

    # write_out: the map gets the source; memcpy(out, source, count).
    report["write_out"] = {"base": write_out_flow(base), "new": write_out_flow(new)}
    require(report["write_out"]["base"]["map_r4"] == "load @r(ops)" and report["write_out"]["new"]["map_r4"] == "arg r6",
            "write_out: the map's first argument %r" % report["write_out"])
    for key in ("base", "new"):
        flow = report["write_out"][key]
        require(flow["map_r5"] == "arg r5 + destination" and flow["map_r6"] == "arg r7" and flow["map_r7"] == "const 1" and
                flow["memcpy"] == ["map result", "arg r6", "arg r7"], "write_out flow %s: %r" % (key, flow))

    # memcpy: loads and stores only; same code as the base's.
    require(compared["_memcpy"] is None, "resident memcpy changed")
    ops = {r[1] for r in new.disassemble("_memcpy") if not r[1].startswith(".")}
    allowed = {"mov", "or", "tst", "bt.s", "bt", "bf", "bf.s", "add", "dt", "rts", "nop", "mov.l", "mov.b",
               "shlr2", "bra"}
    require(ops <= allowed, "memcpy uses %r" % sorted(ops - allowed))
    report["memcpy"] = "loads then stores (%s); a self-copy writes each byte back unchanged" % ", ".join(sorted(ops))

    # The indirect calls of the resident, with the register's load.
    # The base's indirect calls and guest()'s one more (ops.map with the
    # sound access); write_out's call stays, its first argument changed.
    old_calls, new_calls = indirect_calls(base), indirect_calls(new)
    report["resident_indirect_calls"] = new_calls
    def shape(calls):
        return collections.Counter((c["function"], re.sub(r"r\d+", "r", c["instruction"]),
                                    re.sub(r"r\d+", "r", c["load"]) if not c["load"].startswith("literal")
                                    else re.sub(r"literal [0-9a-f]+ ", "literal ", c["load"])) for c in calls)
    added = shape(new_calls) - shape(old_calls)
    removed = shape(old_calls) - shape(new_calls)
    require(not removed and added == collections.Counter({("_guest", "jmp @r", "mov.l @(4,r),r"): 1}),
            "resident indirect calls changed: +%r -%r" % (added, removed))
    maps = [c for c in new_calls if c["function"] in ("_guest", "_write_out")]
    require(len(maps) == 3 and all(c["load"].startswith("mov.l @(4,") for c in maps),
            "ops.map calls in guest() and write_out: %r" % maps)


def ram_semantics(image, rows, writing):
    """guest()'s RAM path, symbolically: the condition of each branch to the
    refusal and the final jump's target and R4 to R7."""
    regs = {"r4": "s", "r5": "address", "r6": "bytes", "r7": "align", writing: "writing", "r15": "sp"}
    t = None
    out = []
    refusal = rows[-2][0]
    i = 0

    def apply(r):
        nonlocal t
        op, parts = r[1], operands(r[2])
        if op == "mov" and parts[0].startswith("#"):
            regs[parts[1]] = parts[0][1:]
        elif op == "mov":
            regs[parts[1]] = regs.get(parts[0])
        elif op == "mov.l" and "<" in parts[0]:
            regs[parts[1]] = "%x" % literal(image, r)
        elif op == "mov.l":
            m = re.fullmatch(r"@\((\d+),(r\d+)\)|@(r\d+)", parts[0])
            require(m, "guest RAM path load: " + r[3])
            regs[parts[1]] = "[%s+%s]" % (regs.get(m.group(2) or m.group(3)), m.group(1) or 0)
        elif op in ("and", "or", "sub", "add") and not parts[0].startswith("#"):
            regs[parts[1]] = "(%s %s %s)" % (regs.get(parts[1]), op, regs.get(parts[0]))
        elif op == "add":
            regs[parts[1]] = "(%s add %s)" % (regs.get(parts[1]), parts[0][1:])
        elif op == "tst":
            t = "(%s & %s) == 0" % (regs.get(parts[0]), regs.get(parts[1]))
        elif op in ("cmp/hi", "cmp/hs", "cmp/eq"):
            t = "%s %s %s" % (regs.get(parts[1]), op, regs.get(parts[0]))
        elif op == "nop":
            pass
        else:
            require(False, "guest RAM path instruction: " + r[3])

    while i < len(rows) - 2:
        r = rows[i]
        op = r[1]
        if op in ("bt", "bf", "bt.s", "bf.s"):
            target = int(r[2].split()[0], 16)
            require(target == refusal, "guest RAM path branches elsewhere: " + r[3])
            out.append(("refuse when", t if op.startswith("bt") else "not " + t))
            if op.endswith(".s"):
                apply(rows[i + 1])
                i += 1
            i += 1
            continue
        if op == "jmp":
            apply(rows[i + 1])
            out.append(("jump", regs.get(r[2][1:]), regs.get("r4"), regs.get("r5"), regs.get("r6"), regs.get("r7")))
            break
        apply(r)
        i += 1
    return out


def write_out_flow(image):
    """Symbolic run of write_out to its map call and its memcpy tail."""
    rows = image.disassemble("_write_out")
    regs = {r: "arg " + r for r in ("r4", "r5", "r6", "r7")}
    stack, sp = {}, 0
    ops_regs = set()
    out = {}
    i = 0

    def mem(text):
        m = re.fullmatch(r"@\((\d+),r15\)", text) or re.fullmatch(r"@r15()", text)
        return None if not m else sp + int(m.group(1) or 0)

    while i < len(rows):
        address, op, args, line = rows[i]
        parts = operands(args)
        if op == "jsr":
            slot = rows[i + 1]
            step(slot, regs, stack, ops_regs, image, lambda t: mem(t), sp)
            out.update(map_r4=regs.get("r4"), map_r5=regs.get("r5"), map_r6=regs.get("r6"), map_r7=regs.get("r7"))
            regs = {"r0": "map result"}
            i += 2
            continue
        if op == "bra" and "_memcpy" in line:
            slot = rows[i + 1]
            step(slot, regs, stack, ops_regs, image, lambda t: mem(t), sp)
            out["memcpy"] = [regs.get("r4"), regs.get("r5"), regs.get("r6")]
            break
        if op == "mov.l" and len(parts) == 2 and parts[1] == "@-r15":
            sp -= 4
            stack[sp] = regs.get(parts[0])
        elif op == "sts.l":
            sp -= 4
        elif op == "add" and parts[1] == "r15":
            sp += int(parts[0][1:])
        elif op == "lds.l" or (op == "mov.l" and parts[0] == "@r15+"):
            sp += 4
        elif op.startswith("b"):
            pass  # write_out's other way: the failure store
        else:
            sp = step(rows[i], regs, stack, ops_regs, image, lambda t: mem(t), sp)
        i += 1
    return out


def step(row, regs, stack, ops_regs, image, mem, sp):
    address, op, args, line = row
    parts = operands(args)
    if op == "mov" and len(parts) == 2:
        if parts[0].startswith("#"):
            regs[parts[1]] = "const " + parts[0][1:]
        else:
            regs[parts[1]] = regs.get(parts[0])
    elif op in ("mov.l", "mov.w") and len(parts) == 2:
        src, dst = parts
        if "<" in src or re.match(r"[0-9a-f]+ <", src):
            regs[dst] = "literal %x" % literal(image, row)
        elif mem(dst) is not None:
            stack[mem(dst)] = regs.get(src)
        elif mem(src) is not None:
            regs[dst] = stack.get(mem(src))
        elif re.fullmatch(r"@r\d+", src) and src[1:] in ops_regs:
            regs[dst] = "load @r(ops)"
        elif re.fullmatch(r"@\(4,r\d+\)", src) and src[4:-1] in ops_regs:
            regs[dst] = "map pointer"
        elif re.fullmatch(r"@\(56,r\d+\)", src):
            regs[dst] = "destination"
        else:
            regs[dst] = None
    elif op == "add" and len(parts) == 2:
        a, d = regs.get(parts[0]), regs.get(parts[1])
        if parts[0] == "r3" and a == "literal 320":
            ops_regs.add(parts[1])
            regs[parts[1]] = "ops"
        elif d == "arg r5" and a == "destination" or a == "arg r5" and d == "destination":
            regs[parts[1]] = "arg r5 + destination"
        else:
            regs[parts[1]] = None
    elif op in ("tst", "cmp/eq", "nop"):
        pass
    elif parts:
        regs[parts[-1]] = None
    return sp


def indirect_calls(image):
    calls = []
    lo, hi = 0x8C004000, 0x8C008000
    for name, entries in sorted(image.symbols.items()):
        if len(entries) != 1 or not entries[0][1] or entries[0][2] not in "tT" or not lo <= entries[0][0] < hi:
            continue
        rows = image.disassemble(name)
        for i, r in enumerate(rows):
            if r[1] in ("jsr", "jmp") and re.fullmatch(r"@r\d+", r[2]):
                reg = r[2][1:]
                load = next((rows[j] for j in range(i - 1, max(-1, i - 16), -1)
                             if rows[j][2].split(",")[-1].strip() == reg and not rows[j][1].startswith("b")), None)
                text = "%s %s" % (load[1], load[2]) if load else "?"
                if load and "<" in load[2]:
                    value = literal(image, load)
                    owner = [k for k, v in image.symbols.items() if len(v) == 1 and v[0][0] == value and k.startswith("_")]
                    text = "literal %08x %s" % (value, owner[0] if owner else "")
                calls.append({"function": name, "at": "%08x" % r[0], "instruction": r[1] + " " + r[2], "load": text})
    return calls


def worker_pins(resident, worker, reloc_path, report):
    resident_map = symbol(resident.symbols, "_native_background_map")
    low_failure = symbol(resident.symbols, "_kui_vmu_observe_low_failure")
    sound_write = symbol(worker.symbols, "_sound_write")
    sound_validate = symbol(worker.symbols, "_sound_validate")
    stub = symbol(worker.symbols, "_kui_native_gd_sound_stop")
    entry = symbol(worker.symbols, "_kui_native_gd_sound_map")
    rows = worker.disassemble("_kui_native_gd_sound_map")
    # Frame-free: no PR save, no R15 write, no call.
    for r in rows:
        if r[1].startswith("."):
            continue
        require(r[1] not in ("sts.l", "jsr", "bsr", "rts") and "r15" not in r[2], "sound map touches its frame: " + r[3])
    exits = explore(worker, rows)
    report["sound_map_exits"] = [{"target": "%08x" % t, "r4": a[0], "r5": a[1], "r6": a[2], "r7": a[3]} for t, a in sorted(exits)]
    want = {(resident_map, ("r4", "r5", "r6", "r7")), (sound_write, ("r4", "r5", "r6", None)),
            (sound_validate, ("r5", "r6", "r7", None))}
    got = set()
    for target, args in exits:
        got.add((target, args if target == resident_map else args[:3] + (None,)))
    require(got == want, "sound map exits %r, want %r" % (sorted(got), sorted(want)))
    report["sound_map"] = "frame-free; chain to %08x (native_background_map) with R4..R7 unchanged" % resident_map

    s = [(r[1], r[2]) for r in worker.disassemble("_kui_native_gd_sound_stop")]
    stub_rows = worker.disassemble("_kui_native_gd_sound_stop")
    require(s[:4] == [("mov", "r4,r8"), ("mov.l", s[1][1]), ("jmp", "@r0"), ("mov", "r5,r9")] and
            s[1][1].endswith(",r0") and literal(worker, stub_rows[1]) == low_failure,
            "stop stub: MOV R4,R8 / MOV.L low failure,R0 / JMP @R0 / MOV R5,R9")
    w = worker.disassemble("_sound_write")
    require(not any(r[2].split(",")[-1].strip() == "r5" and not r[1].startswith(("b", "cmp", "tst", "."))
                    for r in w), "sound_write writes R5 (the address the stop reports)")
    calls = [i for i, r in enumerate(w) if r[1] == "jsr"]
    require(len(calls) == 1, "sound_write: one call (the stop)")
    load = next(w[j] for j in range(calls[0] - 1, -1, -1) if w[j][2].endswith("," + w[calls[0]][2][1:]))
    require(literal(worker, load) == stub, "sound_write's call is the stop")
    pushes = [r for r in w if (r[1] == "mov.l" and r[2].endswith(",@-r15")) or r[1] == "sts.l"]
    report["stop"] = {"stub": "%08x" % stub, "low_failure": "%08x" % low_failure,
                      "pr_on_page": "%08x (sound_write+0x%x, linked)" % (w[calls[0]][0] + 4, w[calls[0]][0] + 4 - sound_write),
                      "sound_write_frame": 4 * len(pushes),
                      "r8_cell": "0x534D0000 | reason", "r9_cell": "the address"}
    require(4 * len(pushes) == 16, "sound_write frame %d" % (4 * len(pushes)))
    stops = sorted(literal(worker, r) for r in w if r[1] == "mov.l" and "<" in r[2] and r[2].endswith(",r4"))
    require(stops == [0x534D0001, 0x534D0002, 0x534D0003], "stop markers %r" % stops)

    table = symbol(worker.symbols, "_kui_vmu_native_trace_exports")
    exports = symbol(worker.symbols, "_kui_native_gd_sound_exports")
    require(exports == table + TABLE_OFFSET, "KSM1 at trace table +%d" % (exports - table))
    words = [worker.word(exports + 4 * i) for i in range(3)]
    require(words == [MAGIC, 1, entry], "KSM1 words %r" % words)
    blob = reloc_path.read_bytes()
    count = struct.unpack_from("<I", blob, 28)[0]
    records = [struct.unpack_from("<II", blob, 72 + 8 * i) for i in range(count)]
    offsets = {o for o, _ in records}
    values = {v for _, v in records}
    link_base, span = struct.unpack_from("<I", blob, 24)[0] & 0x1FFFFFFF, struct.unpack_from("<I", blob, 20)[0]
    image_base = 0x80000000 | link_base
    require((exports + 8 - image_base) in offsets, "KSM1's entry is not relocated")
    require(resident_map not in values and low_failure not in values, "a fixed low address is relocated")
    for name in ("_kui_native_gd_sound_map", "_kui_native_gd_sound_stop"):
        for r in worker.disassemble(name):
            if r[1] == "mov.l" and "<" in r[2]:
                at = int(r[2].split()[0], 16)
                value = worker.word(at)
                relocated = (at - image_base) in offsets
                require(relocated == (link_base <= (value & 0x1FFFFFFF) <= link_base + span),
                        "%s literal %08x at %08x relocation %s" % (name, value, at, relocated))
    report["ksm1"] = {"table": "%08x" % table, "descriptor": "%08x" % exports, "entry": "%08x" % entry,
                      "entry_relocated": True, "fixed_low_addresses_relocated": False, "relocations": count}


def explore(image, rows):
    """Every way through the frame-free dispatcher: (jump target, the entry
    register each of R4..R7 holds)."""
    index = {r[0]: i for i, r in enumerate(rows)}
    exits = set()

    def run(i, regs, depth=0):
        require(depth < 64, "dispatcher path too long")
        while i < len(rows):
            r = rows[i]
            op, parts = r[1], operands(r[2])
            if op in ("bt", "bf", "bt.s", "bf.s", "bra"):
                target = index[int(parts[0].split()[0], 16)]
                regs2 = dict(regs)
                if op.endswith(".s") or op == "bra":
                    apply(rows[i + 1], regs2)
                    if op != "bra":
                        apply(rows[i + 1], regs)
                    nxt = i + 2
                else:
                    nxt = i + 1
                run(target, regs2, depth + 1)
                if op == "bra":
                    return
                i = nxt
                continue
            if op == "jmp":
                apply(rows[i + 1], regs)
                exits.add((regs[parts[0][1:]], tuple(regs.get(x) for x in ("r4", "r5", "r6", "r7"))))
                return
            apply(r, regs)
            i += 1

    def apply(r, regs):
        op, parts = r[1], operands(r[2])
        if op == "mov" and not parts[0].startswith("#"):
            regs[parts[1]] = regs.get(parts[0])
        elif op == "mov.l" and "<" in parts[0]:
            regs[parts[1]] = literal(image, r)
        elif op in ("cmp/gt", "cmp/eq", "cmp/hi", "tst", "nop") or op.startswith("."):
            pass
        elif parts:
            regs[parts[-1]] = None

    run(0, {r: r for r in ("r4", "r5", "r6", "r7")})
    return exits


def stage_pins(resident, worker, stage, report):
    rows = stage.disassemble("_native_gd_sound_bind")
    lits = {i: literal(stage, r) for i, r in enumerate(rows) if r[1] in ("mov.l", "mov.w") and "<" in r[2]}
    resident_map = symbol(resident.symbols, "_native_background_map")
    from_header = re.search(r"#define KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET UINT32_C\((0x[0-9a-f]+)\)",
                            (ROOT / "include/kui/vmu_native_background.h").read_text())
    values = set(lits.values())
    slot = [v for v in values if (v - REGION_MAP) in (0x11880, 0x12880, 0x12400, 0x1C400, 0x20400)]
    require(len(slot) == 1, "bind: one region+0x324 offset literal, got %r" % sorted("%x" % v for v in values))
    require(MAGIC in values and resident_map in values and 0x20000000 in values and 0x1FFFFFFF in values and
            0x80000000 in values, "bind literals %r" % sorted("%x" % v for v in values))
    seq = [(r[1], r[2]) for r in rows]
    p2 = [i for i, (op, a) in enumerate(seq) if op == "mov.l" and re.fullmatch(r"@r\d+,r\d+", a)]
    store = [i for i, (op, a) in enumerate(seq) if op == "mov.l" and re.fullmatch(r"r\d+,@r\d+", a) and not a.endswith("@r15")]
    purge = [i for i, (op, a) in enumerate(seq) if op == "ocbp"]
    require(len(store) == 1 and len(purge) == 1 and store[0] < purge[0], "bind: one store, then one purge")
    before = [i for i in p2 if i < store[0]]
    after = [i for i in p2 if i > purge[0]]
    require(before and after, "bind: a P2 read before the store and after the purge")
    require(any(op == "cmp/eq" for op, _ in seq[after[-1]:after[-1] + 4]), "bind: the read back is compared")
    calls = [r for r in stage.disassemble("_native_passive_run") if r[1] == "mov.l" and "<" in r[2]]
    order = [literal(stage, r) for r in calls]
    names = {symbol(stage.symbols, n): n for n in ("_kui_vmu_native_relocate", "_native_restart_bind",
                                                   "_native_gd_sound_bind", "_kui_vmu_native_worker_call")}
    seen = [names[v] for v in order if v in names]
    require(seen.count("_native_gd_sound_bind") == 1, "bind called %d times" % seen.count("_native_gd_sound_bind"))
    k = seen.index("_native_gd_sound_bind")
    require("_kui_vmu_native_relocate" in seen[:k] and "_native_restart_bind" in seen[:k] and
            "_kui_vmu_native_worker_call" in seen[k:], "bind order %r" % seen)
    report["stage_bind"] = {"slot_offset_from_payload": "0x%x" % slot[0], "region_offset": "0x%x" % (slot[0] - REGION_MAP),
                            "header_first_region_offset": from_header.group(1) if from_header else None,
                            "checks_resident_map": "%08x" % resident_map, "order": seen,
                            "bytes": stage.function("_native_gd_sound_bind")[1]}


def stack_pins(base_dir, new_dir, report):
    """The ordinary low (private GD) stack, as tools/check_native_session_controls.py
    bounds it: the resident's LTO call graph, the read-ahead gateways'
    20-byte switches, the inert timeline leaf, the linked library helper, and
    80 bytes of guard and margin within 352. In the new build guest() and
    write_out call the sound map, whose chain is native_background_map and
    whose stop stub jumps to the low failure."""
    import check_retail_stack as graph
    import check_vmu_native_background as background
    out = {}
    for label, directory in (("base", base_dir), ("new", new_dir)):
        image = Image(directory / "resident-sci.elf")
        worker = Image(directory / "native-worker.elf")
        bottom = symbol(image.symbols, "__retail_hook_stack_bottom")
        top = symbol(image.symbols, "__retail_hook_stack")
        reports = sorted(directory.glob("resident-sci.elf*.ltrans*.ci"))
        require(reports, "missing resident call graph in " + str(directory))
        frames, calls = graph.load(reports, qualified=True)
        start, size = worker.function("_kui_native_loader_timeline_visit")
        require(worker.read(start, size) == bytes.fromhex("0b000900"), "timeline callback is not RTS/NOP")
        frames["kui_native_loader_timeline_visit"] = 0
        calls["kui_native_loader_timeline_visit"] = []
        callbacks = dict(background.CALLBACKS)
        if label == "new":
            sound = directory / "native/src/loader/native_gd_sound.ci"
            sound_frames, sound_calls = graph.load([sound], qualified=True)
            require(sound_frames.get("kui_native_gd_sound_map") == 0, "sound map frame %r" % sound_frames)
            frames.update(sound_frames)
            calls.update(sound_calls)
            callbacks[("guest", "retail_gd.c")] = ("kui_native_gd_sound_map",)
            callbacks[("write_out", "retail_async.c")] = ("kui_native_gd_sound_map",)
            callbacks[("kui_native_gd_sound_map", "native_gd_sound.c")] = ("native_background_map",)
            # The asm stop stub saves nothing and jumps (not calls) to the
            # low failure, whose own frame and calls count from here.
            require("kui_native_gd_sound_stop" not in frames, "stop stub has a C frame")
            failure = [n for n in frames if graph.base(n) == "kui_vmu_observe_low_failure"]
            require(len(failure) == 1, "low failure node")
            frames["kui_native_gd_sound_stop"] = 0
            calls["kui_native_gd_sound_stop"] = [(failure[0], "jmp")]
        saved = background.CALLBACKS
        background.CALLBACKS = callbacks
        try:
            roots = {"kui_retail_resident_dispatch": 0, "kui_retail_async_irq": 44, "kui_retail_menu_return": 0,
                     "kui_retail_sdk_sci_dispatch": 0}
            paths, cbs, escapes = background.stack_paths(
                frames, calls, roots, {("deliver", "retail_async.c"): 20, ("native_readahead_visit", "retail_async.c"): 20})
        finally:
            background.CALLBACKS = saved
        helper_address, helper_bytes = image.function("___udivsi3")
        library = background.library_cfg(background.rows(background.disassemble(directory / "resident-sci.elf")),
                                         helper_address, helper_bytes)
        worst = max(item["bytes"] for item in paths.values())
        total = worst + library["stack_bytes"] + 32 + 16 + 32
        sound_paths = {k: v for k, v in paths.items() if any("sound" in p for p in v["path"])}
        out[label] = {"stack_bytes": top - bottom, "worst_path_bytes": worst,
                      "library_stack_bytes": library["stack_bytes"], "total_with_80_guard_and_margin": total,
                      "paths": {k: {"bytes": v["bytes"], "path": v["path"]} for k, v in paths.items()},
                      "callbacks": [str(c) for c in cbs], "escapes": [list(e) for e in escapes]}
        require(top - bottom == 352, "private GD stack is not 352 bytes")
        require(total <= top - bottom, "%s: stack needs %d of %d" % (label, total, top - bottom))
        if label == "new":
            require(any("kui_native_gd_sound_map" in str(c) for c in cbs), "sound map not walked as a callback")
            out[label]["paths_through_sound_map"] = sorted(sound_paths)
    report["stack"] = out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("base", type=Path)
    parser.add_argument("new", type=Path)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    report = {}
    base_resident, new_resident = Image(args.base / "resident-sci.elf"), Image(args.new / "resident-sci.elf")
    resident_pins(base_resident, new_resident, report)
    worker = Image(args.new / "native-worker.elf")
    worker_pins(new_resident, worker, args.new / "native-worker.reloc", report)
    stage_pins(new_resident, worker, Image(args.new / "stage.elf"), report)
    stack_pins(args.base, args.new, report)
    text = json.dumps(report, indent=1, sort_keys=True)
    if args.json:
        args.json.write_text(text + "\n")
    print(text)
    print("PASS: linked pins")
    return 0


if __name__ == "__main__":
    sys.exit(main())
