#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E1 check 3 (docs/cdda-e1-allocator-spec.md 5): each syMalloc2.01 program's own allocator through the
stage's bottom-lease sequence (vmu_native_heap_probe_stage.c, native_allocate_bottom), with the production
heap checks reading the SH model's RAM. The originals are read in place and never stored; the output holds
addresses, sizes, counts and hashes only.
usage: python3 -I v201_execution.py REPO OUT_JSON STARTUP...   (each STARTUP one program's 1ST_READ.BIN)"""
import ctypes as ct, hashlib, json, subprocess, sys, tempfile
from pathlib import Path
REPO = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(REPO / 'tests'))
from test_vmu_native_heap_execution import SH
from test_vmu_native_heap_direct_execution import Heap, Lease, Call, READ, U
LOAD = 0x8c010000
LEASE_BYTES = 0x47000   # KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES, the CD music reader's lease
STACK = 0x8cdfffe0      # below the reader's stage at 8CE00000

def api(directory):
    out = Path(directory) / 'heap-v201.so'
    subprocess.run(['cc', '-std=c11', '-O2', '-shared', '-fPIC', '-Wall', '-Wextra', '-Werror',
        '-DKUI_NATIVE_EXIT_RULES=1', '-DKUI_NATIVE_HEAP_V201=1', '-I', str(REPO / 'include'),
        str(REPO / 'src/core/vmu_native_heap.c'), '-o', str(out)], check=True, capture_output=True, text=True)
    lib = ct.CDLL(str(out))
    for name, args, result in (
            ('discover', [ct.c_void_p, ct.c_size_t, U, ct.POINTER(Heap)], ct.c_int),
            ('discover_v201', [ct.c_void_p, ct.c_size_t, U, ct.POINTER(Heap)], ct.c_int),
            ('call_discover', [ct.c_void_p, ct.c_size_t, ct.POINTER(Heap), ct.POINTER(Call)], ct.c_bool),
            ('metadata_valid', [ct.POINTER(Heap)], ct.c_bool),
            ('bottom_code_valid', [ct.POINTER(Heap), READ, ct.c_void_p], ct.c_bool),
            ('bottom_fresh', [ct.POINTER(Heap), READ, ct.c_void_p, U, U, U, U, ct.POINTER(Lease)], ct.c_bool),
            ('preallocate', [ct.POINTER(Lease), READ, ct.c_void_p, U], ct.c_bool),
            ('bottom_placeholder', [ct.POINTER(Lease), READ, ct.c_void_p, U, U], ct.c_bool),
            ('bottom_allocated', [ct.POINTER(Lease), READ, ct.c_void_p, U, U], ct.c_bool),
            ('bottom_ready', [ct.POINTER(Lease), READ, ct.c_void_p, U], ct.c_bool),
            ('lease_valid', [ct.POINTER(Lease), READ, ct.c_void_p, U], ct.c_bool),
            ('lease_valid_with_release', [ct.POINTER(Lease), READ, ct.c_void_p, U, U, ct.POINTER(U)], ct.c_bool)):
        f = getattr(lib, 'kui_vmu_native_heap_' + name); f.argtypes = args; f.restype = result; setattr(lib, name, f)
    return lib

def one(lib, path):
    source = Path(path).read_bytes(); image = ct.create_string_buffer(source)
    owner = Heap(); call = Call()
    assert lib.discover(image, len(source), LOAD, ct.byref(owner)) == 0, 'the plain scan found an allocator'
    assert lib.discover_v201(image, len(source), LOAD, ct.byref(owner)) == 1, 'no 2.01 allocator'
    assert (owner.family, owner.layout) == (5, 3) and lib.metadata_valid(ct.byref(owner))
    assert lib.call_discover(image, len(source), ct.byref(owner), ct.byref(call)), 'no start-up call'
    begin, heap_bytes = call.entry_begin, call.entry_bytes
    cpu = SH(source); bad = []
    @READ
    def read(_c, address, out):
        try:
            assert not address & 3; out[0] = cpu.read(address); return True
        except (AssertionError, ValueError):
            bad.append(address); return False
    _, _, init_n = cpu.run(owner.initializer, [begin, heap_bytes], STACK)
    lease = Lease()
    assert lib.bottom_code_valid(ct.byref(owner), read, None), 'bottom code refused'
    assert lib.bottom_fresh(ct.byref(owner), read, None, begin, heap_bytes, 1, LEASE_BYTES, ct.byref(lease))
    assert lib.preallocate(ct.byref(lease), read, None, 1)
    # The stage's sequence: the temporary upper allocation, the payload, the release of the temporary.
    temporary, _, n1 = cpu.run(owner.allocate, [lease.heap_bytes - lease.lease_bytes - 64], STACK)
    assert temporary == begin + LEASE_BYTES + 64, hex(temporary)
    assert lib.bottom_placeholder(ct.byref(lease), read, None, 1, temporary)
    payload, _, n2 = cpu.run(owner.allocate, [lease.lease_bytes], STACK)
    assert payload == begin + 32, hex(payload)
    assert lib.bottom_allocated(ct.byref(lease), read, None, 1, payload)
    released = U()
    assert lib.lease_valid_with_release(ct.byref(lease), read, None, 1, temporary, ct.byref(released))
    assert released.value == lease.remaining * 32
    assert lib.bottom_code_valid(ct.byref(owner), read, None)
    _, _, n3 = cpu.run(owner.release, [temporary], STACK)
    assert lib.bottom_ready(ct.byref(lease), read, None, 1) and lib.lease_valid(ct.byref(lease), read, None, 1)
    # The game's later calls: each free admitted first, the lease kept.
    protected = cpu.block(begin, LEASE_BYTES + 32); calls = 0
    for size in (1, 32, 33, 4096, 0x10000):
        p, _, _ = cpu.run(owner.allocate, [size], STACK); calls += 1
        assert p >= payload + LEASE_BYTES + 32
        count = U()
        assert lib.lease_valid_with_release(ct.byref(lease), read, None, 1, p, ct.byref(count))
        cpu.run(owner.release, [p], STACK); calls += 1
        assert lib.lease_valid(ct.byref(lease), read, None, 1)
    assert cpu.block(begin, LEASE_BYTES + 32) == protected and not bad
    assert image.raw[:len(source)] == source
    return dict(source_bytes=len(source), source_sha256=hashlib.sha256(source).hexdigest(),
        initializer=hex(owner.initializer), allocate=hex(owner.allocate), release=hex(owner.release),
        pool=hex(begin), pool_bytes=heap_bytes, temporary=hex(temporary), payload=hex(payload),
        instructions=[init_n, n1, n2, n3], later_calls=calls, mask_and_stack_returned=True)

def main():
    out, paths = sys.argv[2], sys.argv[3:]
    with tempfile.TemporaryDirectory(prefix='kui-e1-v201-') as d:
        lib = api(d); rows = {}
        for p in paths:
            try: rows[p] = one(lib, p)
            except AssertionError as e: rows[p] = dict(refused=str(e))
    json.dump(dict(schema='kui.e1.v201-execution.v1', lease_bytes=LEASE_BYTES, rows=list(rows.values())),
              open(out, 'w'), indent=1)
    ok = sum(1 for r in rows.values() if 'refused' not in r)
    print('syMalloc 2.01 execution: %d of %d programs through the stage sequence' % (ok, len(rows)))
    for r in rows.values():
        if 'refused' in r: print('  refused:', r['refused'])
    return 0 if ok == len(rows) else 1
if __name__ == "__main__": sys.exit(main())
