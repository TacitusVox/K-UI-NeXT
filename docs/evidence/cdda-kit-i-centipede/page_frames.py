#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Centipede's 0x100 page under kit I: which way into the stop gives its SP.

Reads kit I's linked low resident (resident-sci.elf, rebuilt from 3a739b73 by
the kit's recipe; it matches the delivered reader byte for byte) with
sh-elf-objdump and checks the stack arithmetic in
docs/cdda-kit-i-centipede-diagnosis.md. No game data is read.

usage: page_frames.py RESIDENT_SCI_ELF   (sh-elf-objdump on PATH)"""
import hashlib, re, subprocess, sys

PAGE = {  # the owner's photo, page 1 (console-2026-12-19/README.md)
    "SP": 0x8C007F7C, "PR": 0x8C006D8A, "R14": 0x8C0052B0, "R10": 0x8C006E8A,
    "R9": 0x8C32F200, "R8": 0x2, "R12": 0x8C2D95D8, "FROM": 0x8C2D99E8,
    "AT": 0x8C844280, "EXPECT": 0x8C31D980,
}
FAIL = []


def check(ok, text):
    print(("ok   " if ok else "FAIL ") + text)
    if not ok:
        FAIL.append(text)


def disassemble(elf):
    out = subprocess.run(["sh-elf-objdump", "-d", elf], check=True, capture_output=True, text=True).stdout
    lines, symbols = {}, {}
    for line in out.splitlines():
        m = re.match(r"^([0-9a-f]{8}) <([^>]+)>:$", line)
        if m:
            symbols[m.group(2)] = int(m.group(1), 16)
            continue
        m = re.match(r"^([0-9a-f]{8}):\t[0-9a-f ]+\t(.*)$", line)
        if m:
            lines[int(m.group(1), 16)] = m.group(2).strip()
    return lines, symbols


def frame(lines, start, count=24):
    """Bytes a function's prologue takes: register pushes, PR, and add #-n,r15."""
    total, at = 0, start
    for _ in range(count):
        text = lines.get(at, "")
        if re.match(r"mov\.l\s+r\d+,@-r15", text) or re.match(r"sts\.l\s+(pr|macl|mach),@-r15", text):
            total += 4
        m = re.match(r"add\s+#(-\d+),r15", text)
        if m:
            total -= int(m.group(1))
            break
        at += 2
    return total


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    elf = sys.argv[1]
    print("resident-sci.elf SHA-256 %s" % hashlib.sha256(open(elf, "rb").read()).hexdigest())
    lines, sym = disassemble(elf)
    dispatch = sym["_kui_retail_resident_dispatch"]
    low = sym["_kui_vmu_observe_low_failure"]
    print("_kui_retail_resident_dispatch %08X, _kui_vmu_observe_low_failure %08X, "
          "_native_background_map %08X" % (dispatch, low, sym["_native_background_map"]))

    print("== the ways into the low stop (its callers)")
    callers = [a for a, t in lines.items() if re.search(r"! 8c005ad0|^bsr\s+8c005ad0", t)]
    for a in sorted(callers):
        print("  %08X %s" % (a, lines[a]))

    print("== stack tops")
    hook = [a for a, t in lines.items() if re.search(r",r15\s+! 8c007fd0$", t)]
    ret = [a for a, t in lines.items() if re.search(r",r15\s+! ac007fe0$", t)]
    print("  r15 = 8C007FD0 at " + ", ".join("%08X" % a for a in sorted(hook)))
    print("  r15 = AC007FE0 at " + ", ".join("%08X" % a for a in sorted(ret)))
    check(0x8C007228 in hook, "the GD hook sets r15 = 8C007FD0 (8C007228) and calls the dispatch")
    check(any(sym["_kui_vmu_observe_return_hook"] <= a < sym["_kui_vmu_observe_return_hook"] + 16 for a in ret),
          "the exit and heap-init return hook sets r15 = AC007FE0 and jumps to the low stop")

    print("== frames")
    fd, fl, fm = frame(lines, dispatch), frame(lines, low), frame(lines, sym["_native_background_map"])
    print("  dispatch %d bytes, low stop %d bytes, native_background_map %d bytes" % (fd, fl, fm))
    check(fd == 44 and fl == 40, "dispatch 44 bytes, low stop 40 bytes")
    gd_sp = 0x8C007FD0 - fd - fl
    exit_sp = 0xAC007FE0 - fl
    print("  GD dispatch -> low stop: SP %08X" % gd_sp)
    print("  return hook -> low stop: SP %08X" % exit_sp)
    print("  GD dispatch -> map -> low stop: SP at most %08X (deeper by the GD service's own frames)"
          % (gd_sp - fm))
    check(len(callers) == 3, "the low stop has three callers: the map, the dispatch, the return hook")
    check(gd_sp == PAGE["SP"], "the page's SP %08X is the GD dispatch's own stop" % PAGE["SP"])
    check(exit_sp != PAGE["SP"], "it is not the exit or heap-init hook's stop")

    print("== the dispatch's stop call and the page's stale rows")
    check(lines.get(0x8C006EA6, "").startswith("jsr") and "8c005ad0" in lines.get(0x8C006EA4, ""),
          "8C006EA4/6: the dispatch's call of the low stop (checks A, B, C)")
    check(lines.get(0x8C006D86, "").startswith("bsr") and "8c006160" in lines[0x8C006D86]
          and PAGE["PR"] == 0x8C006D86 + 4,
          "PR %08X: the return from the dispatch's bsr kui_retail_gd_dispatch (8C006D86)" % PAGE["PR"])
    check(lines.get(0x8C006E86, "").startswith("bsr") and "8c006cbc" in lines[0x8C006E86]
          and PAGE["R10"] == 0x8C006E86 + 4,
          "R10 %08X: the return from bsr kui_retail_async_trace (8C006E86)" % PAGE["R10"])
    check(sym.get("_native_loan_blocked") == PAGE["R14"], "R14 %08X: native_loan_blocked" % PAGE["R14"])
    check(PAGE["R9"] == PAGE["EXPECT"] + 0x11880, "R9 %08X = the lease %08X + 0x11880" % (PAGE["R9"], PAGE["EXPECT"]))
    check(PAGE["FROM"] == PAGE["R12"] + 0x410, "FROM = R12 + 0x410 (the stack-row rule, on a stale R12)")

    print("== Centipede's image (launch-timing.txt program_bytes 3,201,376; 1ST_READ.BIN 3,332,420)")
    print("  prefix end %08X (the pool start); image end %08X (the clear's start)"
          % (0x8C010000 + 3201376, 0x8C010000 + 3332420))
    check(0x8C010000 + 3201376 + 0x20 == PAGE["EXPECT"], "EXPECT is the lease, 0x20 above the pool")

    print("== result: %s" % ("all checks pass" if not FAIL else "%d checks FAIL" % len(FAIL)))
    sys.exit(1 if FAIL else 0)


if __name__ == "__main__":
    main()
