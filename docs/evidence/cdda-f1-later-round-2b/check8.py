#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds round 2b, check 8 (docs/cdda-f1-later-round-2b-spec.md 5):
the handler, linked. On the built workers (BASE: A1's recipe, the base
reader's worker; NEW: the round's reader's), the heap restart handler from
kui_native_heap_restart_entry to its end, disassembled and normalized
(addresses, PC-relative displacements and branch targets named by label):
  - NEW is BASE with exactly two insertions: the test (mov.l @(40,r1),r2;
    tst r2,r2; bf) after the block's load and mov r9,r4, before the TAIL32
    path; and the DIRECT32 path after the last instruction of BASE (3.5);
  - the TAIL32 path's jsr and every other instruction are BASE's;
  - the DIRECT32 path's jsr is followed by kui_native_heap_restart_direct_
    return, whose instruction is bra kui_native_heap_restart_return;
  - kui_native_heap_restart_block is 48 bytes, inside the worker's .data or
    .bss; and the header's block size under the switch is 48 (a host
    compile of include/kui/native_heap_restart.h).
usage: check8.py BASE/native-worker.elf NEW/native-worker.elf REPO
"""
import difflib
import re
import subprocess
import sys
import tempfile
from pathlib import Path

OBJDUMP, NM, READELF = "sh4-linux-gnu-objdump", "sh4-linux-gnu-nm", "sh4-linux-gnu-readelf"


def symbols(elf):
    out = {}
    for line in subprocess.run([NM, "-S", elf], check=True, capture_output=True, text=True).stdout.splitlines():
        p = line.split()
        if len(p) == 4:
            out[p[3]] = (int(p[0], 16), int(p[1], 16))
        elif len(p) == 3:
            out[p[2]] = (int(p[0], 16), None)
    return out


def handler(elf):
    """The handler's code (up to its literal pool) as normalized rows: PC-relative
    loads by the word they load (a symbol's name where the word is one),
    branches inside the handler by the target's index in the code, others by
    symbol."""
    sym = symbols(elf)
    by_addr = {v[0]: k for k, v in sym.items()}
    entry, size = sym["_kui_native_heap_restart_entry"]
    dis = subprocess.run([OBJDUMP, "-d", elf, "--start-address=%#x" % entry, "--stop-address=%#x" % (entry + size)],
                         check=True, capture_output=True, text=True).stdout.splitlines()
    raw = []
    for line in dis:
        m = re.match(r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} ){2}\s*([^!]*)(?:!\s*([0-9a-f]+))?", line)
        if m:
            raw.append((int(m.group(1), 16), re.sub(r"\s+", " ", m.group(2).strip()), m.group(3)))
    pool = min((int(re.search(r"mov\.[lw] ([0-9a-f]{8}) ", t).group(1), 16) for _, t, _ in raw
                if re.match(r"mov\.[lw] [0-9a-f]{8} ", t)), default=entry + size)
    code = [r for r in raw if r[0] < pool]
    index = {a: i for i, (a, _, _) in enumerate(code)}
    rows = []
    for at, text, value in code:
        m = re.match(r"(mov\.[lw]) [0-9a-f]{8} <[^>]*>,(r\d+)$", text)
        if m:
            v = int(value, 16)
            text = "%s =%s,%s" % (m.group(1), by_addr.get(v, "%#x" % v), m.group(2))
        else:
            m = re.match(r"(\S+) ([0-9a-f]{8}) <[^>]*>$", text)
            if m:
                t = int(m.group(2), 16)
                text = "%s %s" % (m.group(1), "@%d" % index[t] if t in index else by_addr.get(t, "%#x" % t))
        rows.append((at, text))
    return sym, entry, size, rows


def main():
    base, new, repo = sys.argv[1], sys.argv[2], Path(sys.argv[3])
    bs, be, bz, b = handler(base)
    ns, ne, nz, n = handler(new)
    print("base %s: entry %#x, %d bytes, %d instructions" % (base, be, bz, len(b)))
    print("new  %s: entry %#x, %d bytes, %d instructions" % (new, ne, nz, len(n)))
    bt, nt = [t for _, t in b], [t for _, t in n]
    # Branch targets inside the handler are compared through the alignment:
    # first align with the targets blanked, then name each target by the
    # base index it aligns to.
    blank = lambda rows: [re.sub(r"@\d+$", "@", t) for t in rows]
    sm = difflib.SequenceMatcher(a=blank(bt), b=blank(nt), autojunk=False)
    to_base = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            for k in range(i2 - i1):
                to_base[j1 + k] = i1 + k
    nt = [re.sub(r"@(\d+)$", lambda m: "@%s" % (("b%d" % to_base[int(m.group(1))]) if int(m.group(1)) in to_base
                                               else "new%d" % int(m.group(1))), t) for t in nt]
    bt = [re.sub(r"@(\d+)$", r"@b\1", t) for t in bt]
    ops = [o for o in difflib.SequenceMatcher(a=bt, b=nt, autojunk=False).get_opcodes() if o[0] != "equal"]
    ok = True
    print("differences (base -> new):")
    for tag, i1, i2, j1, j2 in ops:
        print("  %s base[%d:%d] new[%d:%d]" % (tag, i1, i2, j1, j2))
        for t in nt[j1:j2]:
            print("      + " + t)
        for t in bt[i1:i2]:
            print("      - " + t)
    test = ["mov.l @(40,r1),r2", "tst r2,r2"]
    ins = [o for o in ops if o[0] == "insert"]
    if len(ops) != 2 or len(ins) != 2:
        ok = False; print("FAIL: not exactly two insertions")
    else:
        (_, i1, _, j1, j2), (_, k1, _, l1, l2) = ins
        first = nt[j1:j2]
        if not (len(first) == 3 and first[0] == test[0] and first[1] == test[1] and first[2].startswith("bf ") and
                bt[i1 - 2:i1] == ["mov.l =_kui_native_heap_restart_block,r1", "mov r9,r4"]):
            ok = False; print("FAIL: the test is not where 3.5 puts it")
        else:
            print("PASS the test after the block's load and mov r9,r4: " + "; ".join(first))
        second = nt[l1:l2]
        ret_b = next(i for i, (a, _) in enumerate(b) if a == bs["_kui_native_heap_restart_return"][0])
        want = ["add #31,r4", "mov.l @(12,r1),r3", "mov #-32,r6", "mov.l @(8,r1),r7", "and r6,r4",
                "mov.l @(16,r1),r1", "jsr @r1", "mov r10,r5", "bra @b%d" % ret_b, "nop"]
        # The base's code ends with .Lrestart_check's rts and nop and one nop
        # of padding before the pool (.align 2); the path follows the rts's
        # nop, and its own delay-slot nop aligns with that padding.
        if k1 == len(bt) - 1 and bt[-3:] == ["rts", "nop", "nop"] and nt[-1] == "nop" and l2 == len(nt) - 1:
            second = second + ["nop"]
            k1 += 1
        print("kui_native_heap_restart_return is base[%d]" % ret_b)
        if k1 != len(bt) or second != want:
            ok = False; print("FAIL: the DIRECT32 path differs from 3.5's: %r" % second)
        else:
            print("PASS the DIRECT32 path after the base's last instruction: " + "; ".join(second))
            if first[2] != "bf @new%d" % l1:
                ok = False; print("FAIL: %s does not go to the DIRECT32 path (new%d)" % (first[2], l1))
            else:
                print("PASS bf goes to the DIRECT32 path's first instruction (%#x)" % n[l1][0])
            ret = ns["_kui_native_heap_restart_direct_return"][0]
            jsr_at = n[l1 + 6][0]
            if ret != jsr_at + 4:
                ok = False; print("FAIL: direct_return %#x is not the jsr's return %#x" % (ret, jsr_at + 4))
            else:
                print("PASS the DIRECT32 jsr at %#x returns at kui_native_heap_restart_direct_return %#x" % (jsr_at, ret))
    tail_b = [t for t in bt if t.startswith("jsr")]
    print("jsr count base %d new %d" % (len(tail_b), sum(1 for t in nt if t.startswith("jsr"))))
    addr, size = ns["_kui_native_heap_restart_block"]
    sec = subprocess.run([READELF, "-SW", new], check=True, capture_output=True, text=True).stdout
    inside = []
    for line in sec.splitlines():
        m = re.search(r"\]\s+(\.data|\.bss)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)", line)
        if m and int(m.group(2), 16) <= addr and addr + size <= int(m.group(2), 16) + int(m.group(3), 16):
            inside.append(m.group(1))
    print("block %#x, %d bytes, inside %s; base block %d bytes" % (addr, size, inside or "none",
                                                                 bs["_kui_native_heap_restart_block"][1]))
    if size != 48 or not inside:
        ok = False; print("FAIL: block size or place")
    with tempfile.TemporaryDirectory() as d:
        c = Path(d) / "s.c"
        c.write_text('#include <stdio.h>\n#include <stdint.h>\n#include "kui/native_heap_restart.h"\n'
                     'int main(void){printf("%u %u\\n",(unsigned)sizeof(struct kui_native_heap_restart_block),'
                     '(unsigned)KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES);return 0;}\n')
        flags = ["-DKUI_NATIVE_HEAP_RESTART=1", "-DKUI_NATIVE_HEAP_RESTART_ROUTINE=1", "-DKUI_NATIVE_HEAP_RESTART_START=1",
                 "-DKUI_NATIVE_HEAP_RESTART_CALL=1", "-DKUI_NATIVE_HEAP_RESTART_DIRECT=1"]
        subprocess.run(["cc", "-std=c11", *flags, "-I", str(repo / "include"), str(c), "-o", str(Path(d) / "s")], check=True)
        got = subprocess.run([str(Path(d) / "s")], check=True, capture_output=True, text=True).stdout.split()
    print("the header under the switch: sizeof(block) %s, KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES %s" % tuple(got))
    if got != ["48", "48"]:
        ok = False
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
