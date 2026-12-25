# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec 3.1: for a two-slot program (heap scan -2), a copy with the second slot's word
zeroed, so that K-UI's own heap scan (heap_entries, docs/evidence/cdda-f1-study-2026-12-11/heap_entries.c) answers
with the allocator's three entries for models.txt. The copy holds game bytes: OUT must be in a scratch folder,
outside the repository, and is deleted after use; it is never committed.
usage: oneslot.py 1ST_READ.BIN OUT SLOT_ADDRESS(hex) INITIALIZER(hex)
The slots used: Rippin' Riders 8c081a44 (initializer 8c0c71f0), Snow Surfers 8c081d84 (8c0c75b0), Spec Ops II
8c04f3f0 (8c0ce18c)."""
import os, struct, sys
out = os.path.realpath(sys.argv[2])
assert not out.startswith(os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))), 'outside the repository'
b = bytearray(open(sys.argv[1], 'rb').read()); at = int(sys.argv[3], 16) - 0x8c010000; init = int(sys.argv[4], 16)
w = struct.unpack_from('<I', b, at)[0]
assert (w & 0x1fffffff) == (init & 0x1fffffff), hex(w)
struct.pack_into('<I', b, at, 0); open(out, 'wb').write(b)
