#!/usr/bin/env python3
"""D9 (docs/cdda-sci3-port-spec.md): instructions executed by kui_sci_stream_take for one intact block
taken from the first area, counted from the disassembly of the linked New resident (today's: build (a);
SCI3's: build (c)), as evidence/sci4-off-spec/capture-paths.txt counted SCI4's capture. Branch delay slots
are counted; literal-pool words are not. A count, not a time. usage: count_take.py A_TAKE A_REVERSE C_TAKE C_REVERSE"""
import re, sys
def load(path):
    ins = {}
    for line in open(path):
        m = re.match(r"\s*([0-9a-f]{8}):\s+([0-9a-f]{2} [0-9a-f]{2})\s+(\S.*)", line)
        if m: ins[int(m.group(1), 16)] = m.group(3).split("!")[0].strip()
    return ins
def span(ins, lo, hi):
    """Instructions from lo to hi inclusive, every halfword in between being one instruction."""
    n = len([a for a in ins if lo <= a <= hi])
    assert n == (hi - lo) // 2 + 1, (hex(lo), hex(hi), n)
    return n
ta, ra, tc, rc = map(load, sys.argv[1:5])
rev_a = span(ra, 0x8c0042a0, 0x8c0042da); rev_c = span(rc, 0x8c004624, 0x8c00465e)
assert ra[0x8c0042d8] == "rts" and rc[0x8c00465c] == "rts"
rows = []
def path(name, parts):
    total = sum(n for _, n in parts)
    rows.append((name, total, parts)); return total
# today's engine (build a)
entry_a = span(ta, 0x8c004fc8, 0x8c004ff6) + span(ta, 0x8c00501a, 0x8c00503c) + span(ta, 0x8c005066, 0x8c00507c)
word_head = span(ta, 0x8c00507e, 0x8c005084)
word_turn = span(ta, 0x8c005086, 0x8c005090) + rev_a
word_mid = span(ta, 0x8c005092, 0x8c00509a)
byte_a = span(ta, 0x8c00509c, 0x8c0050ba)
word_end = span(ta, 0x8c0050bc, 0x8c0050be)
tail_head = span(ta, 0x8c0050c0, 0x8c0050c6)
tail_turn = span(ta, 0x8c0050c8, 0x8c0050ca) + rev_a + span(ta, 0x8c0050cc, 0x8c0050d0) + rev_a + span(ta, 0x8c0050d2, 0x8c0050d2)
tail_rest = span(ta, 0x8c0050d4, 0x8c0050de) + span(ta, 0x8c0051aa, 0x8c0051b0) + span(ta, 0x8c0051be, 0x8c0051ce) \
          + span(ta, 0x8c0051a2, 0x8c0051a8) + span(ta, 0x8c00514c, 0x8c005160)
word_pio_a = word_head + word_mid + 4 * byte_a + word_end
word_dma_a = word_pio_a + word_turn
pio_a = path("today, programmed block", [("entry", entry_a), ("128 words", 128 * word_pio_a), ("end", tail_head + tail_rest)])
dma_a = path("today, DMA block", [("entry", entry_a), ("128 words", 128 * word_dma_a), ("end", tail_head + tail_turn + tail_rest)])
# SCI3 (build c): one path for both kinds of block
entry_c = span(tc, 0x8c004f30, 0x8c004f56) + span(tc, 0x8c004f58, 0x8c004f5c) + span(tc, 0x8c004f7c, 0x8c004f9e)
word_c = span(tc, 0x8c004fa0, 0x8c004fa4) + rev_c + span(tc, 0x8c004fa6, 0x8c004fae) + 4 * span(tc, 0x8c004fb0, 0x8c004fda) \
       + span(tc, 0x8c004fdc, 0x8c004fe2)
tail_c = span(tc, 0x8c004fe4, 0x8c004ff2) + rev_c + span(tc, 0x8c004ff4, 0x8c004ffa) + span(tc, 0x8c00500a, 0x8c005026)
sci3 = path("SCI3, either kind of block", [("entry", entry_c), ("128 words", 128 * word_c), ("end", tail_c)])
print(__doc__.split("usage")[0].strip()); print()
print(f"reverse(): today {rev_a} instructions, SCI3 {rev_c}")
print(f"per word: today {word_pio_a} (programmed), {word_dma_a} (DMA, turned); SCI3 {word_c} (every block turned)")
print(f"per byte of the CRC loop: today {byte_a}, SCI3 {span(tc, 0x8c004fb0, 0x8c004fda)}")
print()
for name, total, parts in rows:
    print(f"{name:30s} {total:6d}   " + ", ".join(f"{k} {v}" for k, v in parts))
print()
print(f"SCI3 against today: DMA block {sci3 - dma_a:+d} ({sci3 / dma_a - 1:+.1%}), "
      f"programmed block {sci3 - pio_a:+d} ({sci3 / pio_a - 1:+.1%})")
