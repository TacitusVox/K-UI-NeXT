# SPDX-License-Identifier: GPL-3.0-only
"""Static call graph and stack depth of a Dreamcast program (SH-4).

Usage: python3 -I stack_graph.py 1ST_READ.BIN OUTDIR [ROOT ...]

For every function reached from the roots (default: the entry 8C010000)
it follows the code, tracks the stack pointer's offset from the
function's entry, and records each call with the offset at the call.
Direct targets come from bsr, and from jsr/jmp/bsrf/braf whose register
holds a constant loaded from a PC-relative literal (or mova). Switch
tables (mova + mov.w/mov.b @(r0,Rm) + braf/jmp) are followed. Calls and
jumps through registers that hold no known constant are recorded as
indirect, with the stack offset at the call.

Writes addresses, offsets and counts only; never game bytes."""
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, decode, canon  # noqa: E402

RUNAWAY = -0x100000


def signed(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v


class Func:
    def __init__(self, entry):
        self.entry = entry
        self.min_off = 0
        self.calls = []        # (pc, off, target)
        self.tails = []        # (pc, off, target)
        self.icalls = []       # (pc, off, reg, how)
        self.ijumps = []       # (pc, off, reg)
        self.spev = []         # (pc, kind, value)
        self.bad = []          # pc
        self.rts = set()       # offsets at rts
        self.rte = []          # pc
        self.trapa = []        # pc
        self.mismatch = []     # pc
        self.switches = []     # (pc, table, entries, bounded)
        self.runaway = False
        self.fpush = 0         # FPU pushes through r15 (4 bytes each when SZ=0)
        self.body = set()


class Analyzer:
    def __init__(self, img):
        self.img = img
        self.cache = {}
        self.known = set()

    def ins(self, pc):
        pc = canon(pc)
        if pc not in self.cache:
            self.cache[pc] = decode(self.img, pc)
        return self.cache[pc]

    # ---------------------------------------------------------------- values
    def apply(self, i, off, regs):
        """Execute one non-branch instruction on the abstract state.
        Returns (off, regs, event) where event is None, ('unknown',) or
        ('set', value) for a write to r15 the tracker cannot follow."""
        ev = None
        if i.sp is not None:
            k = i.sp[0]
            if k == "delta":
                off += i.sp[1]
            elif k in ("add", "sub"):
                v = (("s", off) if i.sp[1] == 15 else regs.get(i.sp[1]))
                if v is not None and v[0] == "c":
                    off = off + signed(v[1]) if k == "add" else off - signed(v[1])
                else:
                    ev = ("unknown", "%s r%d" % (k, i.sp[1]))
            elif k == "mov":
                v = regs.get(i.sp[1])
                if v is not None and v[0] == "s":
                    off = v[1]
                elif v is not None and v[0] == "c":
                    ev = ("set", v[1])
                else:
                    ev = ("unknown", "mov r%d" % i.sp[1])
            elif k == "set":
                ev = ("set", i.sp[1])
            else:
                ev = ("unknown", "other")
        if i.writes or i.const or i.copy or i.arith:
            regs = dict(regs)
            for r in i.writes:
                regs.pop(r, None)
            if i.const is not None:
                regs[i.const[0]] = ("c", i.const[1] & 0xFFFFFFFF)
            if i.copy is not None:
                n, m = i.copy
                v = ("s", off) if m == 15 else regs.get(m)
                if v is None:
                    regs.pop(n, None)
                else:
                    regs[n] = v
            if i.arith is not None:
                a = i.arith
                if a[0] == "add":
                    v = regs.get(a[1])
                    if v is not None:
                        regs[a[1]] = (v[0], (v[1] + a[2]) & 0xFFFFFFFF if v[0] == "c" else v[1] + a[2])
                elif a[0] in ("addr", "subr"):
                    n, m = a[1], a[2]
                    vn = regs.get(n)
                    vm = ("s", off) if m == 15 else regs.get(m)
                    res = None
                    if vn is not None and vm is not None:
                        if a[0] == "addr":
                            if vn[0] == "c" and vm[0] == "c":
                                res = ("c", (vn[1] + vm[1]) & 0xFFFFFFFF)
                            elif vn[0] == "s" and vm[0] == "c":
                                res = ("s", vn[1] + signed(vm[1]))
                            elif vn[0] == "c" and vm[0] == "s":
                                res = ("s", vm[1] + signed(vn[1]))
                        else:
                            if vn[0] == "c" and vm[0] == "c":
                                res = ("c", (vn[1] - vm[1]) & 0xFFFFFFFF)
                            elif vn[0] == "s" and vm[0] == "c":
                                res = ("s", vn[1] - signed(vm[1]))
                    if res is None:
                        regs.pop(n, None)
                    else:
                        regs[n] = res
                elif a[0] == "shl":
                    v = regs.get(a[1])
                    if v is not None and v[0] == "c":
                        regs[a[1]] = ("c", (v[1] << a[2]) & 0xFFFFFFFF)
                    else:
                        regs.pop(a[1], None)
                else:
                    regs.pop(a[1], None)
                    regs.pop(a[2], None)
        return off, regs, ev

    # --------------------------------------------------------------- switches
    def switch_targets(self, pc, kind):
        """Resolve a GCC switch: mova T,r0 ... mov.[bw] @(r0,Rm),Rn ... braf/jmp.
        Returns (table, [targets], bounded) or None."""
        mova = load = None
        add_r0 = False
        unsigned = False
        for back in range(1, 14):
            q = pc - 2 * back
            i = self.ins(q)
            if i is None:
                return None
            op = i.op
            if i.kind != "n":
                break
            if (op & 0xF00F) in (0x000C, 0x000D) and load is None:
                load = (q, 1 if (op & 0xF) == 0xC else 2)
            elif (op & 0xF0FF) in (0x600C, 0x600D):
                unsigned = True
            elif (op & 0xF0FF) == 0x300C and load is None:
                add_r0 = True
            elif op >> 8 == 0xC7:
                mova = q
                break
        if mova is None or load is None:
            return None
        table = canon(((mova & ~3) + 4 + (self.ins(mova).op & 0xFF) * 4) & 0xFFFFFFFF)
        size = load[1]
        # bound: cmp/hi Rb,Ri or cmp/hs with Rb = mov #imm, before the mova
        bound = None
        for back in range(1, 24):
            q = mova - 2 * back
            i = self.ins(q)
            if i is None:
                break
            op = i.op
            if (op & 0xF00F) in (0x3006, 0x3002):   # cmp/hi Rm,Rn ; cmp/hs Rm,Rn
                rb = (op >> 4) & 15
                for back2 in range(1, 12):
                    j = self.ins(q - 2 * back2)
                    if j is None:
                        break
                    if j.const is not None and j.const[0] == rb:
                        c = j.const[1]
                        bound = c + 1 if (op & 0xF) == 6 else c
                        break
                    if rb in j.writes:
                        break
                break
            if (op & 0xFF00) == 0x8800:             # cmp/eq #imm,r0 is not a bound
                continue
        if base_is_table := (kind == "jmp"):
            if not add_r0:
                return None
            base = table
        else:
            base = canon(pc + 4) + (table if add_r0 else 0)
        targets = []
        limit = bound if bound is not None else 512
        for k in range(limit):
            a = table + k * size
            if size == 2:
                v = self.img.h16(a)
                if v is None:
                    break
                e = v if unsigned else (v - 65536 if v & 0x8000 else v)
            else:
                v = self.img.data[canon(a) - self.img.base] if self.img.inside(a, 1) else None
                if v is None:
                    break
                e = v if unsigned else (v - 256 if v & 0x80 else v)
            t = canon(base + e) if kind != "jmp" else canon(base + e)
            if t & 1 or not self.img.inside(t):
                if bound is None:
                    break
                return None
            if bound is None and table <= t < table + 2 * size * (k + 1):
                break
            targets.append(t)
        return table, targets, bound is not None

    # -------------------------------------------------------------- function
    def analyze(self, entry):
        f = Func(entry)
        st = {entry: (0, ())}
        work = collections.deque([entry])
        seen_tables = set()

        def merge(npc, noff, nregs):
            npc = canon(npc)
            items = tuple(sorted(nregs.items()))
            if npc not in st:
                st[npc] = (noff, items)
                work.append(npc)
                return
            ooff, oitems = st[npc]
            od = dict(oitems)
            moff = min(ooff, noff)
            mitems = tuple(sorted((k, v) for k, v in od.items() if nregs.get(k) == v))
            if ooff != noff:
                f.mismatch.append(npc)
            if moff < RUNAWAY:
                f.runaway = True
                return
            if (moff, mitems) != (ooff, oitems):
                st[npc] = (moff, mitems)
                work.append(npc)

        def after_call(regs):
            return {k: v for k, v in regs.items() if k >= 8}

        while work:
            pc = work.popleft()
            off, items = st[pc]
            regs = dict(items)
            f.body.add(pc)
            f.min_off = min(f.min_off, off)
            i = self.ins(pc)
            if i is None or i.kind == "bad":
                f.bad.append(pc)
                continue
            if not i.delay:
                if i.kind in ("bt", "bf"):
                    merge(i.target, off, regs)
                    merge(pc + 2, off, regs)
                    continue
                if i.kind == "trapa":
                    f.trapa.append(pc)
                    merge(pc + 2, off, regs)
                    continue
                noff, nregs, ev = self.apply(i, off, regs)
                if i.fpush > 0:
                    f.fpush += 1
                if ev is not None:
                    f.spev.append((pc,) + ev)
                    continue
                f.min_off = min(f.min_off, noff)
                merge(pc + 2, noff, nregs)
                continue
            # delayed branch: the register target is read before the slot runs
            rv = regs.get(i.reg) if i.reg is not None else None
            if i.reg == 15:
                rv = ("s", off)
            d = self.ins(pc + 2)
            if d is None or d.kind != "n":
                f.bad.append(pc + 2)
                continue
            f.body.add(pc + 2)
            noff, nregs, ev = self.apply(d, off, regs)
            if d.fpush > 0:
                f.fpush += 1
            if ev is not None:
                f.spev.append((pc + 2,) + ev)
                continue
            f.min_off = min(f.min_off, noff)
            k = i.kind
            if k in ("bts", "bfs"):
                merge(i.target, noff, nregs)
                merge(pc + 4, noff, nregs)
            elif k == "rts":
                f.rts.add(noff)
            elif k == "rte":
                f.rte.append(pc)
            elif k in ("bsr", "jsr", "bsrf"):
                if k == "bsr":
                    t = i.target
                elif rv is not None and rv[0] == "c":
                    t = canon(rv[1]) if k == "jsr" else canon(pc + 4 + rv[1])
                else:
                    t = None
                if t is not None and self.img.inside(t):
                    f.calls.append((pc, noff, t))
                elif t is not None:
                    f.icalls.append((pc, noff, i.reg, "outside:%08x" % t))
                else:
                    f.icalls.append((pc, noff, i.reg, "register"))
                merge(pc + 4, noff, after_call(nregs))
            elif k in ("bra", "jmp", "braf"):
                if k == "bra":
                    t = i.target
                elif rv is not None and rv[0] == "c":
                    t = canon(rv[1]) if k == "jmp" else canon(pc + 4 + rv[1])
                else:
                    t = None
                if t is not None:
                    if t in self.known and t != entry:
                        f.tails.append((pc, noff, t))
                    elif self.img.inside(t):
                        merge(t, noff, nregs)
                    else:
                        f.tails.append((pc, noff, t))
                    continue
                sw = self.switch_targets(pc, k)
                if sw is None or not sw[1]:
                    f.ijumps.append((pc, noff, i.reg))
                    continue
                if (pc, sw[0]) not in seen_tables:
                    seen_tables.add((pc, sw[0]))
                    f.switches.append((pc, sw[0], len(sw[1]), sw[2]))
                for t in sw[1]:
                    merge(t, noff, nregs)
        return f


def scc(nodes, edges):
    """Tarjan, iterative. Returns list of components."""
    index = {}
    low = {}
    on = set()
    stack = []
    out = []
    counter = [0]
    for root in nodes:
        if root in index:
            continue
        it = [(root, iter(edges.get(root, ())))]
        index[root] = low[root] = counter[0]
        counter[0] += 1
        stack.append(root)
        on.add(root)
        while it:
            v, children = it[-1]
            advanced = False
            for w in children:
                if w not in index:
                    index[w] = low[w] = counter[0]
                    counter[0] += 1
                    stack.append(w)
                    on.add(w)
                    it.append((w, iter(edges.get(w, ()))))
                    advanced = True
                    break
                elif w in on:
                    low[v] = min(low[v], index[w])
            if advanced:
                continue
            it.pop()
            if it:
                low[it[-1][0]] = min(low[it[-1][0]], low[v])
            if low[v] == index[v]:
                comp = []
                while True:
                    w = stack.pop()
                    on.discard(w)
                    comp.append(w)
                    if w == v:
                        break
                out.append(comp)
    return out


def explore(an, roots):
    funcs = {}
    work = list(roots)
    while work:
        e = work.pop()
        if e in funcs:
            continue
        f = an.analyze(e)
        funcs[e] = f
        for _, _, t in f.calls + f.tails:
            if t not in funcs and an.img.inside(t):
                work.append(t)
    return funcs


def main():
    img = Image(sys.argv[1])
    outdir = sys.argv[2]
    roots = [int(a, 16) for a in sys.argv[3:]] or [0x8C010000]
    an = Analyzer(img)
    # pass 1: every jump treated as local; collect call targets
    funcs = explore(an, roots)
    for _ in range(3):
        known = set(roots)
        for f in funcs.values():
            known.update(t for _, _, t in f.calls)
        if known == an.known:
            break
        an.known = known
        funcs = explore(an, roots)
    os.makedirs(outdir, exist_ok=True)
    rec = {}
    for e, f in sorted(funcs.items()):
        rec["%08x" % e] = {
            "min_off": f.min_off,
            "calls": [["%08x" % p, o, "%08x" % t] for p, o, t in f.calls],
            "tails": [["%08x" % p, o, "%08x" % t] for p, o, t in f.tails],
            "icalls": [["%08x" % p, o, r, h] for p, o, r, h in f.icalls],
            "ijumps": [["%08x" % p, o, r] for p, o, r in f.ijumps],
            "spev": [["%08x" % x[0]] + [str(y) for y in x[1:]] for x in f.spev],
            "bad": ["%08x" % p for p in f.bad],
            "rts": sorted(f.rts),
            "rte": ["%08x" % p for p in f.rte],
            "trapa": ["%08x" % p for p in f.trapa],
            "mismatch": len(f.mismatch),
            "switches": [["%08x" % p, "%08x" % t, n, b] for p, t, n, b in f.switches],
            "runaway": f.runaway,
            "fpush": f.fpush,
            "body": len(f.body),
            "lo": "%08x" % min(f.body) if f.body else None,
            "hi": "%08x" % max(f.body) if f.body else None,
        }
    with open(os.path.join(outdir, "graph.json"), "w") as fh:
        json.dump(rec, fh, indent=0, sort_keys=True)
    print("functions", len(funcs))


if __name__ == "__main__":
    main()
