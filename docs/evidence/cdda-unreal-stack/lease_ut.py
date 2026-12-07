#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""UT stack fix (docs/cdda-unreal-stack.md, check 7): PAL Unreal Tournament's own
allocator through the stage's lease steps, on the host.

tools/prove_vmu_native_bottom_corpus_heap.py selects its owners from the
structural audit (tools/audit_vmu_native_corpus.py), which refuses PAL UT at
its heap gate: UT's second heap start is accepted only in K-UI's data-word
proof pass (round 1, 431ea8de). Its record verifier repeats the strict
discovery too. So this runs the tool's own per-owner steps for UT alone:
- the record is K-UI's, built by rec_wire.c with the data-word bit, and its
  image is checked against the program by its SHA-256;
- the original initializer runs on UT's own stack (8CFFFE6C);
- then, as prove() does for each owner: the production fresh check, the
  lease transaction (_cold: upper placeholder, exact lower lease, placeholder
  release) with the production transition checks, twelve allocations that
  must match a lease-free baseline and never touch the lease, their release,
  the allocator stress for one alias and SR, and a request for the pool less
  the lease refused without touching the lease;
- in the three aliases and the tool's three caller SRs.
Between the fresh check and the lease transaction it calls the production
kui_vmu_native_heap_budget_prepare (src/core/vmu_native_heap_budget.c, built
here for the host) with the stage's arguments: the program, the owner and
call, a reader over the model's memory and the lease plus its 32-byte header.
The stage reports 6/0x64 when it refuses; NONE leaves the budget empty, so
the stage's publish step returns at once.
Only the structural gate and the strict record verifier are skipped; nothing
of the program is written out.

usage: lease_ut.py STARTUP RECORD BUILD"""
import ctypes
import hashlib
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / 'tests'), str(ROOT / 'tools')]
import prove_vmu_native_bottom_corpus_heap as P  # noqa: E402
from native_runtime_layout import layout_for  # noqa: E402

heap = P.heap
UT_SP = 0x8CFFFE6C
WORD = ctypes.c_uint32
BUDGET = {0: 'NONE', 1: 'FOUND', -1: 'INVALID'}


class Heap(ctypes.Structure):
    _fields_ = [(name, WORD) for name in (
        'version', 'bytes', 'family', 'layout', 'image_bytes', 'load', 'initializer',
        'initializer_slot', 'initializer_target', 'allocate', 'release', 'dispatch_cell',
        'dispatch_table', 'sentinel', 'cursor_cell', 'begin_cell', 'bytes_cell', 'begin_copy_cell')]


class Call(ctypes.Structure):
    _fields_ = [(name, WORD) for name in ('load', 'call', 'return_pr', 'entry_begin', 'entry_bytes')]


class Budget(ctypes.Structure):
    _fields_ = [(name, WORD) for name in (
        'reserve_address', 'reserve_before', 'reserve_after', 'child_bytes_before', 'child_bytes_after')]


READ = ctypes.CFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, WORD, ctypes.POINTER(WORD))


def budget_prepare(directory):
    library = directory / 'budget.so'
    subprocess.run(['cc', '-std=c11', '-O1', '-Wall', '-Wextra', '-Werror', '-Wpedantic', '-fPIC',
                    '-shared', '-I', str(ROOT / 'include'),
                    str(ROOT / 'src/core/vmu_native_heap_budget.c'), '-o', str(library)], check=True)
    function = ctypes.CDLL(str(library)).kui_vmu_native_heap_budget_prepare
    function.restype = ctypes.c_int
    function.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.POINTER(Heap), ctypes.POINTER(Call),
                         READ, ctypes.c_void_p, WORD, ctypes.POINTER(Budget)]
    return function


def budget_step(prepare, program, owner, call, model, lease_bytes):
    """The stage's native_budget_prepare for a TAIL32 owner, then its publish."""
    reads = []

    def read(_context, address, out):
        reads.append(address)
        out[0] = model.read(address)
        return True

    budget, reader = Budget(), READ(read)
    result = prepare(program, len(program), ctypes.byref(Heap(*owner)), ctypes.byref(Call(*call)),
                     reader, None, lease_bytes + 32, ctypes.byref(budget))
    assert result in BUDGET and result >= 0, f'budget {result}: the stage would report 6/0x64'
    if result == 0:
        assert not any(getattr(budget, name) for name, _type in Budget._fields_)
    else:
        assert model.read(budget.reserve_address) == budget.reserve_before, 'the stage would report 6/0x65'
    return BUDGET[result], len(reads), budget


def anchors(program, load, resume):
    """The scanner's six shape words after the call's return (NONE below 4)."""
    words = ((0, 0x62e2), (8, 0x63e2), (0x14, 0x3238), (0x1c, 0x6e23), (0x2c, 0x65e3), (0x36, 0x422b))
    offset = (resume & 0x1fffffff) - (load & 0x1fffffff)
    return sum(struct.unpack_from('<H', program, offset + at)[0] == word for at, word in words)


def main():
    startup, record, build = map(Path, sys.argv[1:4])
    raw, wire = startup.read_bytes(), record.read_bytes()
    assert len(wire) == 1024 and hashlib.sha256(wire[:992]).digest() == wire[992:]
    program = raw[:struct.unpack_from('<I', wire, 24)[0]]
    assert hashlib.sha256(program).digest() == wire[32:64], 'record is not this program'
    kind = struct.unpack_from('<I', wire, 20)[0]
    owner = struct.unpack_from('<18I', wire, 608)
    call = struct.unpack_from('<5I', wire, 680)
    assert kind == 1 and owner[2:4] == (1, 1), 'not the reviewed initializer TAIL32 owner'
    stage = heap.read_elf(build / 'stage.elf')
    layout = layout_for(stage[4])
    assert layout == layout_for(heap.read_elf(build / 'native-worker.elf')[4])
    assert stage[4].get(P.MARKER) == P.ABSOLUTE_ONE
    lease_bytes = layout.LEASE_BYTES
    # heap.stage_layout() would refuse this build: the CD music worker's span
    # marker (0x11000) is not the compact layout's 0x12000. The steps need
    # only the stage's extent, the installer stack and the worker's bytes.
    first, end = 0x8CE00000, stage[4]['__retail_stage_bss_end'][0]
    stack, stack_bytes = stage[4]['_native_installer_stack'][:2]
    assert stack_bytes == 65536 and first <= stack < stack + stack_bytes <= end <= 0x8CFE0000
    worker = (build / 'native-worker.bin').read_bytes()
    sp = stack + stack_bytes - 32
    auxiliary = (build / 'native-ra-aux.bin').read_bytes()
    stage_pattern = bytes([0xa5]) * (end - first)
    # The lease's contents, as the tool fills them; where they sit inside the
    # lease does not matter to the allocator steps, which must leave it whole.
    payload_pattern = bytearray([0xa7]) * lease_bytes
    payload_pattern[:len(worker)] = worker
    payload_pattern[layout.AUX_OFFSET:layout.AUX_OFFSET + len(auxiliary)] = auxiliary
    assert len(payload_pattern) == lease_bytes
    original_begin, count = call[3:]
    initializer, allocate, release, sentinel = owner[6], owner[9], owner[10], owner[13]
    print(f'record kind {kind}, heap family {owner[2]} layout {owner[3]}; pool {original_begin:08x} '
          f'+{count:08x}; lease {lease_bytes:#x}; stage {first:08x}-{end:08x}; installer sp {sp:08x}')
    cases = 0
    print(f'budget scanner shape: {anchors(program, owner[5], call[2])} of 6 anchors after the '
          f'call\'s return {call[2]:08x} (4 or more is the reviewed child-pool caller)')
    budgets = set()
    with tempfile.TemporaryDirectory(prefix='kui-ut-lease-') as temporary:
        observer = P.BottomObserver(Path(temporary), layout)
        prepare = budget_prepare(Path(temporary))
        for alias in P.ALIASES:
            begin = heap.physical(original_begin) | alias
            for sr in P.CALLER_SRS:
                baseline, model = heap.SH(raw), P.Trace(raw)
                baseline.sr = model.sr = sr
                model.store_block(first, stage_pattern)
                for machine in (baseline, model):
                    machine.run(initializer, [begin, count], UT_SP)
                assert model.block(first, end - first) == stage_pattern
                observer.fresh(model, owner, begin, count, lease_bytes, len(program), first, end)
                budget = budget_step(prepare, program, owner, call, model, lease_bytes)
                budgets.add(budget[:2])
                payload, placeholder, upper, cold = P._cold(model, owner, begin, count, sp, first, end,
                                                            stage_pattern, len(program), observer)
                after_cold = model.block(first, end - first)
                model.store_block(payload, payload_pattern)
                assert model.block(first, end - first) == after_cold
                retained = model.block(begin, lease_bytes + 32)
                dispatch = [] if owner[2] == 3 else [owner[11], owner[12], owner[12] + 4]
                identity = {at: model.read(at) for at in dispatch + [owner[15], owner[16], owner[17]]}
                live = []
                for size in (1, 31, 32, 33, 1023, 4096, 8192, 16384, 128, 32768, 64, 127):
                    a, _wa, _ia = baseline.run(allocate, [size], sp)
                    b, writes, _instructions = model.run(allocate, [size], sp)
                    assert a == b and a, (size, hex(a), hex(b))
                    assert all(not heap.intersects(at, width, begin, lease_bytes + 32)
                               for _pc, at, _value, width in writes)
                    live.append(a)
                    observer.valid()
                    assert model.block(begin, lease_bytes + 32) == retained
                for pointer in live[1::2] + live[::2]:
                    baseline.run(release, [pointer], sp)
                    observer.release(pointer)
                    _value, writes, _instructions = model.run(release, [pointer], sp)
                    assert all(not heap.intersects(at, width, begin, lease_bytes + 32)
                               for _pc, at, _value, width in writes)
                    observer.valid()
                    assert model.block(begin, lease_bytes + 32) == retained
                assert baseline.read(sentinel) == begin and baseline.read(begin + 4) == count // 32
                assert model.read(sentinel) == upper
                assert model.read(upper + 4) == (count - lease_bytes - 32) // 32
                assert all(model.read(at) == value for at, value in identity.items())
                stress = ''
                if alias == (original_begin & 0xe0000000) and sr == 0x600000f0:
                    test = heap.HeapExecutionTests('test_evolution1')
                    operations, nodes, steps = test.allocator_evolution(
                        model, owner, begin, count, payload, sp, lease_bytes, observer)
                    stress = f'; stress {operations} operations, {nodes} free nodes at most'
                failed, writes, _instructions = model.run(allocate, [count - lease_bytes], sp)
                assert not failed and model.read(sentinel) == upper
                assert all(not heap.intersects(at, width, begin, lease_bytes + 32)
                           for _pc, at, _value, width in writes)
                assert model.block(begin, lease_bytes + 32) == retained
                observer.valid()
                cases += 1
                print(f'PASS alias {alias:08x} SR {sr:08x}: budget {budget[0]} ({budget[1]} reads), '
                      f'lease {payload:08x}, placeholder {placeholder:08x}, free remainder from '
                      f'{upper:08x} ({model.read(upper + 4)} units){stress}')
        print(f'PASS {cases} cases; budget {sorted(budgets)}; production checks: {observer.report()}')


if __name__ == '__main__':
    main()
