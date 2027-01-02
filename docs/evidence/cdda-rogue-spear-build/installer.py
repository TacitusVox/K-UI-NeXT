#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 5 (docs/cdda-rogue-spear-study.md 6.5): the linked reader's own install code on Rogue Spear's own program.

usage: installer.py TREE BUILD STATE RELEASE.BIN RAM_OUT [--lose-write] [--second-pass] [--tv60]

An interpreter of SH-4 code (tests/sh4_mini.py) runs, from the built stage.elf, native-worker blob and resident-sci.elf:
the arming of the borrowed call, the hand-over with the memory row, the game's own call at 8C212A98, the trampoline, the
put-back entry, the low reader's heap hook and the installer with the worker's arm in it, until the game's code goes on.
Then the program in memory is compared with the file, and the worker's own check of its words runs. STATE is K-UI's
record (record.sh). RAM_OUT gets the 16 MiB of main memory for relaunch.py: private, it holds the game; keep it out of
the repository.

Left out, each written down here because nothing in it touches the program: the screen texts, the low reader's binding of
the track map, and the last step (native_dual_reader_bind: the timeline, the serial route and the read-ahead part, which
write the reader's own memory and two words of the vector table at 8C00F400 and up). The game's hardware start-up itself,
the borrowed call's target 8C2F90A4, is one return. No cache is modelled. Nothing of the Dreamcast is.

--tv60: the launch on an NTSC console with a TV cable, for a reader with the 60 Hz row (docs/wince-pal-60hz.md): the
hand-over writes that row first. --lose-write: the put-back's write does not reach memory. --second-pass: afterwards the game makes its own call again
with the program as it is. For a reader whose source leaves the put-back out, or whose worker keeps the old check, give
that reader's BUILD: the script says what is wrong and ends with 1."""
import hashlib
import struct
import sys
import zlib
from pathlib import Path

args = [a for a in sys.argv[1:] if not a.startswith('--')]
flags = {a for a in sys.argv[1:] if a.startswith('--')}
TREE, BUILD, STATE, PROGRAM, RAM_OUT = (Path(a) for a in args)
sys.path.insert(0, str(TREE / 'tests'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import sh4_mini  # noqa: E402
from sh4_mini import Fault  # noqa: E402
from reader_ram import (CALL, LEASE, LEASE_END, LOAD, RET, SHA, SIZE, SLOT, TARGET, Machine, carry_list, load, ram,  # noqa: E402
                        word, words, worker_check)

SP = 0x8C00F3C0         # inside the start-up stack 8C00F000-8C00F400
NM = str(TREE / '.deps/sh-elf/bin/sh-elf-nm')


original = PROGRAM.read_bytes()
assert len(original) == SIZE and hashlib.sha256(original).hexdigest() == SHA
state = STATE.read_bytes()
sym = sh4_mini.Machine.symbols(str(BUILD / 'stage.elf'), NM)
m = Machine()
m.map(0x8C000000, bytes(0x1000000))
load(m, BUILD / 'stage.elf')
load(m, BUILD / 'resident-sci.elf')
ram(m, LOAD, original)
ram(m, 0x8C321800, b'\x5A' * (LEASE_END + 0x100 - 0x8C321800))      # what lies there is the game's, not zero


def put(name, data):
    ram(m, sym[name], data)


at = 0
for name, size in (('_native_driver', 0x68), ('_passive_layout', 0x1B8), ('_native_heap', 0x48), ('_native_call', 0x14),
                   ('_native_exits', 0x34)):
    put(name, state[at:at + size])
    at += size
assert at == len(state)
put('_exec_bytes', words(SIZE))
put('_boot_crc', words(zlib.crc32(original)))
put('_manifest', bytes(0xB7C))
mode = ram(m, sym['__native_runtime_mode_start'], count=32)
assert mode[:8] == b'KUINVM01'
ram(m, sym['__native_runtime_mode_start'] + 16, words(7))       # Virtual VMU Off, as every CD music launch
ram(m, sym['_manifest'] + 44, words(1, 1))      # storage on the SCI adapter, the stream reader
put('_leftover_clear_begin', words(LOAD + SIZE))
put('_leftover_clear_end', words(0x8CE00000))
assert '_native_gd_sound_bind' not in sym     # this recipe has no sound map
STACK, FRAME = 0x8CFE0000, 0x8CFE1000


def stop(machine):
    raise Fault('the stage stops with its page %u, code %X' % (machine.r[4], machine.r[5]))


for name in ('line', 'hex', 'values', 'restore', 'pause', 'progress'):
    m.stubs[sym['_retail_display_' + name]] = lambda machine: None
m.stubs[sym['_native_dual_reader_bind']] = lambda machine: None
m.stubs[sym['_native_low_bind_map']] = lambda machine: 1
m.stubs[sym['_native_report']] = stop


def low_stop(machine):
    raise Fault('the low reader draws its stop page (first value %X)' % machine.r[4])


m.stubs[sh4_mini.Machine.symbols(str(BUILD / 'resident-sci.elf'), NM)['_kui_vmu_observe_low_failure']] = low_stop


def run(name, *a):
    return m.call(sym[name], *a, stack=STACK, limit=80_000_000)


# The relay: the reviewed place as tests/test_vmu_native_heap_b1_arena.c proves the table gives it (its scan of the whole
# program is too long for this interpreter), keep the exits' first bytes, arm the call, take the copy of the low area.
put('_native_fixed_hook', words(SLOT, TARGET))
put('_native_fixed', words(1))
put('_native_arena', words(1))
exits = struct.unpack('<13I', state[-0x34:])
for i in range(exits[5]):
    ram(m, sym['_persistent_exit_windows'] + 12 * i, ram(m, exits[6 + i], count=12))
run('_code_sha', sym['_native_heap_code_sha'])
run('_native_arm_fixed_call', FRAME)
assert word(m, SLOT) == sym['_kui_native_fixed_call_hook'], 'the call is not armed'
assert run('_native_crt_bootstrap_prearm') & 0xFF == 1, 'the fourth exit'
run('_hook_putback_take')
# The hand-over: the memory row, applied by the stage's own code.
wanted = [('_kui_game_memory_fit_profiles', '_native_memory_fit_profile', 8)]
if '--tv60' in flags:
    wanted.insert(0, ('_kui_game_tv60_profiles', '_native_tv60_profile', 3))
fitted, counts = bytearray(original), []
for table, chosen, most in wanted:
    row = next(x for x in (sym[table] + 44 * i for i in range(most)) if word(m, x + 12) == SIZE)
    put(chosen, words(row))
    edits, count = word(m, row + 20), word(m, row + 24)
    for i in range(count):
        where, old, new = struct.unpack('<IHH', ram(m, edits + 8 * i, count=8))
        assert original[where:where + 2] == struct.pack('<H', old)
        struct.pack_into('<H', fitted, where, new)
    counts.append(count)
run('_kui_native_vga_handoff')
print('armed; the hand-over wrote the row of %s halfwords' % ' and the row of '.join('%d' % n for n in counts))


if '--lose-write' in flags:
    real = m.write

    def write(address, value, width):
        inside = sym['_native_passive_run'] <= m.pc < sym['_native_passive_run'] + 0xA64
        if not (inside and address & 0x1FFFFFFF == SLOT & 0x1FFFFFFF):
            real(address, value, width)
    m.write = write

# The game: its own call, from the instruction that loads the borrowed address.
target_calls = []


def start_up(machine):
    target_calls.append(machine.pr)


m.stubs[TARGET] = start_up
m.r = [0x11110000 + i for i in range(16)]
m.r[15], m.pr, m.pc = SP, 0x8C2129F0, CALL
before = list(m.r)


def go_on():
    steps = 0
    while m.pc != RET:
        m.step()
        steps += 1
        assert steps < 80_000_000
    return steps


try:
    steps = go_on()
except Fault as e:
    sys.exit(str(e))
print('the game goes on at %08X after %d instructions; its hardware start-up ran %d time(s)' % (m.pc, steps, len(target_calls)))
assert m.r[8:16] == before[8:16], 'a register the game keeps, or its stack, changed'
assert len(target_calls) == 1
image = ram(m, LOAD, count=SIZE)
changed = [i for i in range(0, SIZE, 4) if image[i:i + 4] != original[i:i + 4]]
row_words = {i for i in changed if fitted[i:i + 4] != original[i:i + 4]}
runs = []
for i in changed:
    if runs and runs[-1][1] == i:
        runs[-1][1] = i + 4
    else:
        runs.append([i, i + 4])
print('the borrowed word %08X holds %08X' % (SLOT, word(m, SLOT)))
print('words that differ from the file: %d, in %d places (%d of them the row\'s)' % (len(changed), len(runs), len(row_words)))
for a, b in runs:
    print('  %08X  %3d words' % (LOAD + a, (b - a) // 4))
entries = carry_list(image)
listed = {where - LOAD + 4 * i for _, where, count in entries for i in range(count)}
hexes = lambda v: ' '.join('%08X' % x for x in v) or 'none'
missing = sorted(set(changed) - listed)
print('the carry list names %d words; changed and not in it: %s' % (len(listed), hexes(LOAD + x for x in missing)))
print('in the list and not changed: %s' % hexes(LOAD + x for x in sorted(listed - set(changed))))
print('written on the way, and as in the file now: %s' % hexes(x for x in sorted(m.program_writes) if x - LOAD not in changed))
heap = word(m, 0x8C212BB0)
print('the heap starts from the word at %08X, %08X; the reader has %08X-%08X' % (heap, word(m, heap), LEASE, LEASE_END))
RAM_OUT.write_bytes(ram(m, 0x8C000000, count=0x1000000))
good, checked, wrong = worker_check(m, BUILD, NM)
print('the worker\'s own check of its %d words: %s%s' % (len(checked), 'passes' if good else 'REFUSES',
      '; not as it wants them: ' + hexes(wrong) if wrong else ''))
print('the borrowed word is among them: %s' % (SLOT & 0x1FFFFFFF in [x & 0x1FFFFFFF for x in checked]))
if '--second-pass' in flags:
    m.r, m.pr, m.pc = list(before), 0x8C2129F0, CALL
    writes = dict(m.program_writes)
    try:
        go_on()
        print('the call made again: the game goes on; its hardware start-up ran %d time(s)' % len(target_calls))
    except Fault as e:
        sys.exit('the call made again: ' + str(e))
ok = not missing and word(m, SLOT) == TARGET and good
print('RESULT %s' % ('as wanted' if ok else 'BROKEN'))
sys.exit(0 if ok else 1)
