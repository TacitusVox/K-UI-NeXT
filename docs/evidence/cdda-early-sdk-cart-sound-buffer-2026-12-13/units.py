# SPDX-License-Identifier: GPL-3.0-only
"""units.py: the pool arithmetic for CART and Super Speed Racing.

usage: python3 -I units.py

No inputs. Each number is quoted from the programs (quotes.txt) or from
the reader's headers. syMalloc 1.05 counts in 32-byte units with a
one-unit header: units(size) = ((size + 31) >> 5) + 1. The pool starts as
one free block of pool_bytes >> 5 units. The stage asks for a placeholder
of pool - lease - 0x40 bytes, then for the lease, then frees the
placeholder, so the lease sits at the pool's bottom.
"""
UNIT = 32


def units(size):
    return ((size + UNIT - 1) >> 5) + 1


VERTEX = (0x7A120 + 0 + 0x61A80 + 0 + 0x4E20) * 4 + 0x160  # 8C0B4342
ARENA = 0x8E0000                                         # literal at 8C010270
LEASE = 0x47000                     # CD music reader, native_readahead_layout.h
REVIEWED = (0x47000, 0x51000, 0x55000)                   # native_dual_reader.h
CANDIDATE = 0x37000
OFFSETS = ((0x88 + 0x1400) * 32, 2 * 0xFD20)            # 8C010B38, 8C056980

PROGRAMS = (
    ("CART (MK-51007)", 0x8C366420, 0xC99BE0),
    ("Super Speed Racing (HDR-0013)", 0x8C3661A0, 0xC99E60),
)

assert VERTEX == 0x382860
print(f"vertex buffer 0x{VERTEX:X} = {units(VERTEX)} units;"
      f" arena 0x{ARENA:X} = {units(ARENA)} units")
print(f"arena carve-outs before SOUND.BIN: 0x{OFFSETS[0]:X} + 0x{OFFSETS[1]:X}"
      f" = 0x{sum(OFFSETS):X}; base 0 gives 0x{sum(OFFSETS):08X},"
      f" base 8C39D780 gives 0x{0x8C39D780 + sum(OFFSETS):08X}")
for name, at, pool in PROGRAMS:
    total = pool >> 5
    need = units(VERTEX) + units(ARENA)
    spare = total - need
    print(f"\n{name}: pool 0x{pool:X} bytes at {at:08X}, ends {at + pool:08X},"
          f" {total} units")
    print(f"  the game's two blocks: {need} units; left with no lease:"
          f" {spare} units ({spare * UNIT} bytes)")
    largest = (spare - 1) * UNIT
    print(f"  largest lease that fits: {largest} bytes (0x{largest:X});"
          f" one unit more fails")
    for lease in REVIEWED + (CANDIDATE, largest, largest + UNIT):
        place = pool - lease - 0x40
        assert units(place) + units(lease) == total  # the two fill the pool
        free = units(place)          # what the release gives back
        left = free - need
        verdict = "fits" if left >= 0 else "arena gets 0"
        print(f"  lease 0x{lease:05X} = {units(lease)} units: free after the"
              f" release {free}; after both blocks {left:+d} units"
              f" ({left * UNIT:+d} bytes): {verdict}")
    print(f"  quarter rule: pool/4 = {pool // 4} bytes vs lease+32 ="
          f" {LEASE + 32}: {'refused' if pool // 4 < LEASE + 32 else 'passes'}")

# The read-ahead window in a smaller lease [inference from the layout's
# asserts]: the data area starts at 0x1A000; the 32 KiB ring ends it; the
# stream state (1,332 bytes, docs/cdda-small-lease.md) follows the slots;
# the block buffers, tables and kept counters take 4,096 bytes from a
# 16 KiB boundary up to the ring, as in the accepted layout.
RAW, RING, STATE, TAIL = 2352, 32768, 1332, 4096
for lease in (LEASE, CANDIDATE):
    data = lease - 0x1A000
    ring = data - RING
    slots = 0
    while True:
        s = slots + 1
        block = (s * RAW + STATE + 16383) & ~16383
        if block + TAIL > ring:
            break
        slots = s
    block = (slots * RAW + STATE + 16383) & ~16383
    print(f"\nlease 0x{lease:X}: data 0x{data:X} ({data // 512} blocks), ring at"
          f" {ring}, {slots} slots (state at {slots * RAW}, block buffers at"
          f" {block}, kept counters at {block + 3072})")
