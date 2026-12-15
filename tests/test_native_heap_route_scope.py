#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Execute the CD music reader's heap-call route scopes (fix S5).

docs/cdda-s5-cached-route-bind-spec.md 3.2 to 3.5 and 6. Each linked entry,
kui_native_heap_cached_route_discover and kui_native_heap_cached_sdk_family,
must be the standalone SDK scope's 112 halfwords and 12 literals
(tests/test_native_standalone_sdk_cache.py OPS) with only the admitted CCR
(0x100 -> 0), the restore (0x908 -> 0x808), the leaf and the output bound
(16 -> 44 for the discovery) changed. Each is executed in the standalone's
instruction model (tests/test_native_stage_discovery_scope.py Scope), changed
only where S5 changes it, which also tracks cache lines: a leaf run with OCE or
ICE on leaves lines, only a CCR write carrying OCI (0x008) or ICI (0x800)
clears them, and no line may survive the exit, because the game's own later
enable (0x105) carries no invalidate. The listed unsafe mutations must be
rejected. In the linked stage the bind and the wait must call the entries,
and only each entry (or the leaf) may name its search. With --old-elf (the
switch-off build) both markers are absent and the base's direct calls remain.
The searches themselves are typed API boundaries here: no cache timing or
console speed is modelled.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import test_native_stage_discovery_scope as model
import test_native_standalone_sdk_cache as standalone
from check_vmu_native_worker_gateway import read_elf, symbol_bytes, MASK
from check_retail_stack import load as load_graph

RAM, END, LOAD, CCR, MMUCR = model.RAM, model.END, model.LOAD, model.CCR, model.MMUCR
ON, OFF = 0x909, 0x808
BIND, WAIT = '_native_sdk_sci_route_bind', '_native_sdk_sci_route_wait'
DISCOVER, FIND = '_kui_native_sdk_sci_route_discover', '_kui_native_sdk_sci_family_find'
LEAF = '_kui_native_heap_route_discover_leaf'
ENTRIES = (
    # entry, marker, leaf, output bytes, the one caller that may name the entry
    ('_kui_native_heap_cached_route_discover', '__kui_native_heap_cached_route_discover', LEAF, 44, BIND),
    ('_kui_native_heap_cached_sdk_family', '__kui_native_heap_cached_sdk_family', FIND, 16, WAIT),
)
# docs/cdda-s5-cached-route-bind-spec.md 6: the bind's closed depth with S5 is
# 1,156 bytes on the prototype; it may not exceed that by more than 16.
BIND_DEPTH_LIMIT = 1156 + 16
CCR_PROFILES = (0x000, 0x100, 0x105, 0x121, 0x125, 0x929, 0x800, 0x808, 0x008, 0x001, 0x101)


def require(value, message):
    if not value:
        raise ValueError(message)


class HeapScope(model.Scope):
    entry = leaf = None
    out = 16

    def __init__(self, stage, **kw):
        previous = model.WRAPPER, model.LEAF, model.private_outputs
        model.WRAPPER, model.LEAF, model.private_outputs = self.entry, self.leaf, lambda _: {}
        try:
            super().__init__(stage, **kw)
        finally:
            model.WRAPPER, model.LEAF, model.private_outputs = previous
        md, mask, ccr, mmu = kw.get('md', True), kw.get('mask', 15), kw.get('ccr', 0x100), kw.get('mmu', 0)
        source, size, load = kw.get('source', LOAD), kw.get('size', 1848288), kw.get('load', LOAD)
        output, stack = kw.get('output', 0x8cfe0000), kw.get('stack', model.STACK)
        o = self.out
        # The guard: the standalone's, admitted only for CCR exactly 0.
        self.cached = (md and mask == 15 and ccr == 0 and not mmu & 1 and source == load == LOAD and
                       0 < size <= END - source and RAM <= output <= END - o and not output & 3 and
                       (output + o <= source or output >= source + size) and
                       RAM + 65548 <= stack <= END and not stack & 3)
        self.oc_lines = self.ic_lines = False

    def write(self, address, value):
        if address == CCR:
            assert self.base + 0x20000000 <= self.pc < self.base + 0x20000000 + len(self.blob), \
                'CCR written outside P2'
            assert self.cached and not self.wait and len(self.ccr_writes) < 2
            if value & 8:
                self.oc_lines = False
            if value & 0x800:
                self.ic_lines = False
            assert value == (OFF if self.ccr_writes else ON), 'unexpected cache profile %x' % value
            if self.ccr_writes:
                assert self.purged and not self.dirty, 'cache disabled before publication'
            self.ccr_writes.append(value)
            self.events.append(('ccr', value))
            self.ccr, self.wait = value & ~0x808, 8
            return
        # The scope's own 12-byte frame only (R8, R9, PR).
        assert not address & 3 and self.start_sp - 12 <= address < self.start_sp
        self.mem[address] = value & MASK
        if self.ccr & 1:
            self.dirty.add(address)

    def api(self, target):
        assert target in self.targets and target & 0xff000000 == RAM, 'leaf called outside P1'
        assert not self.wait and not self.calls and self.r[4:8] == self.args
        assert self.r[15] == self.start_sp - 12
        assert self.sr & 0x400000f0 == self.before[2] & 0x400000f0
        assert self.ccr == (0x101 if self.cached else self.owner_ccr)
        assert self.ccr_writes == ([ON] if self.cached else [])
        # Lines the scope's own enable lets the leaf leave; an unadmitted
        # profile is the game's own state, which the scope does not touch.
        if self.ccr_writes and self.ccr & 1:
            self.oc_lines = True
        if self.ccr_writes and self.ccr & 0x100:
            self.ic_lines = True
        self.calls.append('discovery')
        self.events.append(('discovery', self.result))
        return_pc = self.pr
        # The leaf's own frame below the scope's, and one deep stack word.
        for index in (*range(1, 33), 16384):
            address = (self.r[15] - 4 * index) & MASK
            self.mem[address] = (0x13579bdf + 7 * index) & MASK
            if self.ccr & 1:
                self.dirty.add(address)
        # Its output: whole on success, a partial write on a refusal.
        if not self.args[3] & 3:
            for offset in range(0, self.out, 4):
                if self.result != 1 and offset & 4:
                    continue
                self.leaf_write(self.args[3] + offset, 0x92345678 + offset + self.detail)
        for index in range(8):
            self.r[index] = (0x913579bd + index * 0x13579bd) & MASK
        self.r[0] = self.result
        self.mach, self.macl = 0xbad0c0de, 0xc001d00d
        self.sr ^= 1
        self.pr ^= 0x2468ace0
        self.pc = return_pc

    def check(self):
        registers, pr, sr, fpscr, fr, gbr = self.before
        assert self.r[8:] == registers[8:] and self.pr == pr and self.r[0] == self.result
        assert self.sr & ~1 == sr & ~1 and self.gbr == gbr
        assert (self.fpscr, self.fr) == (fpscr, fr)
        assert (self.mach, self.macl) == (0xbad0c0de, 0xc001d00d)
        assert self.calls == ['discovery'] and self.ccr == self.owner_ccr and not self.wait
        assert self.ccr_writes == ([ON, OFF] if self.cached else [])
        assert self.purged == self.cached and self.purge_lines == (524288 if self.cached else 0)
        assert not self.oc_lines and not self.ic_lines, 'a cache line survives into the game'
        assert all(self.read(address) == value for address, value in self.expected_output.items())
        assert self.events == ([('ccr', ON), ('discovery', self.result), ('publish', 524288), ('ccr', OFF)]
                               if self.cached else [('discovery', self.result)])
        expected_controls = ([MMUCR, CCR] if sr & 0x400000f0 == 0x400000f0 and not self.mmu & 1
                             else [MMUCR] if sr & 0x400000f0 == 0x400000f0 else [])
        assert self.controls == expected_controls


def configurations(out):
    configs = []
    for config in model.configurations():
        configs.append(config if 'ccr' in config else dict(config, ccr=0))
    configs += [dict(ccr=value) for value in CCR_PROFILES if value]
    # The four output-boundary placements, with the guard otherwise admitting.
    configs += [dict(ccr=0, output=p) for p in (LOAD - out, LOAD - out + 4, END - out, END - out + 4)]
    return configs


def pin(stage, entry, leaf, out):
    begin, body, _ = symbol_bytes(stage, entry, 2)
    ops = list(standalone.OPS)
    if out != 16:
        ops[ops.index(0xe010)] = 0xe000 | out
        ops[ops.index(0x7010)] = 0x7000 | out
    expected = struct.pack('<112H12I', *ops, 0x400000f0, MMUCR, CCR, 0, RAM, END, LOAD, RAM + 65536,
                           begin + 144 + 0x20000000, ON, stage[4][leaf][0], OFF)
    require(body == expected, entry + ': not the standalone scope with only S5 parameters changed')
    # Against the standalone's own pinned bytes: only the five parameters differ.
    base = bytearray(struct.pack('<112H12I', *standalone.OPS, 0x400000f0, MMUCR, CCR, 0x100, RAM, END, LOAD,
                                 RAM + 65536, begin + 144 + 0x20000000, 0x909, stage[4][leaf][0], 0x908))
    differ = [at for at in range(0, len(body), 2) if body[at:at + 2] != base[at:at + 2]]
    return begin, body, differ


def execute(stage, entry, leaf, out, self_test):
    kind = type('Scope', (HeapScope,), dict(entry=entry, leaf=leaf, out=out))
    configs = configurations(out)
    cases = engaged = 0
    for seed in (0, 7, 97):
        for config in configs:
            for result in (0, 1, MASK):
                scope = kind(stage, seed=seed, result=result, **config)
                scope.run().check()
                cases += 1
                engaged += bool(scope.cached)
    _, body, _ = symbol_bytes(stage, entry, 2)
    mutations = {}
    if self_test:
        for at in (8, 16, 24, 34, 40, 84, 104, 116, 140, 182, 194):
            changed = bytearray(body);struct.pack_into('<H', changed, at, 9)
            mutations['nop@%d' % at] = bytes(changed)
        literal = lambda value: body.index(struct.pack('<I', value), 224)
        for name, needle, value in (('exit CCR 0x000', OFF, 0), ('exit CCR 0x800', OFF, 0x800),
                                    ('exit CCR 0x008', OFF, 0x008), ('exit CCR 0x908', OFF, 0x908),
                                    ('exit CCR 0x105', OFF, 0x105), ('enable 0x009', ON, 0x009),
                                    ('enable 0x901', ON, 0x901),
                                    ('leaf through P2', stage[4][leaf][0], stage[4][leaf][0] + 0x20000000)):
            changed = bytearray(body);struct.pack_into('<I', changed, literal(needle), value)
            mutations[name] = bytes(changed)
        changed = bytearray(body);struct.pack_into('<I', changed, body.index(struct.pack('<I', 0), 224 + 12), 0x100)
        mutations['admitted CCR 0x100'] = bytes(changed)
        at = body.index(model.PURGE_OPS);changed = bytearray(body);changed[at:at + 2] = struct.pack('<H', 9)
        mutations['purge removed'] = bytes(changed)
    rejected = []
    for name, changed in mutations.items():
        try:
            for config in configs:
                kind(stage, body=changed, **config).run().check()
        except (AssertionError, KeyError, struct.error):
            rejected.append(name)
            continue
        raise ValueError(entry + ': the model accepted the unsafe mutation ' + name)
    return dict(instruction_model_cases=cases, engaged_cases=engaged, mutations=len(mutations),
                mutation_rejections=len(rejected), rejected=rejected)


def literal_owners(stage, target):
    """Every 4-aligned word equal to target in the stage's initialized
    allocated sections, attributed to the function holding it."""
    data, _, _, sections, symbols = stage
    functions = sorted((v, s, n) for n, (v, s, k, _) in symbols.items() if k == 2 and s)
    owners = []
    word = struct.pack('<I', target)
    for section in sections:
        if section[1] != 1 or not section[2] & 2 or not section[5]:
            continue
        blob = data[section[4]:section[4] + section[5]]
        start = (-section[3]) & 3
        for at in range(start, len(blob) - 3, 4):
            if blob[at:at + 4] == word:
                address = section[3] + at
                owner = [n for v, s, n in functions if v <= address < v + s]
                owners.append(owner[0] if owner else 'data@%08x' % address)
    return owners


def calls(stage):
    symbols = stage[4]
    found = {name: literal_owners(stage, symbols[name][0])
             for name in (ENTRIES[0][0], ENTRIES[1][0], LEAF, DISCOVER, FIND)}
    require(found[ENTRIES[0][0]] == [BIND], 'the bind does not alone name the discovery scope: %s' % found[ENTRIES[0][0]])
    require(found[ENTRIES[1][0]] == [WAIT], 'the wait does not alone name the finder scope: %s' % found[ENTRIES[1][0]])
    require(found[LEAF] == [ENTRIES[0][0]], 'the discovery scope does not alone name the leaf: %s' % found[LEAF])
    require(found[DISCOVER] == [LEAF], 'a literal outside the leaf names the discovery: %s' % found[DISCOVER])
    require(found[FIND] == [ENTRIES[1][0]], 'a literal outside the finder scope names the finder: %s' % found[FIND])
    return {name: owners for name, owners in found.items()}


def old_calls(stage):
    symbols = stage[4]
    for entry, marker, *_ in ENTRIES:
        require(entry not in symbols and marker not in symbols, 'the switch-off stage holds ' + entry)
    require(LEAF not in symbols, 'the switch-off stage holds the leaf')
    found = {name: literal_owners(stage, symbols[name][0]) for name in (DISCOVER, FIND)}
    require(found[DISCOVER] == [BIND], 'the switch-off bind lost its direct discovery: %s' % found[DISCOVER])
    require(found[FIND] == [WAIT], 'the switch-off wait lost its direct finder: %s' % found[FIND])
    return found


def stack(elf):
    reports = sorted((Path(elf).parent / 'stage').rglob('*.ci'))
    require(reports, 'missing the stage callgraph reports')
    frames, edges = load_graph(reports, qualified=True)

    def find(short):
        match = [n for n in frames if n.rsplit(':', 1)[-1].split('.', 1)[0] == short]
        require(len(match) == 1, 'no unique callgraph node ' + short)
        return match[0]
    read = find('native_read')
    # The assembly scopes have no emitted report: each is a 12-byte frame (R8, R9, PR) over its one leaf.
    for entry, _, leaf, _, _ in ENTRIES:
        frames[entry[1:]] = 12
        edges[entry[1:]] = [(find(leaf[1:]), '')]

    def depth(node, path=()):
        require(node not in path, 'recursion at ' + node)
        best = (0, [])
        for callee, _ in edges.get(node, []):
            # The discovery's one indirect call is its live-read callback, the stage's native_read.
            callee = read if callee == '__indirect_call' else callee
            require(callee in frames, 'unresolved callee %s of %s' % (callee, node))
            below = depth(callee, (*path, node))
            if below[0] > best[0]:
                best = below
        return frames[node] + best[0], [node.rsplit(':', 1)[-1], *best[1]]
    result = {}
    for short in (LEAF[1:], BIND[1:], WAIT[1:]):
        node = find(short)
        total, chain = depth(node)
        result[short] = dict(frame=frames[node], closed_depth=total, via=chain)
    require(result[BIND[1:]]['closed_depth'] <= BIND_DEPTH_LIMIT,
            'the bind\'s closed depth exceeds %d bytes' % BIND_DEPTH_LIMIT)
    return result


def audit(elf, old_elf=None, *, self_test=True):
    require(__debug__, 'Run linked models without Python optimization')
    stage = read_elf(elf)
    report = dict(status='PASS', schema='kui.native-heap-route-scope.v1',
                  elf_sha256=hashlib.sha256(Path(elf).read_bytes()).hexdigest(), entries={})
    for entry, marker, leaf, out, caller in ENTRIES:
        require(stage[4].get(marker) == (1, 0, 0, 0xfff1), 'missing marker ' + marker)
        begin, body, differ = pin(stage, entry, leaf, out)
        run = execute(stage, entry, leaf, out, self_test)
        require(run['instruction_model_cases'] == 720 and run['engaged_cases'] == 108 and
                run['mutation_rejections'] == (21 if self_test else 0), entry + ': incomplete execution')
        report['entries'][entry] = dict(address=hex(begin), bytes=len(body), leaf=leaf, output_bytes=out,
                                        admitted_ccr=0, enable=hex(ON), restore=hex(OFF),
                                        halfwords_differing_from_standalone=differ, **run)
    report['calls'] = calls(stage)
    report['stack'] = stack(elf)
    if old_elf is not None:
        old = read_elf(old_elf)
        report['old'] = dict(elf_sha256=hashlib.sha256(Path(old_elf).read_bytes()).hexdigest(),
                             markers_absent=True, direct_calls=old_calls(old))
    require(Path(elf).read_bytes() == stage[0], 'stage changed during qualification')
    return report


# The CD music reader's recipe (docs/evidence/cdda-s1-zero-tail-cache/build.sh new:
# fix A1's flags plus TOY_ZERO_TAIL_CACHED=1) over the base reader recipe
# (docs/evidence/cdda-stream-ports-round-1/build.sh).
RECIPE = ('TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 '
          'TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 '
          'TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 '
          'TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 '
          'TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 '
          'TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1').split()


def recipe_witness():
    """docs/cdda-s5-cached-route-bind-spec.md 3.4: the recipe's dry run with
    TOY_ROUTE_BIND_CACHED=1 carries the define on the stage units; without the
    flag no unit carries it; the flag without S1's line is refused."""
    import re
    import subprocess
    import tempfile
    switches = (ROOT / 'docs/evidence/cdda-edc-study-2026-12-05/switches.txt').read_text().split()

    def dry(*extra):
        with tempfile.TemporaryDirectory() as build:
            run = subprocess.run(['make', '-n', '-B', '-f', 'Makefile.vmu-native-toy-suite', *switches, *RECIPE,
                                  *extra, 'BUILD_ID=000000000000', 'BUILD=' + build,
                                  build + '/retail-toy-test-105.kui'],
                                 cwd=ROOT, capture_output=True, text=True)
        text = run.stdout.replace('\\\n', '')
        unit = re.compile(r' (?:-c|-x assembler-with-cpp) (src/[^ ]+\.(?:c|S))( |$)')
        lines = [l for l in text.splitlines() if unit.search(l)]
        units = sorted({unit.search(l).group(1) for l in lines if '-DKUI_NATIVE_CACHED_ROUTE_BIND=1' in l})
        return run.returncode, len(lines), units, run.stderr
    on_rc, on_lines, on_units, _ = dry('TOY_ROUTE_BIND_CACHED=1')
    off_rc, off_lines, off_units, _ = dry()
    require(on_rc == 0 and off_rc == 0, 'the recipe dry runs failed')
    require({'src/loader/vmu_native_heap_probe_stage.c', 'src/loader/retail_stage.S'} <= set(on_units),
            'the stage units lack the define')
    require(not off_units, 'a unit carries the define without the flag: %s' % off_units)
    refused = {}
    for extra in (('TOY_ROUTE_BIND_CACHED=1', 'TOY_ZERO_TAIL_CACHED=0'), ('TOY_ROUTE_BIND_CACHED=1', 'TOY_LATE_ROUTE=0'),
                  ('TOY_ROUTE_BIND_CACHED=2',)):
        rc, _, _, err = dry(*extra)
        require(rc != 0 and 'TOY_ROUTE_BIND_CACHED' in err, 'the recipe accepted ' + ' '.join(extra))
        refused[' '.join(extra)] = err.strip().splitlines()[-1]
    return dict(status='PASS', with_flag=dict(compile_lines=on_lines, units_with_define=on_units),
                without_flag=dict(compile_lines=off_lines, units_with_define=off_units), refused=refused)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--elf', type=Path)
    parser.add_argument('--old-elf', type=Path)
    parser.add_argument('--recipe', action='store_true', help='run the recipe dry-run witness (3.4) instead')
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    if bool(args.recipe) == bool(args.elf):
        parser.error('give --elf STAGE or --recipe')
    result = recipe_witness() if args.recipe else audit(args.elf, args.old_elf)
    text = json.dumps(result, indent=2, sort_keys=True) + '\n'
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(text)
    print(text, end='')
