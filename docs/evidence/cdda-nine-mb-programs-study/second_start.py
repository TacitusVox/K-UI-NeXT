# SPDX-License-Identifier: GPL-3.0-only
"""Plasma Sword (E)'s second memory start on a trial build, in the model of tests/test_native_heap_start.py: the game's own
system start, initializer, allocate and release (its own program, with the memory-fit edits in place as the stage leaves
them), the linked handler and release hook of the build's worker, and the stage's bind and the worker's checks from source.
The checks are H2-A's: the row against the program and K-UI's own discovery; the stage binds it and refuses three changes
with 0x5B; four starts in a row with allocations between them, at game IMASK 0 and 15, and the heap is the first install's
word for word after each; a return that is not the row's stops with 0x31. Prints short facts, no program bytes.
usage: python3 -I -B second_start.py TREE BUILD_DIR 1ST_READ.BIN
  TREE: a K-UI source tree with trial.patch applied. BUILD_DIR: build.sh's folder for a TOY_PLASMA_E=1 recipe."""
import ctypes
import os
import re
import sys
import tempfile
import types
import unittest
from pathlib import Path

TREE, BUILD, PROGRAM = (Path(a).resolve() for a in sys.argv[1:4])
os.environ['KUI_HEAP_RESTART_BUILD'] = str(BUILD)
sys.path.insert(0, str(TREE / 'tests'))
CONFIG = (BUILD / 'toy-suite-config').read_text()
assert 'TOY_PLASMA_E=1' in CONFIG, 'not a TOY_PLASMA_E=1 build'
if 'TOY_LONG_MAP=1' in CONFIG:
    # tests/test_native_heap_restart.py has the worker's stack top of a reader without the long map written in.
    text = (TREE / 'tests/test_native_heap_restart.py').read_text()
    module = types.ModuleType('test_native_heap_restart')
    module.__file__ = str(TREE / 'tests/test_native_heap_restart.py')
    sys.modules['test_native_heap_restart'] = module
    exec(compile(text.replace('0x8C111000', '0x8C110D00'), module.__file__, 'exec'), module.__dict__)
import test_native_heap_start as H  # noqa: E402

T = H.T
START = 0x8C863606          # where the model enters the system start, after its hardware set-up's call
# This recipe has the DIRECT32 replay without kit G's rows, so the flags come from TOY_PLASMA_E here.
T.FLAGS += ['-DKUI_NATIVE_HEAP_RESTART_DIRECT=1', '-DKUI_NATIVE_PLASMA_E=1']
T.DIRECT, T.BLOCK_WORDS = True, 12
source = (TREE / 'tests/native_heap_restart/harness.c').read_text().replace('"../../src/', f'"{TREE}/src/')
at = source.index('unsigned harness_start_rows(')
end = source.index('unsigned harness_start_r2(')
source = source[:at] + source[at:end].replace('4u', 'KUI_NATIVE_HEAP_START_ROWS') + source[end:]
work = tempfile.TemporaryDirectory()
T.HARNESS = Path(work.name) / 'harness.c'
T.HARNESS.write_text(source)
catalog = (TREE / 'include/kui/game_memory_fit_catalog.inc').read_text()
edits = [tuple(int(v, 16) for v in t) for t in re.findall(
    r'\{0x([0-9a-f]+), 0x([0-9a-f]+), 0x([0-9a-f]+)\}',
    re.search(r'kui_memory_fit_plasma_pal\[\] = \{(.*?)\n\};', catalog, re.S).group(1))]
assert len(edits) == 6, edits
plain = T.program


def fitted(path):
    data, sha = plain(path)
    data = bytearray(data)
    for offset, old, new in edits:
        assert int.from_bytes(data[offset:offset + 2], 'little') == old, hex(offset)
        data[offset:offset + 2] = new.to_bytes(2, 'little')
    return bytes(data), sha


T.program = fitted
U32 = ctypes.c_uint32


def rows():
    lib, n = T.harness(), 5
    out, shas = (U32 * 5 * n)(), (ctypes.c_uint8 * 32 * n)()
    assert lib.harness_start_rows(out, shas) == n
    return [dict(bytes=r[0], startup=r[1], load=r[2], pr=r[3], reg=r[4], sha=bytes(s)) for r, s in zip(out, shas)]


H.rows = rows
H.need = lambda: [('PlasmaSwordE', str(PROGRAM), START)]


def state(g):
    """As tests/test_native_heap_direct.py: a DIRECT32 record has no dispatch cell."""
    words = (g.begin_cell, g.copy_cell, g.bytes_cell, g.dispatch_cell, g.sentinel, g.sentinel + 4, g.cursor_cell, g.header,
             g.header + 4, g.upper, g.upper + 4, g.row[2])
    return {a: g.model.read(a) for a in words if a & 0x1FFFFFFF}


H.StartGame.state = state


def fill(g):
    """Fill the pool with 64 KB blocks, then free every second one."""
    held = []
    while p := g.alloc(0x10000):
        held.append(p)
    g.filled = len(held)
    assert len(held) > 40
    for p in held[1::2]:
        g.free(p)


T.HeapRestartTests.fill = staticmethod(fill)


class Tests(H.StartTests):
    def test_rows(self):
        [(name, path, at)] = self.programs
        image, sha = T.program(path)
        [r] = [r for r in rows() if r['sha'] == sha]
        lib, record, first = T.harness(), (U32 * 18)(), (U32 * 5)()
        self.assertEqual(lib.harness_kui_first(image, len(image), T.LOAD, record, first), 0)
        words = list((U32 * 18).from_buffer_copy(record))
        self.assertEqual(words[7], r['startup'])

        def half(a):
            return int.from_bytes(image[a - T.LOAD:a - T.LOAD + 2], 'little')
        loads = [T.LOAD + i for i in range(0, len(image) - 1, 2)
                 if (half(T.LOAD + i) >> 12 == 0xD or half(T.LOAD + i) >> 8 == 0xC7) and
                 T.literal(T.LOAD + i, half(T.LOAD + i)) == r['startup']]
        self.assertEqual(loads, [r['load']])
        self.assertEqual(half(r['pr'] - 4), 0x400B | r['reg'] << 8)
        self.assertEqual(tuple(half(r['load'] + 2 + 2 * i) for i in range(5)), H.R2_OPS)
        self.assertEqual(r['load'], r['pr'] - 16)
        m = T.Model(image)
        m.r[15] = T.GAME_SP
        m.go(at, r['pr'] - 4)
        self.assertEqual(((m.r[4] + 32) & T.MASK, m.r[5]), (first[3], first[4]))
        print(f"row: {r['bytes']} bytes, slot {r['startup']:08X}, load {r['load']:08X} (the only one), return "
              f"{r['pr']:08X}, R{r['reg']}; heap family {words[2]} (3 is DIRECT32); "
              f"pool with the fit edits {first[3]:08X}+{first[4]:X}")

    def test_starts(self):
        super().test_starts()
        [(name, path, at)] = self.programs
        g = H.StartGame(self, path, at)
        fill(g)
        writes = g.start()
        print(f"starts: 2 x 4 in a row pass; lease {g.payload:08X}-{g.upper:08X} untouched; the pool took {g.filled} blocks "
              f"of 64 KB beside it; one start makes {len(writes)} memory writes; steps {g.steps}, releases {g.releases}")


names = [n for n in ('test_rows', 'test_stage', 'test_starts', 'test_other_return')]
suite = unittest.TestSuite(Tests(n) for n in names)
result = unittest.TextTestRunner(verbosity=2, stream=sys.stdout).run(suite)
work.cleanup()
sys.exit(not result.wasSuccessful())
