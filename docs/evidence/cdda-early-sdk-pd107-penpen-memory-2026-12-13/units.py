# SPDX-License-Identifier: GPL-3.0-only
"""units.py: the pool arithmetic for the three PenPen programs.

usage: python3 -I units.py

No inputs. The pools are the heap call's R4 and R5 (landing107.json in the
pd 1.07 study's evidence): syMalloc 1.01's pool begins at R4 + 32 and holds
R5 bytes. The requests are those the model reached (model-runs.txt). The
model shows 1.01 counting as 1.05 does: 32-byte units with a one-unit header,
units(size) = ((size + 31) >> 5) + 1, allocated from the tail (the first
0x800 request ends at the pool's end). The stage asks for a placeholder of
bytes - lease - 0x40, then the lease, then frees the placeholder, so the
lease sits at the pool's bottom and the placeholder's units come back free.
"""
UNIT = 32
LEASE = 0x47000


def units(size):
    return ((size + UNIT - 1) >> 5) + 1


PROGRAMS = (
    ("868 PenPen TriIcelon (J)", 0x8C1FC8C0, 0xC43740,
     (0x800, 0xCC00, 0x982F0, 0x20, 0x1B000, 0x48, 0x224, 0x800)),
    ("869 PenPen trial version (J)", 0x8C1FBA20, 0xC445E0,
     (0x800, 0xCC00, 0x982F0, 0x20, 0x1B000, 0x48, 0x228, 0x800)),
    ("870 PenPen TriIcelon (J), syInt 1.02", 0x8C1F0D20, 0xC3F2E0,
     (0x800, 0xCC00, 0x982F0, 0x10, 0x1B000, 0x44, 0x204, 0x800)),
)

for name, r4, pool, reqs in PROGRAMS:
    begin = r4 + 32
    total = pool >> 5
    place = pool - LEASE - 0x40
    assert units(place) + units(LEASE) == total  # the two fill the pool
    need = sum(units(s) for s in reqs)
    free_nolease, free_lease = total, units(place)
    print(f"{name}: pool {begin:08X} to {begin + pool:08X}, 0x{pool:X} bytes, {total} units")
    print(f"  requests reached: {len(reqs)}, {sum(reqs)} bytes (0x{sum(reqs):X}), {need} units;"
          f" largest 0x{max(reqs):X}")
    print(f"  lease 0x{LEASE:X} = {units(LEASE)} units ({units(LEASE) * UNIT} bytes with its header);"
          f" placeholder 0x{place:X} = {units(place)} units")
    for label, free in (("no lease", free_nolease), ("0x47000 lease", free_lease)):
        left = free - need
        print(f"  {label}: free before the game's requests {free} units ({free * UNIT} bytes);"
              f" after them {left} units ({left * UNIT} bytes)")
    print(f"  room left after the lease and the requests reached: {(free_lease - need) * UNIT} bytes,"
          f" {100.0 * (free_lease - need) / total:.1f}% of the pool")
    print(f"  quarter rule: pool/4 = {pool // 4} bytes vs lease+32 = {LEASE + 32}:"
          f" {'refused' if pool // 4 < LEASE + 32 else 'passes'}")
