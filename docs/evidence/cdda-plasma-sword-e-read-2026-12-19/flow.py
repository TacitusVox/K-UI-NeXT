# SPDX-License-Identifier: GPL-3.0-only
# A small control-flow walker over one SH-4 program (little endian, loaded at
# 8C010000), for host reading only. walk(img, entry, stop=None) follows every
# branch inside a function from ENTRY (BT/BF/BT.S/BF.S/BRA within 0x1000
# bytes), up to RTS, and returns its calls: JSR/JMP through a register last
# loaded from a PC-relative literal (with that literal's value), BSR and
# BSRF, a BRA that leaves (a tail call), and JSR/JMP through a register it
# cannot name ("computed"). It also returns the SR writes (LDC Rn,SR) and the
# literal words it loads. STOP (an address) ends a path there, not included.
# Prints nothing; the callers print addresses and counts only.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, lit_addr, branch_target

def walk(img, entry, stop=None, span=0x1000):
    H = img.h16; W = img.h32
    seen = set(); calls = []; srw = []; lits = []; todo = [(entry, {})]
    pool = set()
    while todo:
        pc, regs = todo.pop()
        regs = dict(regs)
        while True:
            if pc == stop or pc in seen or H(pc) is None: break
            seen.add(pc)
            op = H(pc); top = op >> 12; n = (op >> 8) & 15
            nxt = pc + 2
            def slot():
                # the delay slot: recorded as seen; a literal load there names its register
                q = pc + 2; o = H(q)
                seen.add(q)
                if o is not None and o >> 12 == 0xd:
                    regs[(o >> 8) & 15] = W(lit_addr(q, o)); lits.append((q, W(lit_addr(q, o))))
                elif o is not None and o >> 12 == 0x9:
                    pool.add(lit_addr(q, o))
            if top == 0xd:
                la = lit_addr(pc, op); regs[n] = W(la); lits.append((pc, W(la))); pool.update((la, la + 2))
            elif top == 0x9:
                pool.add(lit_addr(pc, op)); regs.pop(n, None)
            elif top == 0xe or top == 0x6 or top == 0x7 or top == 0x3 or top == 0x5 or (top == 0x0 and (op & 15) in (0xc, 0xd, 0xe, 0x2, 0xa)):
                regs.pop(n, None)
            if (op & 0xf0ff) == 0x400e:
                srw.append(pc)
            if (op & 0xf0ff) in (0x400b, 0x402b):  # jsr / jmp
                t = regs.get(n)
                calls.append((pc, 'jmp' if (op & 0xf0ff) == 0x402b else 'jsr', t))
                slot()
                if (op & 0xf0ff) == 0x402b: break
                regs = {k: v for k, v in regs.items() if k >= 8}
                pc += 4; continue
            if (op & 0xf0ff) == 0x0003:  # bsrf
                calls.append((pc, 'bsrf', None)); slot(); pc += 4; continue
            if (op & 0xf0ff) == 0x0023:  # braf
                calls.append((pc, 'braf', None)); slot(); break
            if top == 0xb:
                calls.append((pc, 'bsr', branch_target(img, pc))); slot()
                regs = {k: v for k, v in regs.items() if k >= 8}
                pc += 4; continue
            if top == 0xa:
                t = branch_target(img, pc); slot()
                if abs(t - entry) > span or t < entry - 0x40:
                    calls.append((pc, 'bra-out', t)); break
                pc = t; continue
            if top == 0x8 and n in (9, 0xb, 0xd, 0xf):
                t = branch_target(img, pc)
                if n in (0xd, 0xf):
                    slot(); todo.append((t, regs)); pc += 4; continue
                todo.append((t, regs)); pc += 2; continue
            if op == 0x000b:  # rts
                slot(); break
            if op == 0x002b:  # rte
                slot(); break
            pc = nxt
    return calls, srw, lits, seen

def closure(img, roots, depth, stops=None):
    """Every function reached from ROOTS within DEPTH calls: {entry: (depth, parent)},
    the calls it could not name, and every instruction address walked (a BRA
    inside 0x1000 bytes is walked as part of its function, so a tail branch
    into another routine shows up here and not as an entry)."""
    stops = stops or {}
    out = {}; todo = [(r, 0, None) for r in roots]; computed = []; walked = set()
    while todo:
        f, d, par = todo.pop(0)
        if f is None or f in out or not img.inside(f, 2): continue
        out[f] = (d, par)
        if d >= depth: continue
        calls, _, _, seen = walk(img, f, stops.get(f)); walked |= seen
        for site, kind, t in calls:
            if t is None: computed.append((f, site, kind)); continue
            todo.append((t, d + 1, f))
    return out, computed, walked
