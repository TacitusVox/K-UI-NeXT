#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fix A1, check 8 (docs/cdda-disc-check-a1-spec.md 6): the worker's exit witnesses, linked.

kui_vmu_native_passive_arm() cannot be run whole on tests/sh4_mini.py here:
before prepare_installed_hooks() it proves the heap lease, the SDK image and
its coherence slot, and builds the virtual card, which needs a game's memory
in place. prepare_installed_hooks() is inlined into it, so it cannot be called
alone either. This runs the linked exit loop itself, as each worker links it:
from the instruction that loads the exits record's address to the loop's exit
branch target, with the linked prepare_hook_entry(), ram(), patch encoder and
hook_word() it calls, on sh4_mini, for a family 7 and a family 4 record at a
word-aligned and a halfword-aligned entry, from a witness table holding five
earlier words (the submit, release, initializer, slot and completion words).

It compares the new worker's table with the base worker's (40a75f064390, the
accepted table) for the same record: the new table must equal the base's with
exactly the dropped windows' words removed (entries[1], and entries[0] in the
early pair), and no new word may lie in a dropped window.

usage: check8.py BASE/native-worker.elf NEW/native-worker.elf
"""
import re
import subprocess
import sys

sys.path.insert(0, sys.argv[3] if len(sys.argv) > 3 else "tests")
from sh4_mini import Machine, Fault  # noqa: E402

NM = "sh4-linux-gnu-nm"
OBJDUMP = "sh4-linux-gnu-objdump"
EARLY = {7, 8, 10, 11, 14}


def loop_bounds(elf):
    dis = subprocess.run([OBJDUMP, "-d", elf], check=True, capture_output=True, text=True).stdout.splitlines()
    for k, line in enumerate(dis):
        if re.search(r"mov\.l\s+\S+ <_kui_vmu_native_passive_arm\+0x[0-9a-f]+>,r13\s+! ac10f", line) and \
                re.search(r"mov\.w\s+.*,r2\s+! 9b$", dis[k + 1]):
            head = int(line.split(":")[0], 16)
            for j in range(k + 1, k + 8):
                m = re.search(r"\sbt\s+([0-9a-f]+) <", dis[j])
                if m:
                    return head, int(m.group(1), 16), dis[k:j + 1]
    raise SystemExit(f"{elf}: exit loop not found")


def run(elf, family, entries):
    sym = {}
    for line in subprocess.run([NM, elf], check=True, capture_output=True, text=True).stdout.splitlines():
        p = line.split()
        if len(p) == 3:
            sym[p[2]] = int(p[0], 16)
    head, out, _ = loop_bounds(elf)
    m = Machine()
    m.load_elf(elf)
    m.map(0x8C700000, bytes(0x10000))  # stack
    m.map(0x8C010000, bytes(0x1000))   # the game's exit routines (never read by the loop)
    exits = None
    # The loop loads the exits record's address first; take it from the code.
    word = m.read_code(head)
    assert word >> 12 == 0xD and (word >> 8 & 15) == 13, hex(word)
    exits = m.read(((head + 4) & ~3) + 4 * (word & 255), 4)
    assert exits == sym["_config"] + 0x8BC, (hex(exits), hex(sym["_config"]))
    low_terminal = 0x8C004A20
    m.write(exits + 4, low_terminal, 4)          # config.low_terminal
    m.write(exits + 20, family, 4)               # config.exits.family
    m.write(exits + 32, len(entries), 4)         # config.exits.count
    for i, e in enumerate(entries):
        m.write(exits + 36 + 4 * i, e, 4)        # config.exits.entries[i]
    count = sym["_hook_witness_count"]
    table = sym["_hook_witness"]
    m.write(count, 5, 4)
    for i in range(5):
        m.write(table + 12 * i, 0xA0001000 + 4 * i, 4)
        m.write(table + 12 * i + 4, 0x11110000 + i, 4)
        m.write(table + 12 * i + 8, 0xFFFFFFFF, 4)
    m.r = [0] * 16
    m.r[11] = 0                                  # i
    m.r[8] = exits + 36                          # &entries[0]
    m.r[10] = sym["_prepare_hook_entry"]
    m.r[15] = 0x8C70F000
    m.pr = Machine.RETURN
    m.pc = head
    steps = 0
    while m.pc != out:
        m.step()
        steps += 1
        if steps > 200000:
            raise Fault("step limit")
    n = m.read(count, 4)
    rows = [tuple(m.read(table + 12 * i + 4 * k, 4) for k in range(3)) for i in range(n)]
    return rows, steps


def main():
    base, new = sys.argv[1], sys.argv[2]
    for name, elf in (("base", base), ("new", new)):
        head, out, lines = loop_bounds(elf)
        print(f"{name} {elf}: loop {head:#x} to {out:#x}")
    total = 0
    for family in (7, 4):
        for half in (0, 2):
            e0 = 0x8C010100 + half
            entries = [e0, e0 + (8 if family in EARLY else 12)]
            windows = [(e0, 8 if family in EARLY else 12), (entries[1], 12)]
            b, bs = run(base, family, entries)
            a, ns = run(new, family, entries)
            dropped = [1] + ([0] if family in EARLY else [])
            kept = [i for i in range(len(entries)) if i not in dropped]

            def inside(w, i):
                """Whether the witness row w masks a byte of window i."""
                return bool(w[2] & window_mask(w[0], windows[i]))
            # The five earlier words, then each entry's words in order. A row
            # belongs to the window whose bytes its mask covers (at a halfword
            # entry one word holds the end of one window and the start of the next,
            # as two rows).
            assert b[:5] == a[:5], "earlier words changed"
            base_rest = b[5:]
            expect = [w for w in base_rest if any(inside(w, k) for k in kept)]
            ok_kept = all(any(inside(w, k) for w in a[5:]) for k in kept)
            none_dropped = all(not inside(w, i) for w in a[5:] for i in dropped)
            per_entry = {k: [w for w in base_rest if inside(w, k)] for k in kept}
            new_kept = {k: [w for w in a[5:] if inside(w, k)] for k in kept}
            same_kept = per_entry == new_kept
            ok = ok_kept and none_dropped and same_kept and expect == a[5:]
            total += 1 if ok else 0
            print(f"family {family} entry at {e0:#x}: base {len(b) - 5} exit words ({bs} steps), new {len(a) - 5} "
                  f"({ns} steps); dropped entries {dropped}, kept {kept}; kept words equal to base: {same_kept}; "
                  f"no new word masks a dropped byte: {none_dropped}: {'PASS' if ok else 'FAIL'}")
            for w in a[5:]:
                print(f"    new  {w[0]:08x} value {w[1]:08x} mask {w[2]:08x}")
            for w in base_rest:
                print(f"    base {w[0]:08x} value {w[1]:08x} mask {w[2]:08x}")
    print(f"check 8 (linked loop on sh4_mini): {total} of 4 configurations pass")
    sys.exit(0 if total == 4 else 1)


def window_mask(addr, window):
    """The bits of the word at addr that lie inside the window."""
    lo, size = window[0] & 0x1FFFFFFF, window[1]
    p = addr & 0x1FFFFFFF
    mask = 0
    for b in range(4):
        if lo <= p + b < lo + size:
            mask |= 0xFF << 8 * b
    return mask


if __name__ == "__main__":
    main()
