#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec 3.2 (prototype): the two linked heap-call scopes against the standalone's pinned SDK scope
(tests/test_native_standalone_sdk_cache.py OPS and literal layout). Each must be those 112 halfwords, with the
discovery's two output-size immediates 16 -> 44, and the standalone's literals with only CCR expected
0x100 -> 0, restore 0x908 -> 0x808 and the leaf changed.
usage: python3 pin_scopes.py REPO STAGE_ELF"""
import struct, sys
from pathlib import Path
R = Path(sys.argv[1]); sys.path[:0] = [str(R / 'tools'), str(R / 'tests')]
import test_native_standalone_sdk_cache as sdk
from check_vmu_native_worker_gateway import read_elf, symbol_bytes
stage = read_elf(sys.argv[2]); sym = stage[4]
model = sdk.model
def expect(entry, leaf, size):
    begin, body, _ = symbol_bytes(stage, entry, 2)
    ops = list(sdk.OPS)
    if size != 16:
        i = ops.index(0xe010); ops[i] = 0xe000 | size
        j = ops.index(0x7010); ops[j] = 0x7000 | size
    want = struct.pack('<112H12I', *ops, 0x400000f0, model.MMUCR, model.CCR, 0, model.RAM, model.END, model.LOAD,
                       model.RAM + 65536, begin + 144 + 0x20000000, 0x909, sym[leaf][0], 0x808)
    diff = [i for i in range(0, len(body), 2) if body[i:i+2] != want[i:i+2]]
    print('%s at %08x, %d bytes: %s' % (entry, begin, len(body), 'PINNED (standalone shape; CCR 0, restore 0x808, leaf %s, output %d)' % (leaf, size) if not diff else 'DIFFERS at %s' % diff[:8]))
    return begin, body
d = expect('_kui_native_heap_cached_route_discover', '_kui_native_heap_route_discover_leaf', 44)
f = expect('_kui_native_heap_cached_sdk_family', '_kui_native_sdk_sci_family_find', 16)
