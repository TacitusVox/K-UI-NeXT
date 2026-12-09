#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E1 check 2 (docs/cdda-e1-allocator-spec.md 5): the production bottom-code check on the originals.
K-UI's 2.01 scan over every program, the stage's bottom_code_valid on what it finds, the reviewed scan and
check on the rest, and four targeted refusals on one program. Prints ids, counts and offsets only.
usage: B2_CORPUS=<bundle> python3 -I v201_tables.py REPO E1_DISCS_JSON TARGET_ID"""
import ctypes as ct, json, sys, tempfile
from pathlib import Path
REPO = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(REPO / 'tests')); sys.path.insert(0, str(REPO / 'docs/evidence/cdda-b2-study-2026-12-05'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import corpus
from v201_execution import api, LOAD
from test_vmu_native_heap_direct_execution import Heap, READ
e1 = {r['id'] for r in json.load(open(sys.argv[2]))}; target = sys.argv[3]
c = corpus.load()

def check(lib, data):
    image = ct.create_string_buffer(bytes(data)); n = len(data)
    @READ
    def read(_c, address, out):
        at = (address & 0x1fffffff) - 0x0c010000
        if address & 3 or at < 0 or at + 4 > n: return False
        out[0] = int.from_bytes(data[at:at + 4], 'little'); return True
    v = Heap(); scan = lib.discover_v201(image, n, LOAD, ct.byref(v))
    stage = scan == 1 and lib.bottom_code_valid(ct.byref(v), read, None)
    p = Heap(); plain = lib.discover(image, n, LOAD, ct.byref(p))
    plain_stage = plain == 1 and lib.bottom_code_valid(ct.byref(p), read, None)
    return scan, stage, v, plain, plain_stage, p, read

with tempfile.TemporaryDirectory() as d:
    lib = api(d)
    rows = {k: check(lib, Path(c[k]['path']).read_bytes()) for k in sorted(c)}
    found = {k for k, r in rows.items() if r[0] == 1}; passed = {k for k, r in rows.items() if r[1]}
    print('2.01 scan FOUND: %d; bottom_code_valid with the 2.01 tables: %d; equal to the 59: %s; any of the other %d: %d'
          % (len(found), len(passed), passed == e1, len(rows) - len(e1), len(passed - e1)))
    print('2.01 scan answers on the other programs:', sorted({r[0] for k, r in rows.items() if k not in e1}))
    reviewed = {k for k, r in rows.items() if r[3] == 1}; rpass = {k for k, r in rows.items() if r[4]}
    print('plain scan FOUND: %d (families %s); bottom_code_valid with the reviewed tables: %d; in the 59: %d'
          % (len(reviewed), sorted({rows[k][5].family for k in reviewed}), len(rpass), len(rpass & e1)))
    data = bytearray(Path(c[target]['path']).read_bytes()); v = rows[target][2]
    def off(a): return (a & 0x1fffffff) - 0x0c010000
    cases = [('allocate fixed word +0x1A', off(v.allocate) + 0x1a, 2), ('release fixed word +0x40', off(v.release) + 0x40, 2),
             ('allocate role literal +0x44', off(v.allocate) + 0x44, 4), ('6703 in the 2.01 head (release +0x0A)', off(v.release) + 0x0a, 2)]
    for name, at, width in cases:
        saved = bytes(data[at:at + width])
        if name.startswith('6703'):
            assert saved == bytes((0x03, 0x65)); data[at:at + 2] = bytes((0x03, 0x67))
        else:
            value = int.from_bytes(saved, 'little') ^ (0x0001 if width == 2 else 0x00000004)
            data[at:at + width] = value.to_bytes(width, 'little')
        scan, _, _, _, _, _, read = check(lib, data)
        stage = lib.bottom_code_valid(ct.byref(v), read, None)
        print('  %-40s K-UI scan %s, stage %s' % (name, 'refuses' if scan != 1 else 'FOUND', 'refuses' if not stage else 'ADMITS'))
        data[at:at + width] = saved
    assert check(lib, data)[1]
